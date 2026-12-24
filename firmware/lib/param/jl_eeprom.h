/*
 * An EEPROM that nobody has to wait for. All of it that is used has a copy in RAM: reading
 * and writing only touch the copy, and jl_eeprom_step() brings changed pages to the chip,
 * one at a time and in the order in which they were written. Each page is read back.
 *
 * Together with jl_store (two places per record) a power cut leaves the older record.
 */
#ifndef JL_EEPROM_H
#define JL_EEPROM_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
	void *ctx;
	/* write: within one page, returns before the chip has finished. While the chip writes
	 * it does not answer, then both return false. */
	bool (*read)(void *ctx, uint32_t address, uint8_t *data, uint32_t len);
	bool (*write)(void *ctx, uint32_t address, const uint8_t *data, uint32_t len);
} jl_eeprom_io;

typedef struct {
	jl_eeprom_io io;
	uint8_t *copy;                   /* size bytes */
	uint16_t *order;                 /* one per page */
	uint32_t size, page;             /* a page has at most 128 bytes */

	uint16_t last;
	uint32_t at, since;
	int tries;
	bool good, writing;
	uint32_t failures;               /* pages that could not be written */
} jl_eeprom;

/* Reads everything. False: the chip does not answer, and nothing will be written. */
bool jl_eeprom_load(jl_eeprom *e);
bool jl_eeprom_read(void *e, uint32_t address, uint8_t *data, uint32_t len);          /* for jl_store_io */
bool jl_eeprom_write(void *e, uint32_t address, const uint8_t *data, uint32_t len);
/* Every few ms. Takes one bus transfer at most. Returns false once for a page that failed. */
bool jl_eeprom_step(jl_eeprom *e, uint32_t now_ms);
bool jl_eeprom_idle(const jl_eeprom *e);     /* all is in the chip */

#endif
