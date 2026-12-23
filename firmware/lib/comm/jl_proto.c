#include "jl_proto.h"

/* ----------------------------------------------------------- check values */

uint8_t jl_crc_size(jl_crc_kind kind)
{
	return kind == JL_CRC_NONE ? 0 : (kind >= JL_CRC_16_MODBUS ? 2 : 1);
}

uint32_t jl_crc(jl_crc_kind kind, const uint8_t *data, uint32_t len)
{
	uint32_t crc = kind == JL_CRC_16_MODBUS || kind == JL_CRC_16_CCITT ? 0xFFFFu : 0u, i;
	int k;

	for (i = 0; i < len; i++) {
		switch (kind) {
		case JL_CRC_SUM8: crc = (crc + data[i]) & 0xFFu; break;
		case JL_CRC_XOR8: crc ^= data[i]; break;
		case JL_CRC_8_MAXIM:
			crc ^= data[i];
			for (k = 0; k < 8; k++) crc = crc & 1u ? crc >> 1 ^ 0x8Cu : crc >> 1;
			break;
		case JL_CRC_8_CCITT:
			crc ^= data[i];
			for (k = 0; k < 8; k++) crc = (crc & 0x80u ? crc << 1 ^ 0x07u : crc << 1) & 0xFFu;
			break;
		case JL_CRC_16_MODBUS:       /* sent with the low byte first */
			crc ^= data[i];
			for (k = 0; k < 8; k++) crc = crc & 1u ? crc >> 1 ^ 0xA001u : crc >> 1;
			break;
		case JL_CRC_16_CCITT:        /* sent with the high byte first */
			crc ^= (uint32_t)data[i] << 8;
			for (k = 0; k < 8; k++) crc = (crc & 0x8000u ? crc << 1 ^ 0x1021u : crc << 1) & 0xFFFFu;
			break;
		default: return 0;
		}
	}
	return crc;
}

static void put_crc(const jl_message *m, uint8_t *d)
{
	uint8_t size = jl_crc_size((jl_crc_kind)m->crc), end = (uint8_t)(m->len - size);
	uint32_t c = jl_crc((jl_crc_kind)m->crc, d + m->crc_first, (uint32_t)(end - m->crc_first));

	if (size == 1)
		d[end] = (uint8_t)c;
	else if (m->crc == JL_CRC_16_MODBUS) {
		d[end] = (uint8_t)(c & 0xFFu);
		d[end + 1] = (uint8_t)(c >> 8);
	} else if (size == 2) {
		d[end] = (uint8_t)(c >> 8);
		d[end + 1] = (uint8_t)(c & 0xFFu);
	}
}

static bool crc_good(const jl_message *m, const uint8_t *d)
{
	uint8_t size = jl_crc_size((jl_crc_kind)m->crc), end = (uint8_t)(m->len - size), copy[JL_PROTO_MAX_LEN];
	int k;

	if (size == 0)
		return true;
	for (k = 0; k < m->len; k++)
		copy[k] = d[k];
	put_crc(m, copy);
	return copy[end] == d[end] && copy[m->len - 1] == d[m->len - 1];
}

/* ------------------------------------------------------------------ bits */

static int span(const jl_field *f) { return (f->shift + f->bits + 7) / 8; }
static uint32_t mask(int bits) { return bits >= 32 ? 0xFFFFFFFFu : (1u << bits) - 1u; }

static uint32_t get_bits(const jl_field *f, const uint8_t *d)
{
	uint64_t v = 0;
	int n = span(f), k;
	for (k = 0; k < n; k++)
		v |= (uint64_t)d[f->byte + k] << 8 * (f->flags & JL_F_BE ? n - 1 - k : k);
	return (uint32_t)(v >> f->shift) & mask(f->bits);
}

