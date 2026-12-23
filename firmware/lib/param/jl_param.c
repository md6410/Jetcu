#include "jl_param.h"

typedef union { float f; uint32_t u; } word;

static bool equal(const char *a, const char *b)
{
	while (*a && *a == *b) {
		a++;
		b++;
	}
	return *a == *b;
}

uint32_t jl_param_hash(const char *key)
{
	uint32_t h = 2166136261u;
	while (*key)
		h = (h ^ (uint8_t)*key++) * 16777619u;
	return h;
}

int jl_param_find(const jl_param *t, int count, const char *key)
{
	int i;
	for (i = 0; i < count; i++)
		if (equal(t[i].key, key))
			return i;
	return -1;
}

void jl_param_defaults(const jl_param *t, int count)
{
	int i;
	for (i = 0; i < count; i++)
		*t[i].value = t[i].standard;
}

static bool fits(const jl_param *p, float v)
{
	if (!(v >= p->min && v <= p->max))       /* also false for NaN */
		return false;
	return p->type == JL_PT_FLOAT || v == (float)(int32_t)v;
}

jl_param_result jl_param_set(const jl_param *t, int count, int index, float value, bool running)
{
	if (index < 0 || index >= count)
		return JL_PARAM_UNKNOWN;
	if (running && (t[index].flags & JL_PF_STOPPED))
		return JL_PARAM_LOCKED;
	if (!fits(&t[index], value))
		return JL_PARAM_RANGE;
	*t[index].value = value;
	return JL_PARAM_OK;
}

const char *jl_param_table_error(const jl_param *t, int count)
{
	int i, k;
	for (i = 0; i < count; i++) {
		if (!t[i].value || !t[i].key || !t[i].unit)
			return "entry incomplete";
		if (!fits(&t[i], t[i].standard))
			return t[i].key;
		if (t[i].type == JL_PT_CHOICE) {
			const char *c = t[i].choices;
			float n = 1.0f;
			if (!c)
				return t[i].key;
			for (; *c; c++)
				n += *c == '|' ? 1.0f : 0.0f;
			if (t[i].min != 0.0f || t[i].max != n - 1.0f)
				return t[i].key;
		}
		for (k = 0; k < i; k++)
			if (jl_param_hash(t[k].key) == jl_param_hash(t[i].key) || t[k].value == t[i].value)
				return t[i].key;
	}
	return 0;
}

static void put32(uint8_t *d, uint32_t v)
{
	int k;
	for (k = 0; k < 4; k++)
		d[k] = (uint8_t)(v >> 8 * k);
}

static uint32_t get32(const uint8_t *d)
{
	return (uint32_t)d[0] | (uint32_t)d[1] << 8 | (uint32_t)d[2] << 16 | (uint32_t)d[3] << 24;
}

uint32_t jl_param_save(const jl_param *t, int count, uint8_t *data, uint32_t room)
{
	int i;
	if (room < 8u * (uint32_t)count)
		return 0;
	for (i = 0; i < count; i++) {
		word w;
		w.f = *t[i].value;
		put32(data + 8 * i, jl_param_hash(t[i].key));
		put32(data + 8 * i + 4, w.u);
	}
	return 8u * (uint32_t)count;
}

int jl_param_load(const jl_param *t, int count, const uint8_t *data, uint32_t len)
{
	uint32_t n;
	int i, taken = 0;

	for (n = 0; n + 8u <= len; n += 8u) {
		uint32_t hash = get32(data + n);
		word w;
		w.u = get32(data + n + 4);
		for (i = 0; i < count; i++)
			if (jl_param_hash(t[i].key) == hash) {
				if (fits(&t[i], w.f)) {      /* limits can be new: then the standard stays */
					*t[i].value = w.f;
					taken++;
				}
				break;
			}
	}
	return taken;
}

/* ------------------------------------------------------------------ store */

#define HEAD 16u
#define MAGIC 0x31534C4Au

static uint32_t hash_bytes(uint32_t h, const uint8_t *d, uint32_t n)
{
	while (n--)
		h = (h ^ *d++) * 16777619u;
	return h;
}

static bool head(const jl_store_io *io, const jl_store_place *p, int which, uint32_t *seq, uint32_t *len, uint32_t *check)
{
	uint8_t h[HEAD];
	if (!io->read(io->ctx, p->address + (uint32_t)which * p->size, h, HEAD) || get32(h) != MAGIC)
		return false;
	*seq = get32(h + 4);
	*len = get32(h + 8);
	*check = get32(h + 12);
	return *len > 0 && *len <= p->size - HEAD;
}

/* Reads everything once through a small buffer; a damaged record does not count. */
static bool sound(const jl_store_io *io, const jl_store_place *p, int which, uint32_t *seq, uint32_t *len)
{
	uint32_t check, h, at;
	uint8_t part[32], n[8];

	if (!head(io, p, which, seq, len, &check))
		return false;
	put32(n, *seq);
	put32(n + 4, *len);
	h = hash_bytes(2166136261u, n, 8);
	for (at = 0; at < *len; at += sizeof part) {
		uint32_t k = *len - at < sizeof part ? *len - at : (uint32_t)sizeof part;
		if (!io->read(io->ctx, p->address + (uint32_t)which * p->size + HEAD + at, part, k))
			return false;
		h = hash_bytes(h, part, k);
	}
	return h == check;
}

static int newest(const jl_store_io *io, const jl_store_place *p, uint32_t *seq, uint32_t *len)
{
	uint32_t s[2] = { 0, 0 }, l[2] = { 0, 0 };
	bool a = sound(io, p, 0, &s[0], &l[0]), b = sound(io, p, 1, &s[1], &l[1]);
	int k = a && b ? ((int32_t)(s[1] - s[0]) > 0 ? 1 : 0) : (b ? 1 : 0);

	*seq = s[k];
	*len = l[k];
	return a || b ? k : -1;
}

uint32_t jl_store_read(const jl_store_io *io, const jl_store_place *p, uint8_t *data, uint32_t room)
{
	uint32_t seq, len;
	int k = newest(io, p, &seq, &len);
	if (k < 0 || len > room || !io->read(io->ctx, p->address + (uint32_t)k * p->size + HEAD, data, len))
		return 0;
	return len;
}

bool jl_store_write(const jl_store_io *io, const jl_store_place *p, const uint8_t *data, uint32_t len)
{
	uint32_t seq, old, to, h;
	uint8_t hd[HEAD];
	int k = newest(io, p, &seq, &old);

	if (len == 0 || len > p->size - HEAD)
		return false;
	seq = k < 0 ? 1u : seq + 1u;
	to = p->address + (k == 0 ? p->size : 0u);
	put32(hd, MAGIC);
	put32(hd + 4, seq);
	put32(hd + 8, len);
	h = hash_bytes(2166136261u, hd + 4, 8);
	put32(hd + 12, hash_bytes(h, data, len));
	/* The header last: without it the record is not valid. */
	return io->write(io->ctx, to + HEAD, data, len) && io->write(io->ctx, to, hd, HEAD);
}
