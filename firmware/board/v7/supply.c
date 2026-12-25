#include "board.h"
#include "board_pins.h"

static power supply;

const ecu_standard board_standards[] = { { 0, 0.0f } };          /* the table of ecu_params.c is for this board */

bool supply_step(const ecu_measure *m, float dt)
{
	power_in p;
	bool good;

	p.battery = m->battery_v;
	p.bus.value = motors_v28(&p.bus.valid);
	if (m->battery_v.value == p.bus.value)
		p.battery.valid = false;                 /* it is the same measurement */
	p.gate.value = sensors_12v(&p.gate.valid);
	p.gate_good = jl_rt_read(PIN_PG_12V);
	good = power_step(&supply, &p, dt);
	jl_rt_write(PIN_PRECHARGE, supply.precharge);
	jl_rt_write(PIN_MAIN_SW_EN, supply.main_switch);
	jl_rt_write(PIN_GATE_12V_EN, supply.gate_12v);
	return good;
}

const char *supply_error(void) { return supply.error; }

void board_texts(const char *text[BOARD_TEXTS], bool power_good)
{
	text[0] = power_good && !jl_rt_read(PIN_FUSE_FP) ? "the fuse of the pump is blown" : 0;
	text[1] = power_good && !jl_rt_read(PIN_FUSE_SP) ? "the fuse of the separator is blown" : 0;
	text[2] = power_good && !jl_rt_read(PIN_FUSE_VALVE) ? "the fuel valve has no voltage" : 0;
	text[3] = power_good && !jl_rt_read(PIN_FUSE_IGN) ? "the igniter has no voltage" : 0;
	text[4] = converter_error();
}
