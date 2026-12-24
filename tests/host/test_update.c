/* Updates of the program with a simulated flash: every way through the loader, and a power
 * cut or a failure of the flash at every single operation. */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "update/jl_update.h"

static int checks, failures;
#define CHECK(x) do { checks++; if (!(x)) { failures++; printf("%s:%d: %s\n", __FILE__, __LINE__, #x); } } while (0)

enum { ROOM = 3 * 65536, JOURNAL = 65536, RUN = 131072, FRESH = RUN + ROOM, OLD = FRESH + ROOM, SIZE = OLD + ROOM, ADDRESS = 0x70020000 };
static _Alignas(8) uint8_t flash[SIZE], file[4][ROOM];
static uint32_t length[4];
static long op, cut_at = -1, bad_from = -1, bad_to = -1;         /* numbers of operations */
static int earlier;                       /* records that are in the journal already */
static long noted[64];                    /* operations on the journal */
static int notes;
static jmp_buf power;
static unsigned seed = 1;

static unsigned rnd(void) { return seed = seed * 1103515245u + 12345u, seed >> 8; }

/* A cut leaves a part of the work, with some bits in between */
static bool erase(void *ctx, uint32_t at, uint32_t size)
{
	uint32_t i;
	(void)ctx;
	CHECK((size == 4096 || size == 65536) && at % size == 0 && at >= JOURNAL && at + size <= SIZE);
	op++;
	if (at < RUN && notes < 64) noted[notes++] = op;
	if (op == cut_at) {
		uint32_t to = rnd() % (size + 1);
		for (i = 0; i < to; i++) flash[at + i] = 0xFF;
		for (; i < size && i < to + 300; i++) flash[at + i] |= (uint8_t)rnd();
		longjmp(power, 1);
	}
	if (op >= bad_from && op < bad_to)
		return op & 1;                       /* a failure that is told or not */
	memset(flash + at, 0xFF, size);
	return true;
}

static bool write(void *ctx, uint32_t at, const uint8_t *d, uint32_t len)
{
	uint32_t i;
	(void)ctx;
	CHECK(at % 256 == 0 && len > 0 && len <= 256 && at >= JOURNAL && at + len <= SIZE && !(d >= flash && d < flash + SIZE));
	op++;
	if (at < RUN && notes < 64) noted[notes++] = op;
	if (op == cut_at) {
		uint32_t to = rnd() % (len + 1);
		for (i = 0; i < to; i++) flash[at + i] &= d[i];
		if (i < len) flash[at + i] &= (uint8_t)(d[i] | rnd());
		longjmp(power, 1);
	}
	if (op >= bad_from && op < bad_to)
		return op & 1;
	for (i = 0; i < len; i++) flash[at + i] &= d[i];
	return true;
}

static const jl_update_flash f = { 0, flash, erase, write, JOURNAL, RUN, FRESH, OLD, ROOM, ADDRESS, "V7" };

static void make(int n, uint32_t len, const char *board, uint32_t address)
{
	jl_image h;
	uint32_t i;
	for (i = 0; i < ROOM; i++) file[n][i] = (uint8_t)(rnd() >> 3);
	memset(&h, 0, sizeof h);
	h.magic = JL_IMAGE_MAGIC;
	h.size = len;
	h.address = address;
	h.vectors = address + 1024;
	strcpy(h.board, board);
	sprintf(h.version, "version %d", n);
	memcpy(file[n], &h, sizeof h);
	h.crc = jl_crc32(0, file[n] + 8, len - 8);
	memcpy(file[n], &h, sizeof h);
	length[n] = len;
}

static bool is(uint32_t place, int n) { return memcmp(flash + place, file[n], length[n]) == 0; }
static void put(uint32_t place, int n) { memset(flash + place, 0xFF, ROOM); memcpy(flash + place, file[n], length[n]); }
static void fresh_board(void)
{
	int i;
	memset(flash, 0xFF, sizeof flash);
	put(RUN, 0);
	for (i = 0; i < earlier; i++) {
		uint32_t r[4] = { 0x4A4C4A4C, (uint32_t)i + 1, JL_UPDATE_IDLE | JL_UPDATE_DONE << 16, 0 };
		r[3] = jl_crc32(0, (const uint8_t *)r, 12);
		memcpy(flash + JOURNAL + 256 * i, r, 16);
	}
	op = notes = 0;
	cut_at = bad_from = bad_to = -1;
}

