/*
 * The loader: the first program after a reset. It finishes an update if there is one, checks
 * the program and starts it, with a watchdog that also catches a program that does not come
 * up. It never replaces itself, so keep it small and finished.
 */
#include "jl_update_rt1064.h"
#include "mcu/rt1064/jl_rt.h"

void jl_rt_tick_hook(void) { }

/* The journal as a programmer writes it together with the loader: empty. What it said before
 * belongs to the programs before. 8 KB of 0xFF */
#define E4(x) x, x, x, x
__attribute__((section(".journal"), used)) static const uint64_t journal[1024] = { E4(E4(E4(E4(E4(0xFFFFFFFFFFFFFFFFu))))) };

int main(void)
{
	jl_update_flash f = jl_update_rt1064(0);

	jl_rt_time_start(8);                         /* the flash functions need the counter */
	jl_rt_watchdog_start(16);                    /* 8 s; it is fed while the flash works */
	if (jl_update_boot(&f)) {
		jl_rt_watchdog_feed();
		jl_rt_start_program(JL_UPDATE_RT1064_RUN + 0x400u);
	}
	for (;;) {                                   /* nothing to start: all pins stay as after a reset */
		jl_rt_watchdog_feed();
		jl_rt_sleep();
	}
}
