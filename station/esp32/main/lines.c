/* The two ways to the ECU: the serial line, and the CAN bus if that one fails. */
#include "station.h"
#include <string.h>
#include "driver/gpio.h"
#include "driver/twai.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "freertos/task.h"

#define LINE UART_NUM_1
#define BAUD 921600
#define CAN_FROM_STATION 0x1FFFFFF1u
#define CAN_TO_STATION 0x1FFFFFF0u
#define SILENT_MS 1500u
#define CAN_WAIT_MS 5000u                    /* after the start: the ECU may be slower than the station */

static const char *TAG = "lines";
static volatile uint32_t serial_ms, can_ms;  /* last good message, 0: none yet */
static volatile bool can_ready;              /* changed only while holding lock */
static volatile bool stopping, stopped;
static jl_link serial, can;

static uint32_t now_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000) | 1u; }
static bool serial_works(void) { uint32_t t = serial_ms; return t && now_ms() - t < SILENT_MS; }

line_kind lines_state(void)
{
	uint32_t t = can_ms;
	return serial_works() ? LINE_SERIAL : can_ready && t && now_ms() - t < SILENT_MS ? LINE_CAN : LINE_NONE;
}

uint32_t lines_damaged(void) { return serial.bad + can.bad; }

/* Called by the rules, which hold lock */
void lines_send(void *ctx, const uint8_t *d, uint32_t n)
{
	(void)ctx;
	if (stopping)
		return;
	uart_write_bytes(LINE, d, n);
	if (can_ready && !serial_works())
		for (uint32_t i = 0; i < n; i += 8) {
			twai_message_t m = { .extd = 1, .identifier = CAN_FROM_STATION, .data_length_code = n - i < 8 ? n - i : 8 };
			memcpy(m.data, d + i, m.data_length_code);
			if (twai_transmit(&m, pdMS_TO_TICKS(5)) != ESP_OK)
				break;
		}
}

static bool take_bytes(jl_link *l, const uint8_t *d, int n)
{
	bool any = false;
	while (n-- > 0)
		if (jl_link_byte(l, *d++)) {
			xSemaphoreTake(lock, portMAX_DELAY);
			bridge_from_ecu(&br, l);
			xSemaphoreGive(lock);
			web_message(l->frame, jl_link_len(l) + JL_LINK_EXTRA);
			any = true;
		}
	return any;
}

/*
 * The CAN bus belongs to the aircraft. The station stays off it as long as the serial line
 * works, and never joins without knowing its speed: a wrong one would disturb everybody.
 */
static void can_open(bool on)
{
	static const struct { uint32_t kbit; twai_timing_config_t t; } speed[] = {
		{ 50, TWAI_TIMING_CONFIG_50KBITS() }, { 100, TWAI_TIMING_CONFIG_100KBITS() },
		{ 125, TWAI_TIMING_CONFIG_125KBITS() }, { 250, TWAI_TIMING_CONFIG_250KBITS() },
		{ 500, TWAI_TIMING_CONFIG_500KBITS() }, { 800, TWAI_TIMING_CONFIG_800KBITS() }, { 1000, TWAI_TIMING_CONFIG_1MBITS() },
	};
	twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(PIN_CAN_TX, PIN_CAN_RX, TWAI_MODE_NORMAL);
	/* only the messages of the station link */
	twai_filter_config_t f = { .acceptance_code = CAN_TO_STATION << 3, .acceptance_mask = 7, .single_filter = true };
	bool ready = can_ready;

	if (on == ready)
		return;
	g.intr_flags |= ESP_INTR_FLAG_IRAM;
	xSemaphoreTake(lock, portMAX_DELAY);
	if (!on) {
		can_ready = false;
		twai_stop();                         /* fails after a bus-off, the next call does not care */
		if (twai_driver_uninstall() != ESP_OK)
			can_ready = true;                /* still recovering: again in the next round */
	} else {
		g.rx_queue_len = 160;                /* 10 ms of a full bus at 1 Mbit/s */
		g.tx_queue_len = 80;
		for (size_t i = 0; i < sizeof speed / sizeof speed[0]; i++)
			if (speed[i].kbit == br.can_kbit && twai_driver_install(&g, &speed[i].t, &f) == ESP_OK) {
				can_ready = twai_start() == ESP_OK;
				if (!can_ready)
					twai_driver_uninstall();
			}
	}
	on = can_ready;
	xSemaphoreGive(lock);
	gpio_set_level(PIN_CAN_STANDBY, !on);
	if (on != ready)
		ESP_LOGW(TAG, "%s", on ? "serial line silent, now on CAN" : "off the CAN bus");
}