static void test_image(void)
{
	static uint8_t x[ROOM];
	uint32_t i;
	CHECK(jl_crc32(0, (const uint8_t *)"123456789", 9) == 0xCBF43926u && sizeof(jl_image) == JL_IMAGE_HEAD);
	CHECK(jl_crc32(jl_crc32(0, (const uint8_t *)"1234", 4), (const uint8_t *)"56789", 5) == 0xCBF43926u);
	CHECK(!jl_image_error(file[0], ROOM, ADDRESS, "V7") && !jl_image_error(file[0], length[0], ADDRESS, 0));
	CHECK(jl_image_error(file[0], length[0] - 1, ADDRESS, "V7") && jl_image_error(file[0], 10, ADDRESS, "V7"));
	CHECK(jl_image_error(file[0], ROOM, ADDRESS + 65536, "V7") && jl_image_error(file[0], ROOM, ADDRESS, "V8") && jl_image_error(file[0], ROOM, ADDRESS, "V"));
	for (i = 0; i < length[0]; i += i < 80 ? 1 : 997) {
		memcpy(x, file[0], length[0]);
		x[i] ^= (uint8_t)(1u << i % 8);
		CHECK(jl_image_error(x, ROOM, ADDRESS, "V7"));
	}
}

static void test_normal(void)
{
	jl_update_record r;
	int n, k;
	fresh_board();
	CHECK(jl_update_boot(&f) && op == 0);                /* nothing is written without an update */
	CHECK(jl_update_confirm(&f) && op == 0);
	CHECK(!jl_update_head(&f, OLD) && strcmp(jl_update_head(&f, RUN)->version, "version 0") == 0);
	for (n = 1; n < 40; n++) {                           /* the journal goes round more than once */
		int to = n % 3, from = (n + 2) % 3;
		CHECK(!jl_update_install(&f, file[to], length[to]) && is(RUN, from));
		CHECK(jl_update_install(&f, file[to], length[to]));      /* not twice */
		CHECK(jl_update_boot(&f) && is(RUN, to) && is(OLD, from));
		r = jl_update_read(&f);
		CHECK(r.state == JL_UPDATE_TRIAL && r.tries == 1);
		if (n & 1) CHECK(jl_update_boot(&f));
		CHECK(jl_update_confirm(&f));
		r = jl_update_read(&f);
		CHECK(r.state == JL_UPDATE_IDLE && r.result == JL_UPDATE_DONE);
		for (k = 0; k < 3; k++) CHECK(jl_update_boot(&f) && is(RUN, to));
	}
	/* never confirmed: three starts, then the old one is back */
	CHECK(!jl_update_install(&f, file[1], length[1]));
	for (k = 0; k < 3; k++) CHECK(jl_update_boot(&f) && is(RUN, 1));
	CHECK(jl_update_boot(&f) && is(RUN, 0));
	r = jl_update_read(&f);
	CHECK(r.state == JL_UPDATE_IDLE && r.result == JL_UPDATE_FELL_BACK);
	/* back to the program before by the owner */
	CHECK(!jl_update_install(&f, file[2], length[2]) && jl_update_boot(&f) && jl_update_confirm(&f) && is(RUN, 2) && is(OLD, 0));
	CHECK(!jl_update_install(&f, flash + OLD, ROOM) && jl_update_boot(&f) && jl_update_confirm(&f) && is(RUN, 0) && is(OLD, 2));
	/* wrong files change nothing */
	op = 0;
	CHECK(jl_update_install(&f, file[3], length[3]) && jl_update_install(&f, file[1], length[1] - 1) && op == 0);
	/* the running program is damaged */
	flash[RUN + 5000] ^= 1;
	CHECK(jl_update_boot(&f) && is(RUN, 2));
	flash[RUN + 5000] ^= 1; flash[OLD + 5000] ^= 1;
	CHECK(jl_update_boot(&f) && is(RUN, 0));             /* that is what was in NEW */
	CHECK(jl_update_confirm(&f));
	flash[RUN + 5000] ^= 1; flash[FRESH + 5000] ^= 1;
	CHECK(!jl_update_boot(&f));
	/* the new one is damaged before it is copied */
	fresh_board();
	CHECK(!jl_update_install(&f, file[1], length[1]));
	memset(flash + FRESH, 0xFF, 65536);
	CHECK(jl_update_boot(&f) && is(RUN, 0) && jl_update_read(&f).result == JL_UPDATE_FELL_BACK);
	/* first program without any before, never confirmed: better than none */
	fresh_board();
	memset(flash + RUN, 0xFF, ROOM);
	CHECK(!jl_update_boot(&f));
	put(FRESH, 1);
	for (k = 0; k < 8; k++) CHECK(jl_update_boot(&f) && is(RUN, 1));
}

