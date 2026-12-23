/*
 * Protocols as tables, for CAN and for binary serial links.
 *
 * A protocol is a list of messages, and a message a list of fields. A field says
 * where a value ("signal") sits and how it is scaled. The same table works in both
 * directions: as the ECU, or as the device that talks to such an ECU. Tables can be
 * constant data in flash, or be loaded at run time from a user's description.
 */
#ifndef JL_PROTO_H
#define JL_PROTO_H

#include <stdbool.h>
#include <stdint.h>

#define JL_PROTO_MAX_LEN 64

enum {
	JL_F_BE = 1,         /* most significant byte first */
	JL_F_SIGNED = 2,
	JL_F_FLOAT = 4,      /* IEEE single, needs 32 bits */
	JL_F_CONST = 8,      /* scale holds a fixed whole number: written, and demanded when received */
	JL_F_MORE = 16       /* the next field holds further bits of the same value */
};

typedef struct {
	uint16_t signal;
	uint8_t byte;        /* first byte that is used */
	uint8_t shift, bits; /* position in the number that starts at this byte */
	uint8_t up;          /* place of these bits in the value, for split values */
	uint8_t flags, map;  /* map: 0, or number of a list of value pairs */
	float scale, offset; /* value = raw * scale + offset */
} jl_field;

typedef enum {
	JL_CRC_NONE = 0, JL_CRC_SUM8, JL_CRC_XOR8, JL_CRC_8_MAXIM, JL_CRC_8_CCITT, JL_CRC_16_MODBUS, JL_CRC_16_CCITT,
	JL_CRC_KINDS
} jl_crc_kind;

enum { JL_M_FROM_ECU = 1, JL_M_TO_ECU = 2, JL_M_EXTENDED = 4 };

typedef struct {
	uint32_t id;                 /* CAN identifier; free on a serial link */
	uint16_t period_ms;          /* 0: only sent on request */
	uint16_t first, count;       /* fields */
	uint8_t flags, len;          /* len with the check bytes, which are the last */
	uint8_t crc, crc_first;      /* jl_crc_kind and the first byte that it covers */
} jl_message;

typedef struct { uint8_t map; float value, wire; } jl_pair;

typedef struct {
	const char *name;
	bool can;
	uint8_t stop_bits;
	uint32_t baud;
	const jl_message *messages;
	const jl_field *fields;
	const jl_pair *pairs;
	uint16_t message_count, field_count, pair_count;
} jl_protocol;

/* How the protocol reaches the rest of the program. */
typedef struct {
	void *ctx;
	float (*get)(void *ctx, uint16_t signal);
	void (*set)(void *ctx, uint16_t signal, float value);
	/* Returns false if there is no room now: the message is tried again. */
	bool (*send)(void *ctx, uint32_t id, bool extended, const uint8_t *data, uint8_t len);
} jl_proto_io;

#define JL_PROTO_MESSAGES 32

typedef struct {
	const jl_protocol *def;
	jl_proto_io io;
	uint8_t send_dir;            /* JL_M_FROM_ECU or JL_M_TO_ECU */
	uint32_t due[JL_PROTO_MESSAGES];
	uint16_t next;
	bool started;
	uint8_t rx[JL_PROTO_MAX_LEN];
	uint8_t rx_len;
	uint32_t received, sent, skipped_bytes;
	uint32_t last_rx_ms, now_ms;
} jl_proto;

/* 0, or a text that says what is wrong with the table. */
const char *jl_protocol_error(const jl_protocol *p);

bool jl_proto_init(jl_proto *x, const jl_protocol *def, const jl_proto_io *io, bool act_as_ecu);
void jl_proto_step(jl_proto *x, uint32_t now_ms);           /* sends what is due */
bool jl_proto_can(jl_proto *x, uint32_t id, bool extended, const uint8_t *data, uint8_t len);
void jl_proto_serial(jl_proto *x, const uint8_t *data, uint32_t len);

uint32_t jl_crc(jl_crc_kind kind, const uint8_t *data, uint32_t len);
uint8_t jl_crc_size(jl_crc_kind kind);

/* Descriptions made by a user, for example on a web page. The format is in proto.md. */
#define JL_USER_MESSAGES 24
#define JL_USER_FIELDS 96
#define JL_USER_PAIRS 48
typedef struct {
	jl_protocol def;
	char name[24];
	jl_message messages[JL_USER_MESSAGES];
	jl_field fields[JL_USER_FIELDS];
	jl_pair pairs[JL_USER_PAIRS];
} jl_user_protocol;

const char *jl_user_protocol_load(jl_user_protocol *u, const uint8_t *data, uint32_t len);
uint32_t jl_protocol_store(const jl_protocol *p, uint8_t *data, uint32_t room);   /* 0: no room */

/* Built-in tables take their signal numbers from the program: see jl_turbine.h. */

#endif
