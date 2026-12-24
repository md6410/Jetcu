/*
 * Board V7: what happens when. Interrupts: motor control (highest priority), the
 * millisecond, the pulses of RPM_OUT, serial ports and CAN. Everything else in this loop.
 */
#include "board.h"
#define BOARD_PIN_TABLE
#include "board_pins.h"
#include "param/jl_eeprom.h"

#define CORE_HZ 528000000u           /* the most that the industrial version of the RT1064 may do */
#define SLOW __attribute__((section(".slow")))
enum { PRIO_TICK = 4, PRIO_PULSES = 6, PRIO_BUS = 8 };
enum { CRASH_LOOP = JL_RT_CRASH_PROGRAM | 2 << 8 };

static ecu_app app;
static ecu_measure measured;
static ecu_drive drive;
static power supply;
static volatile uint32_t loop_ms;    /* when the main loop was here last. 0: not started yet */
static bool clocks_good, power_good;

/* ------------------------------------------------------------- interfaces */

static uint8_t esp_tx[8192] SLOW, esp_rx[2048], serial_tx[1024], serial_rx[1024];
static jl_rt_uart esp = { 3, esp_tx, esp_rx, sizeof esp_tx, sizeof esp_rx, 0, 0, 0, 0, 0, 0, false },
	serial = { 1, serial_tx, serial_rx, sizeof serial_tx, sizeof serial_rx, 0, 0, 0, 0, 0, 0, false };
static jl_rt_can_frame can_a[64], can_b[128], can_in[64];
static jl_rt_can can = { 1, { can_a, can_b }, can_in, { 64, 128 }, 64, { 0, 0 }, { 0, 0 }, 0, 0, { 0, 0 }, { false, false }, 0, 0, 0, 0 };
static uint32_t serial_baud;

void LPUART1_IRQHandler(void);
void LPUART3_IRQHandler(void);
void CAN1_IRQHandler(void);
void ADC_ETC_IRQ0_IRQHandler(void);
void LPUART1_IRQHandler(void) { jl_rt_uart_irq(&serial); }
void LPUART3_IRQHandler(void) { jl_rt_uart_irq(&esp); }
void CAN1_IRQHandler(void) { jl_rt_can_irq(&can); }
void ADC_ETC_IRQ0_IRQHandler(void) { jl_rt1064_irq(); }

static bool send_can(void *ctx, uint32_t id, bool extended, const uint8_t *data, uint8_t len)
{
	jl_rt_can_frame f;
	int k;

	(void)ctx;
	f.id = id;
	f.extended = extended;
	f.len = len;
	for (k = 0; k < 8; k++)
		f.data[k] = k < len ? data[k] : 0;
	return jl_rt_can_send(&can, id == ECU_CAN_TO_STATION && extended, &f);
}

static uint32_t can_room(void *ctx) { (void)ctx; return can.tx_size[1] - (can.tx_in[1] - can.tx_out[1]); }
static bool send_serial(void *ctx, const uint8_t *d, uint32_t n) { (void)ctx; return jl_rt_uart_send(&serial, d, n); }
static bool send_station(void *ctx, const uint8_t *d, uint32_t n) { (void)ctx; return jl_rt_uart_send(&esp, d, n); }

/* New speeds of CAN and serial are used at once */
static void ports(void)
{
	uint32_t kbit = ecu_can_kbit(&app), baud = ecu_serial_baud(&app);

	if (kbit != can.kbit) {
		if (!kbit)
			jl_rt_can_stop(&can);
		else if (!jl_rt_can_start(&can, kbit, PRIO_BUS))
			can.kbit = kbit;                     /* no bus: do not try again and again */
		jl_rt_write(PIN_CAN_STB, !kbit);         /* the transceiver sleeps without CAN */
	}
	if (baud != serial_baud) {
		serial_baud = baud;
		serial.two_stops = app.active.serial_protocol == (float)ECU_SERIAL_SWIWIN;
		if (baud)                                /* without: what is sent is thrown away */
			(void)jl_rt_uart_start(&serial, baud, PRIO_BUS);
	}
}

static void receive(void)
{
	jl_rt_can_frame f;
	uint8_t d[64];
	uint32_t n;
	int k;

	for (k = 0; k < 32 && (n = jl_rt_uart_receive(&esp, d, sizeof d)) > 0; k++)
		ecu_station_rx(&app, d, n);
	for (k = 0; k < 16 && (n = jl_rt_uart_receive(&serial, d, sizeof d)) > 0; k++)
		ecu_serial_rx(&app, d, n);
	for (k = 0; k < 64 && jl_rt_can_receive(&can, &f); k++)
		ecu_can_rx(&app, f.id, f.extended != 0, f.data, f.len);
}

