/*
 * Frames for a serial line or a web socket: two start bytes, type, sequence number,
 * length, up to JL_LINK_MAX bytes and a CRC. Lost or damaged frames are dropped.
 */
#ifndef JL_LINK_H
#define JL_LINK_H

#include <stdbool.h>
#include <stdint.h>

#define JL_LINK_MAX 512
#define JL_LINK_EXTRA 8

typedef struct {
	uint8_t frame[JL_LINK_MAX + JL_LINK_EXTRA];
	uint32_t have, used;
	uint32_t good, bad;
} jl_link;

/* Give received bytes one by one. True: a frame is complete, see the functions below. */
bool jl_link_byte(jl_link *l, uint8_t byte);
static inline uint8_t jl_link_type(const jl_link *l) { return l->frame[2]; }
static inline uint8_t jl_link_seq(const jl_link *l) { return l->frame[3]; }
static inline uint32_t jl_link_len(const jl_link *l) { return (uint32_t)l->frame[4] | (uint32_t)l->frame[5] << 8; }
static inline const uint8_t *jl_link_data(const jl_link *l) { return l->frame + 6; }

/* Builds a frame in out (len + JL_LINK_EXTRA bytes) and returns its length. */
uint32_t jl_link_build(uint8_t *out, uint8_t type, uint8_t seq, const uint8_t *data, uint32_t len);

#endif
