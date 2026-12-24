#include "jl_update.h"

#define MAGIC 0x4A4C4A4Cu
#define PAGES (JL_UPDATE_SECTOR / JL_UPDATE_PAGE)        /* records per sector */
#define RECORD 16u

uint32_t jl_crc32(uint32_t before, const uint8_t *data, uint32_t len)
{
	static const uint32_t part[16] = {
		0x00000000u, 0x1DB71064u, 0x3B6E20C8u, 0x26D930ACu, 0x76DC4190u, 0x6B6B51F4u, 0x4DB26158u, 0x5005713Cu,
		0xEDB88320u, 0xF00F9344u, 0xD6D6A3E8u, 0xCB61B38Cu, 0x9B64C2B0u, 0x86D3D2D4u, 0xA00AE278u, 0xBDBDF21Cu
	};
	uint32_t c = ~before;

	while (len--) {
		c ^= *data++;
		c = c >> 4 ^ part[c & 15u];
		c = c >> 4 ^ part[c & 15u];
	}
	return ~c;
}

static uint32_t rd(const uint8_t *d) { return (uint32_t)d[0] | (uint32_t)d[1] << 8 | (uint32_t)d[2] << 16 | (uint32_t)d[3] << 24; }
static void wr(uint8_t *d, uint32_t v) { int i; for (i = 0; i < 4; i++) d[i] = (uint8_t)(v >> 8 * i); }

const char *jl_image_error(const uint8_t *image, uint32_t room, uint32_t address, const char *board)
{
	uint32_t size, vectors, i;

	if (room < JL_IMAGE_HEAD || rd(image) != JL_IMAGE_MAGIC)
		return "this is not a program for the ECU";
	size = rd(image + 8);
	if (size <= JL_IMAGE_HEAD || size > room)
		return "the program is not complete";
	if (jl_crc32(0, image + 8, size - 8u) != rd(image + 4))
		return "the program is damaged";
	if (image[31] || image[63])
		return "this is not a program for the ECU";
	for (i = 0; board && i < 12u; i++) {
		if (image[20u + i] != (uint8_t)board[i])
			return "the program is for another board";
		if (!board[i])
			break;
	}
	vectors = rd(image + 16);
	if (rd(image + 12) != address || vectors < address || vectors - address > size - 8u || (vectors & 127u))
		return "the program is for another place in the memory";
	return 0;
}

/* ----------------------------------------------------------------- journal */

static bool read_record(const uint8_t *d, jl_update_record *r)
{
	if (rd(d) != MAGIC || jl_crc32(0, d, RECORD - 4u) != rd(d + RECORD - 4u) || d[8] > JL_UPDATE_RESTORE)
		return false;
	r->number = rd(d + 4);
	r->state = d[8];
	r->tries = d[9];
	r->result = d[10];
	return true;
}

static bool blank(const uint8_t *d, uint32_t n)
{
	while (n--)
		if (*d++ != 0xFFu)
			return false;
	return true;
}

static jl_update_record find(const jl_update_flash *f, uint32_t *page)       /* the newest good record */
{
	jl_update_record best = { JL_UPDATE_IDLE, 0, JL_UPDATE_NOTHING, 0 }, r;
	uint32_t i;

	*page = 2u * PAGES;
	for (i = 0; i < 2u * PAGES; i++)
		if (read_record(f->data + f->journal + i * JL_UPDATE_PAGE, &r) && (*page == 2u * PAGES || r.number > best.number)) {
			best = r;
			*page = i;
		}
	return best;
}

jl_update_record jl_update_read(const jl_update_flash *f)
{
	uint32_t page;
	return find(f, &page);
}

/* The next free page of the sector with the newest record. If there is none, the other sector:
 * until its first page is written, the newest record is still in this one. */
static bool note(const jl_update_flash *f, jl_update_state state, uint32_t tries, jl_update_result result)
{
	uint8_t d[RECORD] = { 0 };
	jl_update_record r;
	uint32_t page, sector, at, i, turn;

	r = find(f, &page);
	wr(d, MAGIC);
	wr(d + 4, r.number + 1u);
	d[8] = (uint8_t)state;
	d[9] = (uint8_t)tries;
	d[10] = (uint8_t)result;
	wr(d + RECORD - 4u, jl_crc32(0, d, RECORD - 4u));

	sector = page == 2u * PAGES ? 1u : page / PAGES;
	at = page == 2u * PAGES ? PAGES : page % PAGES + 1u;
	for (turn = 0; turn < 2u; turn++) {
		for (; at < PAGES; at++) {
			uint32_t to = f->journal + sector * JL_UPDATE_SECTOR + at * JL_UPDATE_PAGE;
			if (!blank(f->data + to, JL_UPDATE_PAGE))
				continue;                /* a power cut while this one was written */
			if (f->write(f->ctx, to, d, RECORD)) {
				for (i = 0; i < RECORD && f->data[to + i] == d[i]; i++)
					;
				if (i == RECORD)
					return true;
			}
		}
		if (turn)
			break;
		sector ^= 1u;
		at = 0;
		if (!f->erase(f->ctx, f->journal + sector * JL_UPDATE_SECTOR, JL_UPDATE_SECTOR))
			break;
	}
	return false;
}

