#include "jl_turbine.h"

#define N(a) (uint16_t)(sizeof(a) / sizeof((a)[0]))
#define FIX(byte_, bits_, shift_, value_) { 0, byte_, shift_, bits_, 0, JL_F_CONST, 0, value_, 0 }
#define NUM(sig_, byte_, shift_, bits_, scale_, offset_) { JL_S_##sig_, byte_, shift_, bits_, 0, 0, 0, scale_, offset_ }

/* ============================================================= Swiwin ZK
 * Source: Swiwin's own code, https://sourceforge.net/projects/swiwin-ecu/ (2020).
 * From the ECU: 7 bytes, F0h + number, speed / 10, three bytes, CRC over all.
 * To the ECU: 4 bytes, FFh, command, value, CRC over the two in the middle. */

#define SW_HEAD(n) FIX(0, 8, 0, 0xF0 + n), NUM(RPM, 1, 0, 16, 10, 0)
static const jl_field sw_fields[] = {
	/* 0: status */
	SW_HEAD(1),
	{ JL_S_PHASE, 3, 0, 5, 0, 0, 1, 1, 0 },
	{ JL_S_FAULT, 3, 5, 5, 0, 0, 2, 1, 0 },
	{ JL_S_EGT, 5, 0, 8, 0, JL_F_MORE, 0, 1, -50 }, { JL_S_EGT, 4, 2, 3, 8, 0, 0, 1, -50 },
	{ JL_S_CMD_SWITCH, 4, 5, 2, 0, 0, 3, 1, 0 },
	/* 7: voltages */
	SW_HEAD(2),
	NUM(V_CONTROL, 3, 0, 8, 0.1f, 0), NUM(V_BATTERY, 4, 0, 8, 0.1f, 0), NUM(V_PUMP, 5, 0, 8, 0.1f, 0),
	/* 12: throttle and pressure */
	SW_HEAD(3),
	NUM(THROTTLE, 3, 0, 8, 1, 0), NUM(P_AMBIENT, 4, 0, 16, 0.002f, 0),
	/* 16: current and thrust */
	SW_HEAD(4),
	NUM(I_SUPPLY, 3, 0, 9, 0.1f, 0),
	{ JL_S_THRUST, 5, 0, 8, 0, JL_F_MORE, 0, 0.980665f, 0 }, { JL_S_THRUST, 4, 1, 7, 8, 0, 0, 0.980665f, 0 },
	/* 21: fixed values of the engine */
	SW_HEAD(6),
	NUM(ERPM_MAX, 3, 0, 8, 1000, 0),
	/* 24: flow */
	SW_HEAD(7),
	NUM(FUEL_FLOW, 3, 0, 10, 10, 0), NUM(FUEL_USED, 4, 2, 14, 100, 0),
	/* 28: control */
	FIX(0, 8, 0, 0xFF), { 0, 1, 4, 4, 0, JL_F_CONST, 0, 1, 0 },
	{ JL_S_CMD_SWITCH, 1, 2, 2, 0, 0, 0, 1, 0 },
	{ JL_S_CMD_THROTTLE, 1, 0, 10, 0, JL_F_BE, 0, 0.1f, 0 }
};
static const jl_message sw_messages[] = {
	{ 1, 120, 0, 7, JL_M_FROM_ECU, 7, JL_CRC_8_MAXIM, 0 },
	{ 2, 120, 7, 5, JL_M_FROM_ECU, 7, JL_CRC_8_MAXIM, 0 },
	{ 3, 120, 12, 4, JL_M_FROM_ECU, 7, JL_CRC_8_MAXIM, 0 },
	{ 4, 120, 16, 5, JL_M_FROM_ECU, 7, JL_CRC_8_MAXIM, 0 },
	{ 6, 480, 21, 3, JL_M_FROM_ECU, 7, JL_CRC_8_MAXIM, 0 },
	{ 7, 120, 24, 4, JL_M_FROM_ECU, 7, JL_CRC_8_MAXIM, 0 },
	{ 1, 40, 28, 4, JL_M_TO_ECU, 4, JL_CRC_8_MAXIM, 1 }
};
/* The first pair that fits is used, so later ones only work in the other direction. */
static const jl_pair sw_pairs[] = {
	{ 1, JL_P_OFF, 0 }, { 1, JL_P_OFF, 1 }, { 1, JL_P_OIL, 3 }, { 1, JL_P_LIGHT, 3 }, { 1, JL_P_CRANK, 3 }, { 1, JL_P_PREHEAT, 4 },
	{ 1, JL_P_ACCEL, 5 }, { 1, JL_P_GENERATOR, 5 }, { 1, JL_P_RUN, 11 }, { 1, JL_P_RUN, 8 }, { 1, JL_P_RUN, 9 },
	{ 1, JL_P_RUN, 10 }, { 1, JL_P_COOL, 12 }, { 1, JL_P_ACCEL, 13 }, { 1, JL_P_DRY_CRANK, 18 },
	/* fault codes of jetcu_core.h, -1 none */
	{ 2, -1, 0 }, { 2, 26, 1 }, { 2, 24, 4 }, { 2, 25, 5 }, { 2, 27, 6 }, { 2, 21, 7 }, { 2, 22, 8 }, { 2, 27, 9 }, { 2, 31, 10 },
	{ 2, 29, 7 }, { 2, 43, 13 }, { 2, 28, 18 }, { 2, 23, 18 }, { 2, 32, 18 }, { 2, 15, 18 }, { 2, 33, 7 }, { 2, 24, 15 }, { 2, 25, 14 },
	{ 3, JL_SWITCH_NONE, 0 }, { 3, JL_SWITCH_STOP, 0 }, { 3, JL_SWITCH_READY, 1 }, { 3, JL_SWITCH_START, 2 }
};
const jl_protocol jl_swiwin = { "Swiwin ZK", false, 2, 9600, sw_messages, sw_fields, sw_pairs, N(sw_messages), N(sw_fields),
	N(sw_pairs) };