static void put_bits(const jl_field *f, uint8_t *d, uint32_t raw)
{
	uint64_t v = (uint64_t)(raw & mask(f->bits)) << f->shift;
	int n = span(f), k;
	for (k = 0; k < n; k++)
		d[f->byte + k] = (uint8_t)(d[f->byte + k] | (uint8_t)(v >> 8 * (f->flags & JL_F_BE ? n - 1 - k : k)));
}

typedef union { float f; uint32_t u; } word;

/* ---------------------------------------------------------------- values */

static float mapped(const jl_protocol *p, uint8_t map, float v, bool to_wire)
{
	int k;
	for (k = 0; map && k < p->pair_count; k++) {
		const jl_pair *q = &p->pairs[k];
		if (q->map == map && (to_wire ? q->value : q->wire) == v)
			return to_wire ? q->wire : q->value;
	}
	return v;
}

static uint32_t to_raw(const jl_field *f, int bits, float v)
{
	word w;
	float low = 0.0f, high = (float)mask(bits);

	if (f->flags & JL_F_FLOAT) {
		w.f = (v - f->offset) / f->scale;
		return w.u;
	}
	if (!(v - v == 0.0f))
		v = f->offset;                   /* no number: the same as nothing */
	v = (v - f->offset) / f->scale;
	if (f->flags & JL_F_SIGNED) {
		high = (float)(mask(bits) >> 1);
		low = -high - 1.0f;
	}
	if (v >= high)
		return f->flags & JL_F_SIGNED ? mask(bits) >> 1 : mask(bits);
	if (v <= low)
		return low < 0.0f ? 1u << (bits - 1) : 0u;
	return v >= 0.0f ? (uint32_t)(v + 0.5f) : (uint32_t)(int32_t)(v - 0.5f);
}

static float from_raw(const jl_field *f, int bits, uint32_t raw)
{
	word w;
	if (f->flags & JL_F_FLOAT) {
		w.u = raw;
		return w.f * f->scale + f->offset;
	}
	if ((f->flags & JL_F_SIGNED) && (raw >> (bits - 1) & 1u))
		return (float)(int32_t)(raw | ~mask(bits)) * f->scale + f->offset;
	return (float)raw * f->scale + f->offset;
}

/* Fields of one value, starting at k: their number, and the bits together. */
static int group(const jl_protocol *p, const jl_message *m, int k, int *bits)
{
	int n = 0;
	*bits = 0;
	do {
		const jl_field *f = &p->fields[m->first + k + n];
		if (f->up + f->bits > *bits)
			*bits = f->up + f->bits;
		n++;
	} while (k + n < m->count && (p->fields[m->first + k + n - 1].flags & JL_F_MORE));
	return n;
}

static void encode(jl_proto *x, const jl_message *m, uint8_t *d)
{
	const jl_protocol *p = x->def;
	int k, n, j, bits;

	for (k = 0; k < JL_PROTO_MAX_LEN; k++)
		d[k] = 0;
	for (k = 0; k < m->count; k += n) {
		const jl_field *f = &p->fields[m->first + k];
		uint32_t raw;
		n = group(p, m, k, &bits);
		if (f->flags & JL_F_CONST)
			raw = (uint32_t)f->scale;
		else
			raw = to_raw(f, bits, mapped(p, f->map, x->io.get(x->io.ctx, f->signal), true));
		for (j = 0; j < n; j++)
			put_bits(&f[j], d, raw >> f[j].up);
	}
	put_crc(m, d);
}

static bool matches(const jl_protocol *p, const jl_message *m, const uint8_t *d, int have)
{
	int k;
	for (k = 0; k < m->count; k++) {
		const jl_field *f = &p->fields[m->first + k];
		if ((f->flags & JL_F_CONST) && f->byte + span(f) <= have && get_bits(f, d) != (uint32_t)f->scale)
			return false;
	}
	return true;
}

