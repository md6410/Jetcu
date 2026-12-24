/* The head of the program: for which board, and which version. BUILD comes from the Makefile.
 * In Keil keil/finish.ps1 writes it into the program after the build. */
#include "update/port/rt1064/jl_update_rt1064.h"

#ifndef BUILD
#define BUILD ""
#endif

JL_UPDATE_RT1064_HEAD("V7", BUILD);