/* ============================================================ own CAN set
 * Little-endian, 500 kbit/s. Identifiers 0x3A0.. from the ECU, 0x3B0 to it. */

static const jl_field tc_fields[] = {
	/* 0 */ NUM(RPM, 0, 0, 24, 1, 0), { JL_S_EGT, 3, 0, 16, 0, JL_F_SIGNED, 0, 0.1f, 0 }, NUM(PHASE, 5, 0, 8, 1, 0),
		{ JL_S_FAULT, 6, 0, 8, 0, JL_F_SIGNED, 0, 1, 0 }, NUM(THROTTLE, 7, 0, 8, 0.5f, 0),
	/* 5 */ NUM(V_BATTERY, 0, 0, 16, 0.01f, 0), { JL_S_I_SUPPLY, 2, 0, 16, 0, JL_F_SIGNED, 0, 0.1f, 0 },
		NUM(V_GENERATOR, 4, 0, 16, 0.1f, 0), NUM(P_AMBIENT, 6, 0, 16, 0.01f, 0),
	/* 9 */ NUM(VIB_1X, 0, 0, 16, 0.01f, 0), NUM(VIB_TOTAL, 2, 0, 16, 0.01f, 0), NUM(VIB_CONDITION, 4, 0, 8, 1, 0),
		NUM(FUEL, 5, 0, 8, 0.5f, 0), NUM(FUEL_FLOW, 6, 0, 16, 1, 0),
	/* 14 */ { JL_S_T_INLET, 0, 0, 16, 0, JL_F_SIGNED, 0, 0.1f, 0 }, { JL_S_T_BOARD, 2, 0, 8, 0, JL_F_SIGNED, 0, 1, 0 },
		{ JL_S_T_CONVERTER, 3, 0, 8, 0, JL_F_SIGNED, 0, 1, 0 }, NUM(TOTAL_HOURS, 4, 0, 32, 0.001f, 0),
	/* 18 */ NUM(CMD_SWITCH, 0, 0, 8, 1, 0), NUM(CMD_THROTTLE, 1, 0, 16, 0.1f, 0)
};
static const jl_message tc_messages[] = {
	{ 0x3A0, 20, 0, 5, JL_M_FROM_ECU, 8, 0, 0 }, { 0x3A1, 50, 5, 4, JL_M_FROM_ECU, 8, 0, 0 },
	{ 0x3A2, 50, 9, 5, JL_M_FROM_ECU, 8, 0, 0 }, { 0x3A3, 200, 14, 4, JL_M_FROM_ECU, 8, 0, 0 },
	{ 0x3B0, 50, 18, 2, JL_M_TO_ECU, 3, 0, 0 }
};
const jl_protocol jl_turbine_can = { "Jetcu CAN", true, 1, 500000, tc_messages, tc_fields, 0, N(tc_messages), N(tc_fields), 0 };

