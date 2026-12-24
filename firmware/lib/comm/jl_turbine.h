/*
 * Ready protocols for turbine ECUs, and the signals that they share.
 *
 * jl_swiwin        Swiwin ZK, serial 9600 baud 8N2. From Swiwin's published source
 *                  code of 2020; not tried with a real ECU.
 * jl_canas         CANaerospace as used by the PBS TJ100, from the firmware of
 *                  board V6.1. Register numbers and units NOT CONFIRMED by the
 *                  document of the manufacturer.
 * jl_efi_status    MAVLink EFI_STATUS (225), only sent.
 */
#ifndef JL_TURBINE_H
#define JL_TURBINE_H

#include "jl_proto.h"

/* key, unit, decimals */
#define JL_TURBINE_SIGNALS(X) \
	X(RPM, "rpm", 0) X(RPM_PERCENT, "%", 1) X(SETPOINT, "rpm", 0) X(EGT, "C", 0) X(THROTTLE, "%", 1) X(FUEL, "%", 1) \
	X(PHASE, "", 0) X(FAULT, "", 0) X(START_BLOCK, "", 0) \
	X(T_INLET, "C", 1) X(T_STARTER, "C", 0) X(T_PUMP, "C", 0) X(T_CONVERTER, "C", 0) X(T_BOARD, "C", 0) \
	X(P_AMBIENT, "kPa", 2) X(P_FUEL, "bar", 2) X(ALTITUDE, "m", 0) X(AIR_FACTOR, "", 3) \
	X(V_BATTERY, "V", 2) X(V_GENERATOR, "V", 1) X(V_CONTROL, "V", 2) X(V_PUMP, "V", 2) X(I_SUPPLY, "A", 1) \
	X(RPM_STARTER, "rpm", 0) X(I_STARTER, "A", 1) X(RPM_PUMP, "rpm", 0) X(I_PUMP, "A", 1) \
	X(RPM_SEPARATOR, "rpm", 0) X(I_SEPARATOR, "A", 1) \
	X(FUEL_FLOW, "ml/min", 0) X(FUEL_USED, "ml", 0) X(THRUST, "N", 0) \
	X(RUN_SECONDS, "s", 0) X(TOTAL_HOURS, "h", 2) X(STARTS, "", 0) \
	X(VIB_TOTAL, "g", 2) X(VIB_1X, "mm/s", 2) X(VIB_2X, "mm/s", 2) X(VIB_HALF, "mm/s", 2) X(VIB_HIGH, "g", 2) \
	X(VIB_CONDITION, "%", 0) X(IO_OUT, "", 0) X(IO_IN, "", 0) X(ERPM_MAX, "rpm", 0) \
	X(CMD_SWITCH, "", 0) X(CMD_THROTTLE, "%", 1) X(CMD_START, "", 0) X(CMD_STOP, "", 0) X(CMD_COOL, "", 0) \
	X(CMD_CRANK, "", 0) X(CMD_SEPARATOR, "", 0) X(CMD_TEST, "", 0) \
	X(I_CONVERTER, "A", 1) X(IO_TRIP, "", 0)

#define X(name, unit, decimals) JL_S_##name,
typedef enum { JL_TURBINE_SIGNALS(X) JL_S_COUNT } jl_signal;
#undef X

/* CMD_SWITCH, the three positions of a remote control switch */
enum { JL_SWITCH_NONE = 0, JL_SWITCH_STOP, JL_SWITCH_READY, JL_SWITCH_START };

/* PHASE */
enum { JL_P_OFF = 0, JL_P_OIL, JL_P_CRANK, JL_P_PREHEAT, JL_P_LIGHT, JL_P_ACCEL, JL_P_GENERATOR, JL_P_RUN,
	JL_P_COOL, JL_P_DRY_CRANK, JL_P_COUNT };

extern const jl_protocol jl_swiwin;

/* A plain set of messages on CAN for own devices, 500 kbit/s: see turbine.c */
extern const jl_protocol jl_turbine_can;

/* ------------------------------------------------------------ CANaerospace */

typedef enum { JL_AS_NODATA = 0, JL_AS_FLOAT = 2, JL_AS_LONG = 3, JL_AS_ULONG = 4, JL_AS_SHORT = 6, JL_AS_USHORT = 7,
	JL_AS_BSHORT = 8, JL_AS_CHAR = 9, JL_AS_UCHAR = 10, JL_AS_BCHAR = 11, JL_AS_UCHAR2 = 19, JL_AS_ACHAR4 = 25 } jl_as_type;

typedef struct { uint8_t index, type; uint16_t signal; float scale; } jl_as_register;   /* wire = value * scale */
typedef struct { uint8_t index, type; uint32_t value; } jl_as_fixed;                   /* registers that never change */
/* scale 0: sent as in the register. Else a FLOAT register goes out as 16 bits, value * scale. */
typedef struct { uint8_t index, scale; } jl_as_cyclic;

typedef struct {
	const jl_as_register *registers;     /* CMD_ signals are written, all others read */
	const jl_as_fixed *fixed;
	const jl_as_cyclic *cyclic;          /* registers sent by themselves */
	uint8_t register_count, fixed_count, cyclic_count;
	uint8_t clock;                       /* first of six registers: year, month, day, hour, minute, second; 0: none */
	uint16_t cyclic_base;                /* identifier of the first cyclic message */
	uint16_t request[2][2];              /* ranges of request identifiers; the answer has the next one */
	uint8_t write_service;
	uint16_t event_id;                   /* a new fault is sent here */
	uint32_t baud;
} jl_as_def;

extern const jl_as_def jl_tj100;

typedef struct {
	const jl_as_def *def;
	jl_proto_io io;
	uint8_t node, next, count;
	uint16_t period_ms;
	uint32_t due, last_rx_ms, now_ms, received, sent;
	float last_fault;
	uint8_t date[6];                     /* set over the bus, then goes on by itself */
	uint32_t second_ms;
} jl_canas;

void jl_canas_init(jl_canas *c, const jl_as_def *def, const jl_proto_io *io, uint8_t node, uint16_t period_ms);
void jl_canas_step(jl_canas *c, uint32_t now_ms);
bool jl_canas_rx(jl_canas *c, uint32_t id, const uint8_t *data, uint8_t len);

/* ----------------------------------------------------------------- MAVLink */

typedef struct { uint8_t system, component, seq; } jl_mavlink;
#define JL_EFI_STATUS_LEN 85

/* Writes a complete MAVLink 2 frame and returns its length. */
uint32_t jl_efi_status(jl_mavlink *m, const jl_proto_io *io, uint8_t out[JL_EFI_STATUS_LEN]);

#endif
