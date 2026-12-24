/*
 * jl_update: a new program for a processor that runs directly from its flash. A small loader,
 * which is never replaced, copies programs between three places of the flash:
 *
 *   RUN  the program that runs. It is always linked for this place
 *   NEW  a program that has just been received
 *   OLD  the program before
 *
 * What is going on is kept in a journal in the flash. Every step can be repeated, so a power
 * cut at any moment leaves a processor that starts. A new program is on trial until it calls
 * jl_update_confirm(). If it does not do so in three starts, the old one comes back.
 *
 * No hardware in here: the flash is reached through jl_update_flash.
 */
#ifndef JL_UPDATE_H
#define JL_UPDATE_H

#include <stdbool.h>
#include <stdint.h>

#define JL_IMAGE_MAGIC 0x31494C4Au       /* "JLI1" */
#define JL_IMAGE_HEAD 64u

/* The first 64 bytes of a program. size and crc are filled in after linking (image.py). */
typedef struct {
	uint32_t magic;
	uint32_t crc;                    /* CRC-32 of everything after this number */
	uint32_t size;                   /* of the whole program with this head */
	uint32_t address;                /* where it has to be to run */
	uint32_t vectors;                /* address of its vector table */
	char board[12], version[32];     /* both end with 0 */
} jl_image;

#define JL_UPDATE_SECTOR 4096u
#define JL_UPDATE_BLOCK 65536u
#define JL_UPDATE_PAGE 256u
#define JL_UPDATE_TRIES 3u

typedef struct {
	void *ctx;
	const uint8_t *data;             /* the flash as normal memory */
	/* size is JL_UPDATE_SECTOR or JL_UPDATE_BLOCK, offset a multiple of it */
	bool (*erase)(void *ctx, uint32_t offset, uint32_t size);
	/* offset is a multiple of JL_UPDATE_PAGE, len at most one page. data is not in the flash */
	bool (*write)(void *ctx, uint32_t offset, const uint8_t *data, uint32_t len);
	uint32_t journal;                /* offset of two sectors */
	uint32_t run, fresh, old, room;  /* offsets of the three places and their size, multiples of a block */
	uint32_t address;                /* of the place RUN for the processor */
	const char *board;               /* programs for others are refused. 0: not checked */
} jl_update_flash;

typedef enum { JL_UPDATE_IDLE = 0, JL_UPDATE_SAVE, JL_UPDATE_INSTALL, JL_UPDATE_TRIAL, JL_UPDATE_RESTORE } jl_update_state;
typedef enum { JL_UPDATE_NOTHING = 0, JL_UPDATE_DONE, JL_UPDATE_FELL_BACK, JL_UPDATE_FAILED } jl_update_result;
typedef struct { uint8_t state, tries, result; uint32_t number; } jl_update_record;

uint32_t jl_crc32(uint32_t before, const uint8_t *data, uint32_t len);       /* start with before = 0 */

/* What is wrong with a program for this place, or 0 */
const char *jl_image_error(const uint8_t *image, uint32_t room, uint32_t address, const char *board);

/* ---- for the program */

/* What the journal says now, and how the last update ended */
jl_update_record jl_update_read(const jl_update_flash *f);
/* Puts a program into the place NEW. The loader does the rest at the next start. The program
 * may also be the one in the place OLD: that is the way back. Takes some seconds. */
const char *jl_update_install(const jl_update_flash *f, const uint8_t *image, uint32_t len);
/* The running program is good. Does nothing if it is not on trial. */
bool jl_update_confirm(const jl_update_flash *f);
/* Head of the program in a place, 0 if there is no good one */
const jl_image *jl_update_head(const jl_update_flash *f, uint32_t place);

/* ---- for the loader */

/* Does what is left to do. True: there is a good program in the place RUN, start it.
 * Call it once per start, because it counts the starts of a program on trial. */
bool jl_update_boot(const jl_update_flash *f);

#endif
