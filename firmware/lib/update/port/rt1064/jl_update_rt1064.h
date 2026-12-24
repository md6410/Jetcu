/*
 * jl_update on the RT1064 with its internal flash of 4 MB:
 *
 *   0x000000  loader, 64 KB. Only a programmer writes it
 *   0x010000  journal, 8 KB
 *   0x020000  RUN, 1 MB    linked with rt1064_slot.ld
 *   0x120000  NEW, 1 MB
 *   0x220000  OLD, 1 MB
 *   0x320000  free
 *
 * The loader is loader.c with jl_update.c, jl_rt_start.c, jl_rt_system.c and jl_rt_flash.c,
 * linked with rt1064_loader.ld. image.py makes the files. See firmware/board/v7/Makefile.
 */
#ifndef JL_UPDATE_RT1064_H
#define JL_UPDATE_RT1064_H

#include "update/jl_update.h"

#define JL_UPDATE_RT1064_RUN 0x70020000u
#define JL_UPDATE_RT1064_ROOM 0x100000u

/* A program has to have this once. Its size and check value are filled in by image.py. */
#define JL_UPDATE_RT1064_HEAD(board, version) \
	__attribute__((section(".image_head"), used)) const jl_image jl_image_head = \
		{ JL_IMAGE_MAGIC, 0, 0, JL_UPDATE_RT1064_RUN, JL_UPDATE_RT1064_RUN + 0x400u, board, version }

extern const jl_image jl_image_head;
/* board: as in the head, or 0 */
jl_update_flash jl_update_rt1064(const char *board);

#endif