/* --------------------------------------------------------------- settings */

#define PAGE 64u                     /* 24C256 */
#define STORED 19456u                /* the places in ecu_app.c end before this */
static uint8_t copy[STORED] SLOW;
static uint16_t order[STORED / PAGE];
static const jl_rt_i2c_device chip = { 1, 0x50, PIN_EE_SCL, PIN_EE_SDA, 2 };

static bool chip_read(void *ctx, uint32_t at, uint8_t *data, uint32_t len)
{
	uint8_t a[2];
	(void)ctx;
	a[0] = (uint8_t)(at >> 8);
	a[1] = (uint8_t)at;
	jl_rt_watchdog_feed();
	return jl_rt_i2c(&chip, a, 2, data, len);
}

static bool chip_write(void *ctx, uint32_t at, const uint8_t *data, uint32_t len)
{
	uint8_t d[2 + PAGE];
	uint32_t i;
	(void)ctx;
	if (len > PAGE)
		return false;
	d[0] = (uint8_t)(at >> 8);
	d[1] = (uint8_t)at;
	for (i = 0; i < len; i++)
		d[2 + i] = data[i];
	return jl_rt_i2c(&chip, d, len + 2u, 0, 0);
}

static jl_eeprom memory = { { 0, chip_read, chip_write }, copy, order, STORED, PAGE, 0, 0, 0, 0, false, false, 0 };

static void use_settings(void *ctx, const ecu_settings *s) { (void)ctx; motors_settings(s); }

const char *board_pause(bool on)
{
	uint32_t since = jl_rt_ms();

	loop_ms = 0;
	while (on && memory.good && !jl_eeprom_idle(&memory)) {
		if (jl_rt_ms() - since > 3000u) {
			loop_ms = jl_rt_ms();
			return "the settings are still being saved";
		}
		jl_rt_wait_ms(0, 2);
		(void)jl_eeprom_step(&memory, jl_rt_ms());
	}
	if (!on)
		loop_ms = jl_rt_ms();
	return 0;
}

/* ----------------------------------------------------------- what is wrong */

static const char *start_lock(void *ctx)
{
	const char *e = motors_error();

	(void)ctx;
	if (!clocks_good)
		return "start refused: a clock of the processor is wrong";
	if (e)
		return e;
	if (!power_good)
		return supply.error ? supply.error : "start refused: the power is not on yet";
	return 0;
}

static const char *crash_text(void)
{
	jl_rt_crash c;

	if (jl_rt_last_crash(&c))
		return (c.code & 255u) != JL_RT_CRASH_PROGRAM ? "the ECU has restarted: error in the program" :
			c.code == CRASH_LOOP ? "the ECU has restarted: the program hung" : "the ECU has restarted: the motor control stood still";
	return jl_rt_reset_cause() == JL_RT_RESET_WATCHDOG ? "the ECU has restarted: watchdog" : 0;
}

/* One line for the station whenever something changes */
static void tell(const char *crash)
{
	static const struct { uint8_t pad; const char *text; } fuse[4] = {
		{ PIN_FUSE_FP, "the fuse of the pump is blown" }, { PIN_FUSE_SP, "the fuse of the separator is blown" },
		{ PIN_FUSE_VALVE, "the fuel valve has no voltage" }, { PIN_FUSE_IGN, "the igniter has no voltage" }
	};
	static const char *told[8 + ECU_MOTORS];
	static bool met, lost;
	const char *now[8 + ECU_MOTORS];
	int k;

	if (!app.station_seen)
		return;
	if (!met) {
		met = true;
		if (crash)
			ecu_text(&app, 2, crash);
	}
	now[0] = supply.error;
	now[1] = sensors_error();
	now[2] = memory.good ? 0 : "no answer from the memory for the settings: nothing is saved";
	for (k = 0; k < 4; k++)
		now[3 + k] = power_good && !jl_rt_read(fuse[k].pad) ? fuse[k].text : 0;
	now[7] = converter_error();
	for (k = 0; k < ECU_MOTORS; k++)
		now[8 + k] = motors_text(k);
	for (k = 0; k < 8 + ECU_MOTORS; k++)
		if (now[k] != told[k]) {
			told[k] = now[k];
			if (now[k]) {
				ecu_text(&app, 2, now[k]);
				return;                          /* the next one in the next round */
			}
		}
	if (memory.failures && !lost) {
		lost = true;
		ecu_text(&app, 2, "the memory for the settings does not keep them");
	}
}

/* ----------------------------------------------------------------- safety */

void jl_rt_crash_hook(void)
{
	jl_rt_write(PIN_FUEL_VALVE, false);
	jl_rt_write(PIN_IGNITION, false);
	jl_rt1064_all_off();
}