/* =============================================================== TJ100 */

/* Registers, cyclic messages, identifiers and speed as in the owner's V6.1 program
 * (firmware/Keil/Lib/Controls/SyncData&Settings.c). Not compared with a factory ECU. */
static const jl_as_register tj_registers[] = {
	{ 20, JL_AS_FLOAT, JL_S_T_INLET, 1 }, { 21, JL_AS_SHORT, JL_S_EGT, 1 }, { 22, JL_AS_SHORT, JL_S_T_BOARD, 1 },
	{ 23, JL_AS_SHORT, JL_S_T_CONVERTER, 1 }, { 30, JL_AS_FLOAT, JL_S_V_CONTROL, 1 }, { 31, JL_AS_FLOAT, JL_S_V_BATTERY, 1 },
	{ 32, JL_AS_FLOAT, JL_S_V_GENERATOR, 1 }, { 40, JL_AS_ULONG, JL_S_RPM_STARTER, 1 }, { 41, JL_AS_ULONG, JL_S_RPM_PUMP, 1 },
	{ 42, JL_AS_ULONG, JL_S_RPM_SEPARATOR, 1 }, { 43, JL_AS_ULONG, JL_S_RPM, 1 },
	{ 46, JL_AS_ULONG, JL_S_SETPOINT, 1 },            /* "Sw" in rpm: taken for the wanted speed */
	{ 47, JL_AS_FLOAT, JL_S_RPM_PERCENT, 1 }, { 53, JL_AS_ULONG, JL_S_STARTS, 1 },
	{ 54, JL_AS_ULONG, JL_S_TOTAL_HOURS, 3600 }, { 55, JL_AS_ULONG, JL_S_RUN_SECONDS, 1 },
	{ 60, JL_AS_BCHAR, JL_S_CMD_START, 1 }, { 61, JL_AS_BCHAR, JL_S_CMD_STOP, 1 }, { 62, JL_AS_BCHAR, JL_S_CMD_SEPARATOR, 1 },
	{ 63, JL_AS_BCHAR, JL_S_CMD_COOL, 1 }, { 64, JL_AS_BCHAR, JL_S_CMD_CRANK, 1 }, { 76, JL_AS_UCHAR, JL_S_FAULT, 1 },
	{ 100, JL_AS_FLOAT, JL_S_CMD_THROTTLE, 1 }, { 253, JL_AS_BCHAR, JL_S_IO_OUT, 1 }, { 254, JL_AS_BCHAR, JL_S_IO_IN, 1 }
};
/* The numbers of the V6.1 program. 45 "Yr" and the bits of 70 and 71 are not known: 0. */
static const jl_as_fixed tj_fixed[] = {
	{ 0, JL_AS_ACHAR4, 'A' }, { 1, JL_AS_LONG, 641013211u }, { 2, JL_AS_UCHAR2, 'B' }, { 3, JL_AS_UCHAR2, 2513 },
	{ 5, JL_AS_ACHAR4, 5862 }, { 6, JL_AS_LONG, 2255441122u }, { 16, JL_AS_ULONG, 0 }, { 45, JL_AS_USHORT, 0 },
	{ 56, JL_AS_ULONG, 0 }, { 70, JL_AS_BSHORT, 0 }, { 71, JL_AS_BSHORT, 0 }
};
static const jl_as_cyclic tj_cyclic[] = { { 20, 1 }, { 21, 0 }, { 22, 0 }, { 43, 0 }, { 40, 0 }, { 41, 0 }, { 42, 0 }, { 30, 10 },
	{ 31, 10 }, { 254, 0 }, { 253, 0 }, { 71, 0 }, { 23, 0 }, { 45, 0 }, { 46, 0 }, { 32, 10 }, { 47, 1 } };