/* One whole update. kind 0: good program. 1: never confirmed. Cuts at operation number cut, and then every "again" operations */
static bool run(int kind, long cut, long again)
{
	volatile int stage = 0, starts = 0;
	fresh_board();
	put(OLD, 2);
	cut_at = cut;
	if (setjmp(power)) {
		cut_at = again ? op + again : -1;
		starts++;
	}
	if (starts > 100000 || (stage && !is(RUN, 0) && !is(RUN, 1) && jl_update_read(&f).state == JL_UPDATE_IDLE))
		return false;
	if (stage == 0) {
		CHECK(is(RUN, 0) && jl_update_boot(&f));     /* the running one is not touched yet */
		if (jl_update_read(&f).state == JL_UPDATE_IDLE)
			CHECK(!jl_update_install(&f, file[1], length[1]));
		stage = 1;
	}
	for (;;) {
		jl_update_record r;
		if (!jl_update_boot(&f) || !(is(RUN, 0) || is(RUN, 1)))
			return false;
		r = jl_update_read(&f);
		if (r.state == JL_UPDATE_IDLE)
			break;
		if (r.state != JL_UPDATE_TRIAL || !is(RUN, 1))
			return false;
		if (kind == 0 && !jl_update_confirm(&f))
			return false;
	}
	/* The good one is in, unless the cuts have used up its three starts */
	return kind ? is(RUN, 0) : is(RUN, 1) || cut >= 0;
}

static void test_cuts(long k)
{
	long n, all;
	{
		CHECK(run((int)k, -1, 0));
		all = op;
		/* cuts while the journal is written, also where it changes to its other sector */
		for (earlier = 8; earlier <= 16; earlier++) {
			long at[64];
			int i, count;
			CHECK(run((int)k, -1, 0));
			count = notes;
			memcpy(at, noted, sizeof at);
			for (i = 0; i < 4 * count; i++)
				CHECK(run((int)k, at[i / 4] + (i & 1), 0) && (k || is(RUN, 1)));
		}
		earlier = 0;
		for (n = 1; n <= all; n++) {
			checks++;
			if (!run((int)k, n, 0)) { failures++; printf("power cut at operation %ld of %ld, kind %ld\n", n, all, k); }
			if (k == 0) CHECK(is(RUN, 1));               /* one cut never costs the update */
		}
		for (n = 1; n <= all; n += 13) {
			long again = 600 + (long)(rnd() % 1500);
			checks++;
			if (!run((int)k, n, again)) { failures++; printf("power cuts from operation %ld, every %ld, kind %ld\n", n, again, k); }
		}
	}
}

/* Operations that fail: a good program is there whenever the flash can be written again */
static void test_bad_flash(void)
{
	long n, all;
	int k;
	CHECK(run(0, -1, 0));
	all = op;
	for (n = 1; n <= all; n += 3) {
		fresh_board();
		put(OLD, 2);
		bad_from = n; bad_to = n + 1 + (long)(rnd() % 3);
		if (!jl_update_install(&f, file[1], length[1]) || jl_update_read(&f).state != JL_UPDATE_IDLE)
			for (k = 0; k < 6; k++) (void)jl_update_boot(&f);
		CHECK(jl_update_boot(&f) && (is(RUN, 0) || is(RUN, 1)));
	}
	/* nothing can be written any more: the running one stays */
	fresh_board();
	bad_from = 0; bad_to = 1000000;
	CHECK(jl_update_install(&f, file[1], length[1]) && jl_update_boot(&f) && is(RUN, 0));
}

int main(int n, char **arg)
{
	int part = n > 1 ? atoi(arg[1]) : 0;                 /* 1, 2: only cuts, side by side */
	make(0, 20001, "V7", ADDRESS);
	make(1, 65536 + 512, "V7", ADDRESS);
	make(2, 9000, "V7", ADDRESS);
	make(3, 9000, "V8", ADDRESS);
	if (part)
		test_cuts(part - 1);
	else {
		test_image();
		test_normal();
		test_bad_flash();
	}
	printf("update: %d checks, %d failures\n", checks, failures);
	return failures != 0;
}