void jl_rt_tick_hook(void)
{
	uint32_t last = loop_ms;

	motors_tick();
	if (last && jl_rt_ms() - last > 100u)
		jl_rt_panic(CRASH_LOOP);
}

/* ------------------------------------------------------------------- loop */

static void every_10_ms(uint32_t now, float dt)
{
	power_in p;
	bool running;

	sensors_step(&measured, &app.active, dt);
	p.battery = measured.battery_v;
	p.bus.value = motors_v28(&p.bus.valid);
	if (measured.battery_v.value == p.bus.value)
		p.battery.valid = false;                 /* it is the same measurement */
	p.gate.value = sensors_12v(&p.gate.valid);
	p.gate_good = jl_rt_read(PIN_PG_12V);
	power_good = power_step(&supply, &p, dt) && clocks_good;
	jl_rt_write(PIN_PRECHARGE, supply.precharge);
	jl_rt_write(PIN_MAIN_SW_EN, supply.main_switch);
	jl_rt_write(PIN_GATE_12V_EN, supply.gate_12v);

	motors_measure(&measured);
	measured.io_in = (uint16_t)(jl_rt_read(PIN_SW_IN) ? 0u : ECU_IN_SWITCH);
	measured.oil_pressure = false;               /* the board has no input for it */
	if (!power_good)
		measured.motor_fault[STARTER] = measured.motor_fault[PUMP] = measured.motor_fault[SEPARATOR] = true;
	/* Their MOSFETs may be hot from the last start */
	if ((measured.t_motor[STARTER].valid && measured.t_motor[STARTER].value > 110.0f) ||
	    (measured.t_converter.valid && measured.t_converter.value > 110.0f))
		measured.motor_fault[STARTER] = true;

	ecu_step(&app, &measured, now, &drive);

	if (measured.motor_fault[STARTER])
		drive.motor_rpm[STARTER] = 0.0f;
	jl_rt_write(PIN_FUEL_VALVE, drive.fuel_valve && power_good);
	jl_rt_write(PIN_IGNITION, drive.igniter && power_good);
	motors_step(&drive, &measured, power_good, dt);
	jl_rt_square(0, PIN_RPM_OUT, measured.rpm.valid ? measured.rpm.value / 60.0f : 0.0f, PRIO_PULSES);

	running = ecu_running(&app);
	jl_rt_write(PIN_LED, running || now % 1000u < (start_lock(0) ? 100u : 500u));
}

int main(void)
{
	static float g[64][3];
	const char *crash;
	ecu_io io = { 0, send_can, can_room, send_serial, send_station, use_settings, motors_board, motors_check, start_lock, { 0, 0, 0 }, 0 };
	uint32_t now, step_at, last_step, imu_at = 0, memory_at = 0;

	jl_rt_pins(board_pins, (int)(sizeof board_pins / sizeof *board_pins));     /* all outputs off */
	clocks_good = jl_rt_clocks(CORE_HZ);
	jl_rt_time_start(PRIO_TICK);
	crash = crash_text();
	jl_rt_watchdog_start(1);

	jl_rt_i2c_start(1);
	if (jl_eeprom_load(&memory)) {
		io.store.ctx = &memory;
		io.store.read = jl_eeprom_read;
		io.store.write = jl_eeprom_write;
	}
	io.update = update_start();
	jl_rt_watchdog_feed();
	ecu_init(&app, &io);
	motors_settings(&app.active);        /* also if they are bad: the measurement has to run */
	jl_rt_watchdog_feed();
	sensors_start();
	(void)jl_rt_uart_start(&esp, 921600u, PRIO_BUS);

	last_step = step_at = jl_rt_ms();
	for (;;) {
		now = jl_rt_ms();
		loop_ms = now ? now : 1u;
		jl_rt_watchdog_feed();
		receive();
		if (now - imu_at >= 4u) {
			int n = sensors_acceleration(g, 64);
			imu_at = now;
			if (n > 0)
				ecu_acceleration(&app, (const float (*)[3])g, n, measured.rpm.valid ? measured.rpm.value : 0.0f);
		}
		if ((int32_t)(now - step_at) >= 0) {
			step_at += 10u;
			if ((int32_t)(now - step_at) > 50)
				step_at = now + 10u;             /* too late: do not catch up */
			every_10_ms(now, 0.001f * (float)(now - last_step));
			last_step = now;
			ports();
			jl_rt_can_step(&can);
			tell(crash);
			update_step(&app, now, clocks_good);
		} else if (now - memory_at >= 2u) {
			memory_at = now;
			(void)jl_eeprom_step(&memory, now);
		}
		jl_rt_sleep();
	}
}