const jl_as_def jl_tj100 = { tj_registers, tj_fixed, tj_cyclic, (uint8_t)N(tj_registers), (uint8_t)N(tj_fixed),
	(uint8_t)N(tj_cyclic), 10, 200, { { 128, 198 }, { 2000, 2030 } }, 103, 1, 50000 };

/* ======================================================== CANaerospace */

typedef union { float f; uint32_t u; } word;

static bool is_command(uint16_t signal) { return signal >= JL_S_CMD_SWITCH && signal <= JL_S_CMD_TEST; }

static uint8_t as_size(uint8_t type)
{
	switch (type) {
	case JL_AS_FLOAT: case JL_AS_LONG: case JL_AS_ULONG: case JL_AS_ACHAR4: return 4;
	case JL_AS_SHORT: case JL_AS_USHORT: case JL_AS_BSHORT: case JL_AS_UCHAR2: return 2;
	case JL_AS_CHAR: case JL_AS_UCHAR: case JL_AS_BCHAR: return 1;
	default: return 0;
	}
}

static uint8_t as_put(uint8_t *d, uint8_t size, uint32_t v)
{
	int k;
	for (k = 0; k < size; k++)
		d[k] = (uint8_t)(v >> 8 * (size - 1 - k));
	return size;
}

static uint8_t as_write(uint8_t *d, uint8_t type, float v)
{
	uint8_t size = as_size(type);
	word w;

	if (type == JL_AS_FLOAT)
		w.f = v;
	else if (!(v - v == 0.0f))
		w.u = 0;
	else if (type == JL_AS_SHORT)
		w.u = (uint32_t)(int32_t)(v < -32768.0f ? -32768.0f : (v > 32767.0f ? 32767.0f : v + (v < 0 ? -0.5f : 0.5f)));
	else if (type == JL_AS_LONG || type == JL_AS_CHAR)
		w.u = (uint32_t)(int32_t)(v < -2.1e9f ? -2.1e9f : (v > 2.1e9f ? 2.1e9f : v));
	else if (type == JL_AS_BCHAR || type == JL_AS_BSHORT)
		w.u = v > 0.0f && v < 65536.0f ? (uint32_t)v : 0u;       /* bits: the lowest ones */
	else {
		float high = size == 4 ? 4.2e9f : (size == 2 ? 65535.0f : 255.0f);
		w.u = v <= 0.0f ? 0u : (uint32_t)(v >= high ? high : v + 0.5f);
	}
	return as_put(d, size, w.u);
}

static const jl_as_register *as_find(const jl_as_def *def, uint8_t index)
{
	int k;
	for (k = 0; k < def->register_count; k++)
		if (def->registers[k].index == index)
			return &def->registers[k];
	return 0;
}

