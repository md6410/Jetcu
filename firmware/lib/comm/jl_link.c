#include "jl_link.h"
#include "jl_proto.h"

uint32_t jl_link_build(uint8_t *out, uint8_t type, uint8_t seq, const uint8_t *data, uint32_t len)
{
	uint32_t k, crc;

	if (len > JL_LINK_MAX)
		return 0;
	out[0] = 0xA5;
	out[1] = 0x5A;
	out[2] = type;
	out[3] = seq;
	out[4] = (uint8_t)(len & 0xFFu);
	out[5] = (uint8_t)(len >> 8);
	for (k = 0; k < len; k++)
		out[6 + k] = data[k];
	crc = jl_crc(JL_CRC_16_CCITT, out + 2, len + 4);
	out[6 + len] = (uint8_t)(crc & 0xFFu);
	out[7 + len] = (uint8_t)(crc >> 8);
	return len + JL_LINK_EXTRA;
}

static void drop(jl_link *l, uint32_t n)
{
	uint32_t k;
	for (k = n; k < l->have; k++)
		l->frame[k - n] = l->frame[k];
	l->have -= n;
}

/* Drops the first byte and looks for the next possible start. */
static void resync(jl_link *l)
{
	uint32_t from = 1;
	while (from < l->have && !(l->frame[from] == 0xA5 && (from + 1 == l->have || l->frame[from + 1] == 0x5A)))
		from++;
	drop(l, from);
}

bool jl_link_byte(jl_link *l, uint8_t byte)
{
	drop(l, l->used);                    /* the frame that has been read; more can follow after an error */
	l->used = 0;
	l->frame[l->have++] = byte;
	for (;;) {
		uint32_t len;
		if (l->have == 0 || (l->have == 1 && l->frame[0] == 0xA5))
			return false;
		if (l->frame[0] != 0xA5 || l->frame[1] != 0x5A) {
			resync(l);
			continue;
		}
		if (l->have < 6)
			return false;
		len = jl_link_len(l);
		if (len <= JL_LINK_MAX) {
			if (l->have < len + JL_LINK_EXTRA)
				return false;
			if (jl_crc(JL_CRC_16_CCITT, l->frame + 2, len + 4) ==
			    ((uint32_t)l->frame[6 + len] | (uint32_t)l->frame[7 + len] << 8)) {
				l->used = len + JL_LINK_EXTRA;
				l->good++;
				return true;
			}
		}
		l->bad++;
		resync(l);
	}
}