static void decode(jl_proto *x, const jl_message *m, const uint8_t *d)
{
	const jl_protocol *p = x->def;
	int k, n, j, bits;

	for (k = 0; k < m->count; k += n) {
		const jl_field *f = &p->fields[m->first + k];
		uint32_t raw = 0;
		float v;
		n = group(p, m, k, &bits);
		if (f->flags & JL_F_CONST)
			continue;
		for (j = 0; j < n; j++)
			raw |= get_bits(&f[j], d) << f[j].up;
		v = from_raw(f, bits, raw);
		if (v - v == 0.0f)
			x->io.set(x->io.ctx, f->signal, mapped(p, f->map, v, false));
	}
	x->received++;
	x->last_rx_ms = x->now_ms;
}

/* --------------------------------------------------------------- running */

const char *jl_protocol_error(const jl_protocol *p)
{
	int i, k;

	if (p->message_count == 0 || p->message_count > JL_PROTO_MESSAGES)
		return "number of messages";
	if (p->baud < 1200u || p->baud > 4000000u)
		return "bit rate";
	for (i = 0; i < p->message_count; i++) {
		const jl_message *m = &p->messages[i];
		int crc = jl_crc_size((jl_crc_kind)m->crc);
		if (m->len == 0 || m->len > (p->can ? 8 : JL_PROTO_MAX_LEN))
			return "length of a message";
		if (m->crc >= JL_CRC_KINDS || (crc && m->crc_first + crc >= m->len))
			return "check value of a message";
		if (!(m->flags & (JL_M_FROM_ECU | JL_M_TO_ECU)))
			return "a message without direction";
		if (p->can && m->id > (m->flags & JL_M_EXTENDED ? 0x1FFFFFFFu : 0x7FFu))
			return "CAN identifier";
		if (m->first + m->count > p->field_count)
			return "fields of a message";
		if (!p->can && !crc) {
			for (k = 0; k < m->count; k++)
				if (p->fields[m->first + k].flags & JL_F_CONST)
					break;
			if (k == m->count)
				return "a serial message needs a fixed byte or a check value";
		}
		for (k = 0; k < m->count; k++) {
			const jl_field *f = &p->fields[m->first + k];
			if (f->bits < 1 || f->bits > 32 || f->shift > 7 || f->up + f->bits > 32)
				return "bits of a field";
			if (f->byte + span(f) > m->len - crc)
				return "a field is outside of its message";
			if ((f->flags & JL_F_FLOAT) && f->bits + f->up != 32 && !(f->flags & JL_F_MORE))
				return "a float needs 32 bits";
			if (f->flags & JL_F_CONST) {
				if (!(f->scale >= 0.0f && f->scale <= 16777216.0f))
					return "value of a fixed field";
			} else if (!(f->scale - f->scale == 0.0f && f->scale != 0.0f && f->offset - f->offset == 0.0f)) {
				return "scale of a field";
			}
			if ((f->flags & JL_F_MORE) && (k + 1 >= m->count || (f->flags & JL_F_CONST)))
				return "a split value has no second part";
		}
	}
	return 0;
}

bool jl_proto_init(jl_proto *x, const jl_protocol *def, const jl_proto_io *io, bool act_as_ecu)
{
	static const jl_proto empty;

	*x = empty;
	x->io = *io;
	x->send_dir = act_as_ecu ? JL_M_FROM_ECU : JL_M_TO_ECU;
	if (!def || jl_protocol_error(def))
		return false;
	x->def = def;
	return true;
}

void jl_proto_step(jl_proto *x, uint32_t now_ms)
{
	const jl_protocol *p = x->def;
	int tries;

	x->now_ms = now_ms;
	if (!p)
		return;
	if (!x->started) {                   /* spread over their period, not all at once */
		int i;
		for (i = 0; i < p->message_count; i++)
			x->due[i] = now_ms + (uint32_t)p->messages[i].period_ms * (uint32_t)i / p->message_count;
		x->started = true;
	}
	/* Goes round, so that a full line slows all messages and starves none. */
	for (tries = 0; tries < p->message_count; tries++) {
		const jl_message *m = &p->messages[x->next];
		if ((m->flags & x->send_dir) && m->period_ms && (int32_t)(now_ms - x->due[x->next]) >= 0) {
			uint8_t d[JL_PROTO_MAX_LEN];
			encode(x, m, d);
			if (!x->io.send(x->io.ctx, m->id, (m->flags & JL_M_EXTENDED) != 0, d, m->len))
				return;
			x->sent++;
			x->due[x->next] += m->period_ms;
			if ((int32_t)(now_ms - x->due[x->next]) >= 0)
				x->due[x->next] = now_ms + m->period_ms;
		}
		x->next = (uint16_t)((x->next + 1) % p->message_count);
	}
}