/* Type and value of a register, as it goes on the bus. 0: no such register. */
static uint8_t as_register(jl_canas *c, uint8_t index, uint8_t scale, uint8_t *type, uint8_t *d)
{
	const jl_as_def *def = c->def;
	const jl_as_register *r = as_find(def, index);
	int k;

	if (r) {
		float v = c->io.get(c->io.ctx, r->signal) * r->scale;
		*type = r->type;
		return scale ? as_write(d, JL_AS_SHORT, v * (float)scale) : as_write(d, r->type, v);
	}
	if (def->clock && index >= def->clock && index < def->clock + 6) {
		*type = JL_AS_UCHAR;
		d[0] = c->date[index - def->clock];
		return 1;
	}
	for (k = 0; k < def->fixed_count; k++)
		if (def->fixed[k].index == index) {
			*type = def->fixed[k].type;
			return as_put(d, as_size(*type), def->fixed[k].value);
		}
	return 0;
}

static bool as_send(jl_canas *c, uint32_t id, uint8_t service, uint8_t code, uint8_t type, const uint8_t *value, uint8_t size)
{
	uint8_t d[8];
	int k;
	d[0] = c->node;
	d[1] = type;
	d[2] = service;
	d[3] = code;
	for (k = 0; k < size; k++)
		d[4 + k] = value[k];
	if (!c->io.send(c->io.ctx, id, false, d, (uint8_t)(4 + size)))
		return false;
	c->sent++;
	return true;
}

