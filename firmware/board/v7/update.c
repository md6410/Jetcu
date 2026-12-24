/*
 * A new program for this processor from the station: checks, writing, and the trial after
 * it. The loader does the rest, see firmware/lib/update.
 */
#include "board.h"
#include "mcu/rt1064/jl_rt.h"
#include "update/port/rt1064/jl_update_rt1064.h"

#define GOOD_AFTER_MS 10000u         /* it runs for so long and has heard the station: keep it */
#define BAD_AFTER_MS 60000u          /* nothing heard: start again. After three times the old one comes back */

static uint8_t buffer[512u * 1024u] __attribute__((section(".slow")));
static jl_update_flash flash;
static char before[sizeof ((jl_image *)0)->version];

static const char *check(void *ctx, const uint8_t *file, uint32_t len)
{
	(void)ctx;
	return jl_image_error(file, len, flash.address, flash.board);
}

static const char *install(void *ctx, const uint8_t *file, uint32_t len)
{
	const char *error;

	(void)ctx;
	error = board_pause(true);
	if (!error)
		error = file ? jl_update_install(&flash, file, len) : jl_update_install(&flash, flash.data + flash.old, flash.room);
	if (!error)
		jl_rt_restart();
	(void)board_pause(false);
	return error;
}

static ecu_update update = { buffer, sizeof buffer, 0, 0, 0, false, check, install };

ecu_update *update_start(void)
{
	const jl_image *old;
	jl_update_record r;
	uint32_t i;

	flash = jl_update_rt1064(jl_image_head.board);
	r = jl_update_read(&flash);
	old = jl_update_head(&flash, flash.old);
	update.version = jl_image_head.version;
	update.result = r.result;
	update.trial = r.state == JL_UPDATE_TRIAL;
	if (old && old->crc != jl_image_head.crc) {      /* after going back both are the same */
		for (i = 0; i < sizeof before; i++)
			before[i] = old->version[i];
		update.previous = before;
	}
	return &update;
}

void update_step(ecu_app *a, uint32_t now, bool clocks_good)
{
	if (!update.trial || ecu_busy(a))                /* the flash holds everything up for a moment */
		return;
	if (now >= GOOD_AFTER_MS && a->station_seen && clocks_good && jl_update_confirm(&flash)) {
		update.trial = false;
		update.result = JL_UPDATE_DONE;
		a->send_update = true;
	} else if (now >= BAD_AFTER_MS)
		jl_rt_restart();
}
