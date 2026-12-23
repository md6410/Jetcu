/*
 * Settings: a table that gives every value a name, a unit and limits. The same table
 * serves the storage, the communication and the pages of a configuration tool.
 */
#ifndef JL_PARAM_H
#define JL_PARAM_H

#include <stdbool.h>
#include <stdint.h>

typedef enum { JL_PT_FLOAT = 0, JL_PT_INT, JL_PT_BOOL, JL_PT_CHOICE } jl_param_type;
enum {
	JL_PF_ADVANCED = 1,      /* only shown to experts */
	JL_PF_STOPPED = 2,       /* cannot be changed while the machine runs */
	JL_PF_RESTART = 4,       /* used after the next power-up */
	JL_PF_DANGER = 8         /* ask twice */
};

typedef struct {
	const char *key;         /* "group.name" */
	const char *unit;
	const char *choices;     /* "first|second|third" for JL_PT_CHOICE */
	float *value;
	float standard, min, max;
	uint8_t type, flags;
} jl_param;

typedef enum { JL_PARAM_OK = 0, JL_PARAM_UNKNOWN, JL_PARAM_RANGE, JL_PARAM_LOCKED } jl_param_result;

void jl_param_defaults(const jl_param *t, int count);
int jl_param_find(const jl_param *t, int count, const char *key);     /* -1: none */
jl_param_result jl_param_set(const jl_param *t, int count, int index, float value, bool running);
uint32_t jl_param_hash(const char *key);
const char *jl_param_table_error(const jl_param *t, int count);       /* for tests */

/* Values are stored with a hash of their name, so that they survive new versions of
 * the program with more, fewer or moved entries. 8 bytes each. */
uint32_t jl_param_save(const jl_param *t, int count, uint8_t *data, uint32_t room);
int jl_param_load(const jl_param *t, int count, const uint8_t *data, uint32_t len);  /* number of values taken */

/*
 * Records in an EEPROM or in flash. Each has two places that are used in turn: if the
 * power fails while writing, the older one is still there.
 */
typedef struct {
	void *ctx;
	bool (*read)(void *ctx, uint32_t address, uint8_t *data, uint32_t len);
	bool (*write)(void *ctx, uint32_t address, const uint8_t *data, uint32_t len);
} jl_store_io;

typedef struct { uint32_t address, size; } jl_store_place;            /* size of one of the two places */

bool jl_store_write(const jl_store_io *io, const jl_store_place *p, const uint8_t *data, uint32_t len);
/* Returns the length, 0 if there is no valid record. */
uint32_t jl_store_read(const jl_store_io *io, const jl_store_place *p, uint8_t *data, uint32_t room);

#endif