static uint8_t days(const uint8_t date[6])
{
	static const uint8_t n[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
	return date[1] == 2 && date[0] % 4 == 0 ? 29 : (date[1] >= 1 && date[1] <= 12 ? n[date[1] - 1] : 31);
}

static void tick(uint8_t d[6])
{
	if (++d[5] < 60) return;
	d[5] = 0;
	if (++d[4] < 60) return;
	d[4] = 0;
	if (++d[3] < 24) return;
	d[3] = 0;
	if (++d[2] <= days(d)) return;
	d[2] = 1;
	if (++d[1] <= 12) return;
	d[1] = 1;
	d[0]++;
}

void jl_canas_init(jl_canas *c, const jl_as_def *def, const jl_proto_io *io, uint8_t node, uint16_t period_ms)
{
	static const jl_canas empty;
	*c = empty;
	c->def = def;
	c->io = *io;
	c->node = node;
	c->period_ms = period_ms;
	c->last_fault = -1.0f;
	c->date[1] = c->date[2] = 1;             /* unknown until somebody sets it */
}

void jl_canas_step(jl_canas *c, uint32_t now_ms)
{
	const jl_as_def *def = c->def;
	uint8_t type, d[4], size;
	float fault;

	c->now_ms = now_ms;
	if (!def)
		return;
	while (now_ms - c->second_ms >= 1000u) {
		if (now_ms - c->second_ms > 86400000u)
			c->second_ms = now_ms - 1000u;       /* first call */
		c->second_ms += 1000u;
		tick(c->date);
	}
	fault = c->io.get(c->io.ctx, JL_S_FAULT);
	if (fault != c->last_fault) {
		size = as_write(d, JL_AS_USHORT, fault);
		if (fault >= 0.0f && !as_send(c, def->event_id, 0, c->count, JL_AS_USHORT, d, size))
			return;
		if (fault >= 0.0f)
			c->count++;
		c->last_fault = fault;
	}
	if (!c->period_ms || !def->cyclic_count || (int32_t)(now_ms - c->due) < 0)
		return;
	/* One message each time, all of them within the period. */
	size = as_register(c, def->cyclic[c->next].index, def->cyclic[c->next].scale, &type, d);
	if (size) {
		if (!as_send(c, (uint32_t)def->cyclic_base + c->next, 0, c->count, type, d, size))
			return;
		c->count++;
	}
	c->next = (uint8_t)((c->next + 1) % def->cyclic_count);
	c->due += c->period_ms / def->cyclic_count + (c->next ? 0u : (uint32_t)c->period_ms % def->cyclic_count);
	if ((int32_t)(now_ms - c->due) > c->period_ms)
		c->due = now_ms;
}

/* A write with the right type and length is taken if the register allows it. In any case the
 * answer holds the value that the register has now. */
bool jl_canas_rx(jl_canas *c, uint32_t id, const uint8_t *data, uint8_t len)
{
	const jl_as_def *def = c->def;
	const jl_as_register *r;
	bool request = false;
	uint8_t type, d[4], size;
	int k;

	for (k = 0; def && k < 2; k++)       /* a request has an even, its answer the next odd identifier */
		request = request || (id >= def->request[k][0] && id <= def->request[k][1] && (id & 1u) == 0);
	if (!request || len < 4 || len > 8 || (data[0] != 0 && data[0] != c->node))
		return false;
	size = as_register(c, data[3], 0, &type, d);
	if (!size)
		return false;
	if (data[2] == def->write_service) {
		word w;
		if (data[1] != type || len != 4 + size)
			return false;
		w.u = 0;
		for (k = 0; k < size; k++)
			w.u = w.u << 8 | data[4 + k];
		if (type != JL_AS_FLOAT)
			w.f = (float)w.u;
		if (!(w.f - w.f == 0.0f))
			return false;
		r = as_find(def, data[3]);
		if (r && is_command(r->signal)) {
			c->io.set(c->io.ctx, r->signal, w.f / r->scale);
			(void)as_write(d, type, w.f);
		} else if (!r && def->clock && data[3] >= def->clock && data[3] < def->clock + 6) {
			c->date[data[3] - def->clock] = d[0] = data[4];
		}
	}
	c->received++;
	c->last_rx_ms = c->now_ms;
	return as_send(c, id + 1u, data[2], data[3], type, d, size);
}

/* ============================================================== MAVLink */

static uint32_t x25(uint32_t crc, const uint8_t *d, uint32_t n)
{
	while (n--) {
		uint32_t t = (*d++ ^ crc) & 0xFFu;
		t = (t ^ t << 4) & 0xFFu;
		crc = (crc >> 8 ^ t << 8 ^ t << 3 ^ t >> 4) & 0xFFFFu;
	}
	return crc;
}

uint32_t jl_efi_status(jl_mavlink *m, const jl_proto_io *io, uint8_t out[JL_EFI_STATUS_LEN])
{
	/* Order of the message. -1: not known, sent as 0 */
	static const int16_t what[16] = { -1, JL_S_RPM, JL_S_FUEL_USED, JL_S_FUEL_FLOW, JL_S_RPM_PERCENT, JL_S_THROTTLE, -1,
		JL_S_P_AMBIENT, -1, JL_S_T_INLET, -1, -1, -1, JL_S_EGT, JL_S_FUEL, -1 };
	uint8_t *p = out + 10;
	uint8_t extra = 208;
	uint32_t crc;
	word w;
	int k, j;

	out[0] = 0xFD; out[1] = 73; out[2] = out[3] = 0; out[4] = m->seq++; out[5] = m->system; out[6] = m->component;
	out[7] = 225; out[8] = out[9] = 0;
	for (k = 0; k < 19; k++) {
		if (k == 16) {
			*p++ = io->get(io->ctx, JL_S_FAULT) < 0.0f;      /* health: 1 good */
			continue;
		}
		w.f = k < 16 && what[k] >= 0 ? io->get(io->ctx, (uint16_t)what[k]) : 0.0f;
		if (k == 17)
			w.f = io->get(io->ctx, JL_S_V_BATTERY);
		if (k == 18)
			w.f = io->get(io->ctx, JL_S_P_FUEL) * 100.0f;    /* kPa */
		for (j = 0; j < 4; j++)
			*p++ = (uint8_t)(w.u >> 8 * j);
	}
	crc = x25(x25(0xFFFFu, out + 1, 9 + 73), &extra, 1);
	*p++ = (uint8_t)(crc & 0xFFu);
	*p++ = (uint8_t)(crc >> 8);
	return (uint32_t)(p - out);
}