bool jl_proto_can(jl_proto *x, uint32_t id, bool extended, const uint8_t *data, uint8_t len)
{
	const jl_protocol *p = x->def;
	int i;

	if (!p || !p->can)
		return false;
	for (i = 0; i < p->message_count; i++) {
		const jl_message *m = &p->messages[i];
		if ((m->flags & (JL_M_FROM_ECU | JL_M_TO_ECU)) == x->send_dir || m->id != id ||
		    ((m->flags & JL_M_EXTENDED) != 0) != extended || len < m->len)
			continue;
		if (!matches(p, m, data, m->len) || !crc_good(m, data))
			continue;
		decode(x, m, data);
		return true;
	}
	return false;
}

void jl_proto_serial(jl_proto *x, const uint8_t *data, uint32_t len)
{
	const jl_protocol *p = x->def;
	uint32_t n;
	int i, k;

	if (!p || p->can)
		return;
	for (n = 0; n < len; n++) {
		x->rx[x->rx_len++] = data[n];
		while (x->rx_len) {
			bool wait = false;
			int used = 0;
			for (i = 0; i < p->message_count && !used; i++) {
				const jl_message *m = &p->messages[i];
				if ((m->flags & (JL_M_FROM_ECU | JL_M_TO_ECU)) == x->send_dir || !matches(p, m, x->rx, x->rx_len))
					continue;
				if (x->rx_len < m->len) {
					wait = true;
				} else if (crc_good(m, x->rx)) {
					decode(x, m, x->rx);
					used = m->len;
				}
			}
			if (!used && wait && x->rx_len < JL_PROTO_MAX_LEN)
				break;
			if (!used) {                 /* not the start of a message: look one byte further */
				used = 1;
				x->skipped_bytes++;
			}
			x->rx_len = (uint8_t)(x->rx_len - used);
			for (k = 0; k < x->rx_len; k++)
				x->rx[k] = x->rx[k + used];
		}
	}
}

/* ----------------------------------------------------- stored description */

typedef struct { const uint8_t *p, *end; bool bad; } reader;

static uint32_t take(reader *r, int n)
{
	uint32_t v = 0;
	int k;
	if (r->end - r->p < n) {
		r->bad = true;
		return 0;
	}
	for (k = 0; k < n; k++)
		v |= (uint32_t)*r->p++ << 8 * k;
	return v;
}

static float take_float(reader *r)
{
	word w;
	w.u = take(r, 4);
	return w.f;
}