static void can_receive(void)
{
	twai_message_t m;
	twai_status_info_t s;

	while (twai_receive(&m, 0) == ESP_OK)
		if (m.extd && !m.rtr && m.identifier == CAN_TO_STATION && !serial_works() && take_bytes(&can, m.data, m.data_length_code))
			can_ms = now_ms();
	if (twai_get_status_info(&s) == ESP_OK) {
		if (s.state == TWAI_STATE_BUS_OFF)
			twai_initiate_recovery();
		else if (s.state == TWAI_STATE_STOPPED)
			twai_start();
	}
}

static void ecu_task(void *arg)
{
	static uint8_t buf[1024];
	uint32_t asked = 0, now;
	uint16_t kbit;
	int n;

	(void)arg;
	ESP_ERROR_CHECK(esp_task_wdt_add(NULL));
	while (!stopping) {
		esp_task_wdt_reset();
		/* sleeps for 10 ms or until 1 KB is there: messages go on together, which saves work and heat */
		n = uart_read_bytes(LINE, buf, sizeof buf, pdMS_TO_TICKS(10));
		if (n > 0 && take_bytes(&serial, buf, n))
			serial_ms = now_ms();
		now = now_ms();
		if (!serial_works() && now - asked > 1000u) {
			uint8_t hello[JL_LINK_EXTRA];    /* asks for the state of the ECU, with the speed of the bus */
			asked = now;
			uart_write_bytes(LINE, hello, jl_link_build(hello, 0x81, 0, NULL, 0));
		}
		kbit = (uint16_t)br.can_kbit;
		if (serial_works())
			store_can(kbit);                 /* must be known when the serial line fails, also after a restart */
		can_open(!serial_works() && kbit && now > CAN_WAIT_MS);
		if (can_ready)
			can_receive();
		web_flush();
	}
	can_open(false);                         /* leaves the bus of the others in order */
	xSemaphoreTake(lock, portMAX_DELAY);
	uart_driver_delete(LINE);
	xSemaphoreGive(lock);
	esp_task_wdt_delete(NULL);
	stopped = true;
	vTaskDelete(NULL);
}

/* Before a restart by the program */
void lines_stop(void)
{
	stopping = true;
	for (int i = 0; i < 50 && !stopped; i++)
		vTaskDelay(pdMS_TO_TICKS(10));
}

void lines_start(void)
{
	uart_config_t u = { .baud_rate = BAUD, .data_bits = UART_DATA_8_BITS, .parity = UART_PARITY_DISABLE, .stop_bits = UART_STOP_BITS_1, .source_clk = UART_SCLK_DEFAULT };

	gpio_set_direction(PIN_CAN_STANDBY, GPIO_MODE_OUTPUT);
	gpio_set_level(PIN_CAN_STANDBY, 1);      /* off, see can_open() */
	ESP_ERROR_CHECK(uart_param_config(LINE, &u));
	ESP_ERROR_CHECK(uart_set_pin(LINE, PIN_TX, PIN_RX, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
	/* last: after a restart by the program there may be old bytes in the chip, uart_param_config() clears them */
	ESP_ERROR_CHECK(uart_driver_install(LINE, 4096, 4096, 0, NULL, ESP_INTR_FLAG_IRAM));
}

void lines_run(void)
{
	if (xTaskCreatePinnedToCore(ecu_task, "ecu", 4096, NULL, 15, NULL, 1) != pdPASS)
		abort();
}
