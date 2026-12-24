#include "jl_update_rt1064.h"
#include "mcu/rt1064/jl_rt.h"

jl_update_flash jl_update_rt1064(const char *board)
{
	jl_update_flash f;

	f.ctx = 0;
	f.data = (const uint8_t *)0x70000000u;
	f.erase = jl_rt_flash_erase;
	f.write = jl_rt_flash_write;
	f.journal = JL_RT_FLASH_FIRST;
	f.run = JL_UPDATE_RT1064_RUN - 0x70000000u;
	f.room = JL_UPDATE_RT1064_ROOM;
	f.fresh = f.run + f.room;
	f.old = f.fresh + f.room;
	f.address = JL_UPDATE_RT1064_RUN;
	f.board = board;
	return f;
}