const char *jl_user_protocol_load(jl_user_protocol *u, const uint8_t *data, uint32_t len)
{
	static const jl_protocol nothing;
	reader r;
	int i;

	u->def = nothing;
	r.p = data;
	r.end = data + len;
	r.bad = false;
	if (take(&r, 4) != 0x3150504Au)          /* "JPP1" */
		return "not a protocol description";
	u->def.can = take(&r, 1) != 0;
	u->def.stop_bits = (uint8_t)take(&r, 1);
	u->def.message_count = (uint16_t)take(&r, 2);
	u->def.field_count = (uint16_t)take(&r, 2);
	u->def.pair_count = (uint16_t)take(&r, 2);
	u->def.baud = take(&r, 4);
	for (i = 0; i < (int)sizeof u->name; i++)
		u->name[i] = (char)take(&r, 1);
	u->name[sizeof u->name - 1] = 0;
	if (r.bad || u->def.message_count > JL_USER_MESSAGES || u->def.field_count > JL_USER_FIELDS ||
	    u->def.pair_count > JL_USER_PAIRS) {
		u->def.message_count = 0;
		return "too many messages, fields or pairs";
	}
	for (i = 0; i < u->def.message_count; i++) {
		jl_message *m = &u->messages[i];
		m->id = take(&r, 4);
		m->period_ms = (uint16_t)take(&r, 2);
		m->first = (uint16_t)take(&r, 2);
		m->count = (uint16_t)take(&r, 2);
		m->flags = (uint8_t)take(&r, 1);
		m->len = (uint8_t)take(&r, 1);
		m->crc = (uint8_t)take(&r, 1);
		m->crc_first = (uint8_t)take(&r, 1);
	}
	for (i = 0; i < u->def.field_count; i++) {
		jl_field *f = &u->fields[i];
		f->signal = (uint16_t)take(&r, 2);
		f->byte = (uint8_t)take(&r, 1);
		f->shift = (uint8_t)take(&r, 1);
		f->bits = (uint8_t)take(&r, 1);
		f->up = (uint8_t)take(&r, 1);
		f->flags = (uint8_t)take(&r, 1);
		f->map = (uint8_t)take(&r, 1);
		f->scale = take_float(&r);
		f->offset = take_float(&r);
	}
	for (i = 0; i < u->def.pair_count; i++) {
		u->pairs[i].map = (uint8_t)take(&r, 1);
		u->pairs[i].value = take_float(&r);
		u->pairs[i].wire = take_float(&r);
	}
	u->def.name = u->name;
	u->def.messages = u->messages;
	u->def.fields = u->fields;
	u->def.pairs = u->pairs;
	if (r.bad) {
		u->def.message_count = 0;
		return "the description is incomplete";
	}
	return jl_protocol_error(&u->def);
}

typedef struct { uint8_t *p, *end; bool bad; } writer;

static void give(writer *w, uint32_t v, int n)
{
	if (w->end - w->p < n) {
		w->bad = true;
		return;
	}
	while (n--) {
		*w->p++ = (uint8_t)(v & 0xFFu);
		v >>= 8;
	}
}

static void give_float(writer *w, float f)
{
	word x;
	x.f = f;
	give(w, x.u, 4);
}

uint32_t jl_protocol_store(const jl_protocol *p, uint8_t *data, uint32_t room)
{
	writer w;
	const char *c = p->name ? p->name : "";
	int i;

	w.p = data;
	w.end = data + room;
	w.bad = false;
	give(&w, 0x3150504Au, 4);
	give(&w, p->can, 1);
	give(&w, p->stop_bits, 1);
	give(&w, p->message_count, 2);
	give(&w, p->field_count, 2);
	give(&w, p->pair_count, 2);
	give(&w, p->baud, 4);
	for (i = 0; i < 24; i++)
		give(&w, i < 23 && *c ? (uint8_t)*c++ : 0u, 1);
	for (i = 0; i < p->message_count; i++) {
		const jl_message *m = &p->messages[i];
		give(&w, m->id, 4); give(&w, m->period_ms, 2); give(&w, m->first, 2); give(&w, m->count, 2);
		give(&w, m->flags, 1); give(&w, m->len, 1); give(&w, m->crc, 1); give(&w, m->crc_first, 1);
	}
	for (i = 0; i < p->field_count; i++) {
		const jl_field *f = &p->fields[i];
		give(&w, f->signal, 2); give(&w, f->byte, 1); give(&w, f->shift, 1); give(&w, f->bits, 1);
		give(&w, f->up, 1); give(&w, f->flags, 1); give(&w, f->map, 1);
		give_float(&w, f->scale); give_float(&w, f->offset);
	}
	for (i = 0; i < p->pair_count; i++) {
		give(&w, p->pairs[i].map, 1);
		give_float(&w, p->pairs[i].value);
		give_float(&w, p->pairs[i].wire);
	}
	return w.bad ? 0u : (uint32_t)(w.p - data);
}
