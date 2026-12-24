/*
 * How registers are reached. A test can move them to normal memory with -DJL_RT_FAKE.
 */
#ifndef JL_RT_AT_H
#define JL_RT_AT_H

#include <stdint.h>

#ifdef JL_RT_FAKE
extern uint8_t *jl_rt_fake(uint32_t address);
#define JL_RT_AT(type, address) ((volatile type *)(void *)jl_rt_fake(address))
#else
#define JL_RT_AT(type, address) ((volatile type *)(address))
#endif

#define JL_RT_CCGR(n) JL_RT_AT(uint32_t, 0x400FC068u + 4u * (n))
#define JL_RT_NVIC_ISER(irq) JL_RT_AT(uint32_t, 0xE000E100u + 4u * ((irq) / 32u))
#define JL_RT_NVIC_ICER(irq) JL_RT_AT(uint32_t, 0xE000E180u + 4u * ((irq) / 32u))
#define JL_RT_NVIC_IPR(irq) JL_RT_AT(uint8_t, 0xE000E400u + (irq))

#endif