/* ---------------------------------------------------------------- programs */

static const char *place_error(const jl_update_flash *f, uint32_t place)
{
	return jl_image_error(f->data + place, f->room, f->address, f->board);
}

const jl_image *jl_update_head(const jl_update_flash *f, uint32_t place)
{
	return place_error(f, place) ? 0 : (const jl_image *)(const void *)(f->data + place);
}

static bool put(const jl_update_flash *f, uint32_t place, const uint8_t *from, uint32_t len)
{
	uint8_t d[JL_UPDATE_PAGE];
	uint32_t at, i;

	for (at = 0; at < len; at += JL_UPDATE_BLOCK)
		if (!f->erase(f->ctx, place + at, JL_UPDATE_BLOCK))
			return false;
	for (at = 0; at < len; at += JL_UPDATE_PAGE) {
		for (i = 0; i < JL_UPDATE_PAGE; i++)
			d[i] = at + i < len ? from[at + i] : 0xFFu;
		if (!f->write(f->ctx, place + at, d, JL_UPDATE_PAGE))
			return false;
	}
	for (at = 0; at < len; at++)
		if (f->data[place + at] != from[at])
			return false;
	return true;
}

const char *jl_update_install(const jl_update_flash *f, const uint8_t *image, uint32_t len)
{
	const char *error = jl_image_error(image, len < f->room ? len : f->room, f->address, f->board);
	jl_update_record r = jl_update_read(f);

	if (error)
		return error;
	if (r.state != JL_UPDATE_IDLE)
		return "the last update is not finished yet";
	if (!put(f, f->fresh, image, rd(image + 8)) || !note(f, JL_UPDATE_SAVE, 0, JL_UPDATE_NOTHING))
		return "the flash cannot be written";
	return 0;
}

bool jl_update_confirm(const jl_update_flash *f)
{
	return jl_update_read(f).state != JL_UPDATE_TRIAL || note(f, JL_UPDATE_IDLE, 0, JL_UPDATE_DONE);
}

static bool move(const jl_update_flash *f, uint32_t from, uint32_t to)
{
	return put(f, to, f->data + from, rd(f->data + from + 8)) && !place_error(f, to);
}

bool jl_update_boot(const jl_update_flash *f)
{
	bool good = true;                            /* the journal can be written */
	int steps;

	for (steps = 0; good && steps < 12; steps++) {
		jl_update_record r = jl_update_read(f);
		jl_update_state next = JL_UPDATE_IDLE;
		jl_update_result result = JL_UPDATE_NOTHING;
		bool run = !place_error(f, f->run), fresh, old;
		if (r.state == JL_UPDATE_IDLE && run)
			return true;                         /* the normal start */
		fresh = !place_error(f, f->fresh);
		old = !place_error(f, f->old);
		switch (r.state) {
		case JL_UPDATE_SAVE:
			if (!run || move(f, f->run, f->old))
				next = JL_UPDATE_INSTALL;
			else
				result = JL_UPDATE_FAILED;
			break;
		case JL_UPDATE_INSTALL:
			next = fresh && move(f, f->fresh, f->run) ? JL_UPDATE_TRIAL : JL_UPDATE_RESTORE;
			break;
		case JL_UPDATE_TRIAL:
			if (run && (r.tries < JL_UPDATE_TRIES || !old)) {
				(void)note(f, JL_UPDATE_TRIAL, r.tries < 255u ? r.tries + 1u : 255u, JL_UPDATE_NOTHING);
				return true;
			}
			next = JL_UPDATE_RESTORE;
			break;
		case JL_UPDATE_RESTORE:
			if (old && move(f, f->old, f->run))
				result = JL_UPDATE_FELL_BACK;
			else if (!run && !old && fresh)
				next = JL_UPDATE_INSTALL;
			else
				result = JL_UPDATE_FAILED;
			break;
		default:                                 /* no program where it should be */
			if (!old && !fresh)
				return false;
			next = old ? JL_UPDATE_RESTORE : JL_UPDATE_INSTALL;
			break;
		}
		good = note(f, next, 0, result);
	}
	return !place_error(f, f->run);
}
