#include "jl_eeprom.h"

#define WRITE_MS 20u                 /* 5 ms by the data sheets */
#define TRIES 3

bool jl_eeprom_load(jl_eeprom *e)
{
	uint32_t i, n;
	int k;

	e->last = 0;
	e->failures = 0;
	e->tries = 0;
	e->good = e->writing = false;
	for (i = 0; i < e->size / e->page; i++)
		e->order[i] = 0;
	for (i = 0; i < e->size; i += n) {
		n = e->size - i < 128u ? e->size - i : 128u;
		for (k = 0; k < TRIES && !e->io.read(e->io.ctx, i, e->copy + i, n); k++)
			;
		if (k == TRIES)
			return false;
	}
	e->good = true;
	return true;
}

bool jl_eeprom_read(void *ctx, uint32_t address, uint8_t *data, uint32_t len)
{
	const jl_eeprom *e = ctx;
	uint32_t i;

	if (!e->good || address > e->size || len > e->size - address)
		return false;
	for (i = 0; i < len; i++)
		data[i] = e->copy[address + i];
	return true;
}

bool jl_eeprom_write(void *ctx, uint32_t address, const uint8_t *data, uint32_t len)
{
	jl_eeprom *e = ctx;
	uint32_t i, p;

	if (!e->good || address > e->size || len > e->size - address)
		return false;
	if (e->last > 60000u) {              /* start counting again, the order stays */
		for (i = 0; i < e->size / e->page; i++)
			e->order[i] = (uint16_t)(e->order[i] > 59000u ? e->order[i] - 59000u : (e->order[i] ? 1u : 0u));
		e->last = (uint16_t)(e->last - 59000u);
	}
	e->last++;
	for (i = 0; i < len; i++) {
		p = (address + i) / e->page;
		if (e->copy[address + i] != data[i]) {
			e->copy[address + i] = data[i];
			e->order[p] = e->last;
			if (e->writing && e->at == p)
				e->writing = false;      /* the chip gets it once more */
		}
	}
	return true;
}

bool jl_eeprom_idle(const jl_eeprom *e)
{
	uint32_t i;
	for (i = 0; i < e->size / e->page; i++)
		if (e->order[i])
			return false;
	return true;
}

bool jl_eeprom_step(jl_eeprom *e, uint32_t now_ms)
{
	uint32_t i, best = 0;
	uint8_t back[128];
	bool same = true;

	if (!e->good)
		return true;
	if (e->writing) {
		if (now_ms - e->since < 5u)
			return true;
		if (!e->io.read(e->io.ctx, e->at * e->page, back, e->page)) {
			if (now_ms - e->since < WRITE_MS)
				return true;
			same = false;
		}
		for (i = 0; same && i < e->page; i++)
			same = back[i] == e->copy[e->at * e->page + i];
		e->writing = false;
		if (same || ++e->tries >= TRIES) {
			e->order[e->at] = 0;
			e->tries = 0;
			if (!same)
				e->failures++;
		}
		return same || e->order[e->at];
	}
	for (i = 1; i < e->size / e->page; i++)
		if (e->order[i] && (!e->order[best] || e->order[i] < e->order[best]))
			best = i;
	if (!e->order[best])
		return true;
	if (best != e->at)
		e->tries = 0;
	e->at = best;
	e->since = now_ms;
	e->writing = true;                   /* if this fails, reading back shows it */
	(void)e->io.write(e->io.ctx, best * e->page, e->copy + best * e->page, e->page);
	return true;
}
