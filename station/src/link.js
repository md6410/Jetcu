/* The messages between station and ECU, see docs/STATION_LINK.md. No page elements in here. */

export function crc16(d, from, to) {
  let c = 0xffff;
  for (let i = from; i < to; i++) {
    c ^= d[i] << 8;
    for (let k = 0; k < 8; k++) c = (c & 0x8000 ? (c << 1) ^ 0x1021 : c << 1) & 0xffff;
  }
  return c;
}

let seq = 0;
export function frame(type, payload = []) {
  const n = payload.length, f = new Uint8Array(n + 8);
  f.set([0xa5, 0x5a, type, seq++ & 255, n & 255, n >> 8]);
  f.set(payload, 6);
  const c = crc16(f, 2, n + 6);
  f[n + 6] = c & 255; f[n + 7] = c >> 8;
  return f;
}

export class Reader {
  constructor(onMessage) { this.buf = new Uint8Array(0); this.onMessage = onMessage; this.bad = 0; }
  push(bytes) {
    const b = new Uint8Array(this.buf.length + bytes.length);
    b.set(this.buf); b.set(bytes, this.buf.length);
    let i = 0;
    for (;;) {
      while (i < b.length && !(b[i] === 0xa5 && (i + 1 >= b.length || b[i + 1] === 0x5a))) i++;
      if (i + 8 > b.length) break;
      const n = b[i + 4] | b[i + 5] << 8;
      if (n > 512) { i++; this.bad++; continue; }
      if (i + n + 8 > b.length) break;
      if (crc16(b, i + 2, i + n + 6) !== (b[i + n + 6] | b[i + n + 7] << 8)) { i++; this.bad++; continue; }
      this.onMessage(b[i + 2], b.slice(i + 6, i + 6 + n));
      i += n + 8;
    }
    this.buf = b.slice(i);
  }
}

class Take {
  constructor(d) { this.v = new DataView(d.buffer, d.byteOffset, d.length); this.d = d; this.i = 0; }
  get left() { return this.d.length - this.i; }
  u8() { return this.v.getUint8(this.i++); }
  u16() { this.i += 2; return this.v.getUint16(this.i - 2, true); }
  i16() { this.i += 2; return this.v.getInt16(this.i - 2, true); }
  u32() { this.i += 4; return this.v.getUint32(this.i - 4, true); }
  f32() { this.i += 4; return this.v.getFloat32(this.i - 4, true); }
  str() { let s = ''; while (this.left) { const c = this.u8(); if (!c) break; s += String.fromCharCode(c); } return s; }
  bytes(n) { this.i += n; return this.d.slice(this.i - n, this.i); }
}
const u16 = v => [v & 255, v >> 8 & 255];
const u32 = v => [v & 255, v >>> 8 & 255, v >>> 16 & 255, v >>> 24];
const f32 = v => [...new Uint8Array(new Float32Array([v]).buffer)];

export const TYPE = { FLOAT: 0, INT: 1, BOOL: 2, CHOICE: 3 };
export const FLAG = { ADVANCED: 1, STOPPED: 2, RESTART: 4, DANGER: 8 };
export const CMD = { NONE: 0, STOP: 1, START: 2, COOL: 3, CRANK: 4 };
export const ACT = { DEFAULTS: 1, PRESET: 2, TUNE: 3, TUNE_STOP: 4, ACCEPT: 5, TEST: 6, BASELINE: 7, CLEAR_MAP: 8, LEARN: 9, CLEAR_FUEL: 10 };
export const GET = { MAP: 1, SCOPE: 2, OWN: 3, SWIWIN: 4, JETCU: 5, MONITOR: 6, PROGRAM: 7 };
export const BINS = 64;
const WRITES = [0x83, 0x87, 0x88, 0x8a, 0x8b];
const PIECE = 480, AHEAD = 4;          /* a new program: bytes per message, messages without an answer */
const HISTORY = 6000;                  /* 10 minutes at 10 per second */

/* The first bytes of a program for the ECU (firmware/lib/update/jl_update.h). null: it is something else */
export function programHead(bytes) {
  if (bytes.length < 64) return null;
  const d = new Take(bytes), magic = d.u32(); d.u32();
  const size = d.u32(); d.i = 20; const text = n => String.fromCharCode(...d.bytes(n)).replace(/\0.*$/s, '');
  return magic === 0x31494c4a && size === bytes.length ? { board: text(12), version: text(32) } : null;
}

/* Everything the page knows about the ECU. transport: { send(bytes), onbytes, onstate, control } */
export class Ecu extends EventTarget {
  constructor() {
    super();
    this.online = false; this.forget();
    this.reader = new Reader((t, d) => { try { this.message(t, new Take(d)); } catch (e) { if (!(e instanceof RangeError)) throw e; } });
  }
  forget() {
    this.name = ''; this.params = []; this.byKey = {}; this.signals = []; this.s = {};
    this.paramCount = this.signalCount = 0; this.faults = new Set(); this.time = 0;
    this.map = null; this.tune = null; this.events = new Map(); this.state = { error: '', motor: 0 }; this.texts = [];
    this.hist = null; this.histN = 0; this.log = null; this.throttle = 0; this.scope = [[], [], []]; this.scopeRpm = 0;
    this.program = null; this.file = null;
  }
  tell(name, detail) { this.dispatchEvent(new CustomEvent(name, { detail })); }
  attach(transport) {
    this.transport = transport;
    transport.onbytes = b => this.reader.push(b);
    transport.onstate = on => {
      this.linked = on;
      if (on) { this.forget(); this.send(0x81); } else { this.online = false; }
      this.tell('link', on);
    };
    let had = false;
    transport.oncontrol = () => {
      /* taking over must not move the throttle */
      if (transport.control && !had) this.throttle = (this.s.THROTTLE || 0) / 100;
      had = transport.control; this.tell('control');
    };
    clearInterval(this.beat);
    /* the demo keeps its own time */
    if (transport.demo) transport.onbeat = () => this.tick(); else this.beat = setInterval(() => this.tick(), 200);
    transport.open();
  }
  send(type, payload) {
    /* the station lets only one page change things, and nobody before the password is changed */
    if (this.transport?.control === false && (WRITES.includes(type) || type === 0x86 && payload[0] > CMD.STOP)) { this.tell('refused'); return; }
    if (this.transport) this.transport.send(frame(type, payload));
  }
  /* The ECU goes to idle if these stop. */
  tick() {
    if (!this.linked) return;
    this.send(0x86, [CMD.NONE, ...f32(this.throttle)]);
    if (Date.now() - (this.lastRx || 0) > 1500) {
      if (this.online) { this.online = false; this.tell('link', false); }
    }
    if (!this.online && Date.now() - (this.helloAt || 0) > 600) { this.helloAt = Date.now(); this.send(0x81); }
    this.programTick();
    /* ask again for what got lost */
    if (this.paramCount && Date.now() - (this.paramAsk || 0) > 1500) {
      const i = this.params.findIndex(p => !p), at = i >= 0 ? i : this.params.length;
      if (at < this.paramCount) this.askParams(at);
    }
    if (this.signalCount && Date.now() - (this.signalAsk || 0) > 1500 && Object.keys(this.signals).length < this.signalCount) this.askSignals();
  }
  askParams(from = 0) { this.paramAsk = Date.now(); this.send(0x82, [...u16(from), ...u16(this.paramCount - from)]); }
  askSignals() { this.signalAsk = Date.now(); this.send(0x84); }
  command(c) { this.send(0x86, [c, ...f32(this.throttle)]); }
  set(key, value) { const p = this.byKey[key]; if (p) this.send(0x83, [...u16(p.index), ...f32(value)]); }
  value(key) { return this.byKey[key]?.value; }
  save() { this.send(0x87); }
  action(a, value = 0, extra = 0) { this.send(0x88, [a, ...f32(value), ...f32(extra)]); }
  get(what) { if (what >= 3 && what <= 5) this.blob = null; this.send(0x89, [what]); }
  sendProtocol(bytes) { this.up = { bytes, at: 0 }; this.nextPart(); }
  nextPart() {
    const { bytes, at } = this.up, part = bytes.slice(at, at + 400);
    this.up.at += part.length;
    this.send(0x8a, [...u16(at), ...u16(bytes.length), ...part]);
  }
  /* A new program for the ECU. What comes back is in this.program, see 'program' */
  sendProgram(bytes) { this.file = { bytes, sent: 0, got: 0, at: Date.now(), tries: 0 }; this.up8b(1, [...u32(bytes.length)]); }
  up8b(what, data = []) { this.send(0x8b, [what, ...data]); }
  cancelProgram() { this.file = null; this.up8b(4); }
  installProgram(previous = false) { this.up8b(previous ? 5 : 3); }
  pieces() {
    const f = this.file, n = f.bytes.length;
    while (f.sent < n && f.sent < f.got + AHEAD * PIECE) { const at = f.sent, part = f.bytes.subarray(at, at + PIECE); f.sent += part.length; this.up8b(2, [...u32(at), ...part]); if (this.file !== f) return; }
  }
  programAnswer(p) {
    const f = this.file;
    if (!f) return;
    if (p.state !== 1) { this.file = null; return; }
    if (p.size !== f.bytes.length) return;                       /* of the file before */
    if (p.got > f.got || !f.begun) { f.begun = true; f.got = p.got; f.at = Date.now(); f.tries = 0; f.again = false; }
    else if (f.sent > f.got && !f.again) { f.again = true; f.sent = f.got; }      /* a piece is missing: from there on again */
    /* the demo answers before send() is finished: without a pause every piece would call the next one */
    if (this.transport.demo) setTimeout(() => { if (this.file === f) this.pieces(); }); else this.pieces();
  }
  programTick() {
    const f = this.file, now = Date.now();
    if (f && now - f.at > 2500) {
      f.at = now;
      if (++f.tries > 5) { this.file = null; this.program = { ...this.program, state: 0, error: 'the connection was lost' }; this.tell('program', this.program); return; }
      f.sent = f.got; f.again = false;
      if (f.begun) this.pieces(); else this.up8b(1, [...u32(f.bytes.length)]);
    }
    /* what is running now? until it answers after the restart */
    if (this.program?.state === 3 && now - (this.programAsk || 0) > 1000) { this.programAsk = now; this.get(GET.PROGRAM); }
  }
  /* Its clock starts again. The settings may be other ones after a new program. After a crash the recording is worth a lot */
  restarted() { const { log, texts, program } = this; this.forget(); if (program?.state !== 3) Object.assign(this, { log, texts }); this.online = false; this.tell('link', false); this.tell('restart'); this.send(0x81); this.get(GET.PROGRAM); }
  get running() { return this.s.PHASE > 0; }

  message(type, d) {
    this.lastRx = Date.now();
    switch (type) {
      case 1:
        d.u8(); this.paramCount = d.u16(); this.signalCount = d.u16(); this.name = d.str();
        this.online = true; this.tell('link', true);
        this.send(0x85, u16(100)); this.askSignals(); this.askParams();
        break;
      case 2: {
        const p = { index: d.u16(), type: d.u8(), flags: d.u8(), value: d.f32(), std: d.f32(), min: d.f32(), max: d.f32(), key: d.str(), unit: d.str(), choices: d.str() };
        p.choices = p.choices ? p.choices.split('|') : null;
        [p.group, p.name] = p.key.split('.');
        const old = this.params[p.index];
        if (old) Object.assign(old, p); else { this.params[p.index] = p; this.byKey[p.key] = p; }
        this.paramAsk = Date.now();
        if (Object.keys(this.byKey).length === this.paramCount) this.tell('params', p);
        break;
      }
      case 3: { const p = this.params[d.u16()], result = d.u8(), v = d.f32(); if (p) p.value = v; this.tell('value', { p, result }); break; }
      case 4: { const i = d.u16(); this.signals[i] = { decimals: d.u8(), key: d.str(), unit: d.str() }; if (Object.keys(this.signals).length === this.signalCount) this.tell('signals'); break; }
      case 5: this.telemetry(d); break;
      case 6: { const t = { level: d.u8(), text: d.str(), at: Date.now() }; this.texts.push(t); this.tell('text', t); break; }
      case 7: {
        const m = { top: d.f32(), bins: d.u8() }, n = d.u8(), row = () => Array.from({ length: m.bins }, () => { const v = d.u16(); return v ? (v - 1) / 100 : null; });
        m.map = row(); m.base = row(); m.bands = Array.from({ length: n }, () => ({ low: d.f32(), high: d.f32(), peak: d.f32() }));
        this.map = m; this.tell('map', m); break;
      }
      case 8: {
        const t = { kind: d.u8(), state: d.u8(), which: d.u8(), progress: d.u8(), text: d.str() };
        t.value = Array.from({ length: 5 }, () => d.f32());
        t.points = Array.from({ length: d.u8() }, () => ({ rpm: d.f32(), fuel: d.u16() / 60000, egt: d.u16(), shaft: d.u16() / 100 }));
        t.bands = Array.from({ length: d.u8() }, () => ({ low: d.f32(), high: d.f32() }));
        this.tune = t; this.tell('tune', t); break;
      }
      case 9: {
        const at = d.u16(), total = d.u16();
        if (at === 0) this.blob = { d: new Uint8Array(total), n: 0 };
        if (!this.blob || this.blob.n !== at) break;
        const b = d.bytes(d.left); this.blob.d.set(b, at); this.blob.n += b.length;
        if (this.blob.n === total) this.tell('protocol', this.blob.d);
        break;
      }
      case 10: {
        const a = { what: d.u8(), result: d.u8(), text: d.str() };
        if (a.what === 0x8a && a.result === 2) { if (this.up) this.nextPart(); break; }
        this.tell('ack', a); break;
      }
      case 11: {
        this.scopeRpm = d.f32();
        for (let i = 0; i < 80; i++) for (let k = 0; k < 3; k++) this.scope[k].push(d.i16() / 2047);
        for (const s of this.scope) if (s.length > 320) s.splice(0, s.length - 320);
        if (this.scope[0].length === 320) { this.tell('scope', this.scope); this.scope = [[], [], []]; }
        break;
      }
      case 12: { let i = d.u32(); while (d.left >= 6) this.events.set(i++, { second: d.u32(), code: d.i16() }); this.tell('events'); break; }
      case 13: { const f = d.u8(); this.state = { unsaved: !!(f & 1), baseline: !!(f & 2), own: !!(f & 4), learning: !!(f & 8), motor: f >> 4 & 3, error: d.str() }; this.tell('state', this.state); break; }
      case 14: {
        const at = d.u32(), list = [];
        while (d.left >= 6) { const bus = d.u8(), id = d.u32(), n = d.u8(); list.push({ at, serial: !!(bus & 1), sent: !!(bus & 2), ext: !!(bus & 4), id, data: d.bytes(n) }); }
        this.tell('monitor', list); break;
      }
      case 15: {
        const p = { state: d.u8(), flags: d.u8(), result: d.u8(), got: d.u32(), size: d.u32() }, old = this.program;
        if (d.left) { p.version = d.str(); p.previous = d.str(); p.error = d.str(); } else Object.assign(p, { version: old?.version, previous: old?.previous, error: '' });
        p.can = !!(p.flags & 1); p.trial = !!(p.flags & 2);
        this.program = p; this.programAnswer(p); this.tell('program', p); break;
      }
      default:
    }
  }
  telemetry(d) {
    const clock = new DataView(d.d.buffer, d.d.byteOffset).getUint32(0, true);
    if (this.time && clock < this.time) { this.restarted(); return; }
    /* another page may have asked for values before this one knows what they are */
    if (!this.signalCount || Object.keys(this.signals).length < this.signalCount) return;
    this.time = d.u32();
    const lo = d.u32(), hi = d.u32();
    this.faults = new Set();
    for (let i = 0; i < 32; i++) { if (lo >>> i & 1) this.faults.add(i); if (hi >>> i & 1) this.faults.add(i + 32); }
    const n = this.signals.length, row = new Float32Array(n);
    for (let i = 0; i < n; i++) this.s[this.signals[i].key] = row[i] = d.f32();
    if (!this.hist) this.hist = { t: new Float64Array(HISTORY), v: new Float32Array(HISTORY * n) };
    const k = this.histN++ % HISTORY;
    this.hist.t[k] = this.time / 1000; this.hist.v.set(row, k * n);
    if (this.log) this.log.push([this.time, row]);
    this.tell('data');
  }
  /* The last seconds of one signal as [[t, v], ...], t <= 0 */
  series(key, seconds) {
    const out = [], n = this.signals.length, c = this.signals.findIndex(s => s && s.key === key);
    if (!this.hist || c < 0) return out;
    const now = this.time / 1000, from = Math.max(0, this.histN - Math.min(HISTORY, Math.ceil(seconds * 10) + 20));
    for (let i = from; i < this.histN; i++) { const k = i % HISTORY, t = this.hist.t[k] - now; if (t >= -seconds) out.push([t, this.hist.v[k * n + c]]); }
    return out;
  }
  csv() {
    const rows = this.log || [], h = ['time_s', ...this.signals.map(s => s.key + (s.unit ? `[${s.unit}]` : ''))];
    return [h.join(','), ...rows.map(([t, r]) => [(t / 1000).toFixed(2), ...[...r].map((v, i) => +v.toFixed(this.signals[i].decimals + 1))].join(','))].join('\n');
  }
}

/* Protocol descriptions, format JPP1 (firmware/lib/comm/proto.md) */
export function protocolRead(b) {
  const d = new Take(b);
  if (d.u32() !== 0x3150504a) throw new Error('not a protocol description');
  const p = { can: !!d.u8(), stop: d.u8() }, nm = d.u16(), nf = d.u16(), np = d.u16();
  p.baud = d.u32(); p.name = String.fromCharCode(...d.bytes(24)).replace(/\0.*$/s, '');
  const ms = Array.from({ length: nm }, () => ({ id: d.u32(), period: d.u16(), first: d.u16(), count: d.u16(), flags: d.u8(), len: d.u8(), crc: d.u8(), crcFirst: d.u8() }));
  const fs = Array.from({ length: nf }, () => ({ signal: d.u16(), byte: d.u8(), shift: d.u8(), bits: d.u8(), up: d.u8(), flags: d.u8(), map: d.u8(), scale: d.f32(), offset: d.f32() }));
  p.pairs = Array.from({ length: np }, () => ({ map: d.u8(), value: d.f32(), wire: d.f32() }));
  p.messages = ms.map(({ first, count, ...m }) => ({ ...m, fields: fs.slice(first, first + count) }));
  return p;
}
export function protocolWrite(p) {
  const o = [], b = v => o.push(v & 255), w = v => { b(v); b(v >> 8); }, l = v => { w(v); w(v >>> 16); }, f = v => o.push(...f32(v));
  const fields = p.messages.flatMap(m => m.fields);
  l(0x3150504a); b(p.can ? 1 : 0); b(p.stop || 1); w(p.messages.length); w(fields.length); w(p.pairs.length); l(p.baud);
  for (let i = 0; i < 24; i++) b(i < 23 ? (p.name.charCodeAt(i) || 0) & 127 : 0);
  let first = 0;
  for (const m of p.messages) { l(m.id); w(m.period); w(first); w(m.fields.length); b(m.flags); b(m.len); b(m.crc); b(m.crcFirst); first += m.fields.length; }
  for (const x of fields) { w(x.signal); b(x.byte); b(x.shift); b(x.bits); b(x.up); b(x.flags); b(x.map); f(x.scale); f(x.offset); }
  for (const x of p.pairs) { b(x.map); f(x.value); f(x.wire); }
  return new Uint8Array(o);
}

/* Strength of each frequency, g peak, from samples at 8 kHz (n a multiple of 64; plain sums are quick enough) */
export function spectrum(axes, rate = 8000) {
  const n = axes[0].length, half = n / 2, out = new Float32Array(half);
  for (const a of axes) {
    const mean = a.reduce((s, v) => s + v, 0) / n;
    const x = a.map((v, i) => (v - mean) * (1 - Math.cos(2 * Math.PI * i / n)));
    for (let k = 1; k < half; k++) {
      let re = 0, im = 0;
      for (let i = 0; i < n; i++) { const w = 2 * Math.PI * (k * i % n) / n; re += x[i] * Math.cos(w); im += x[i] * Math.sin(w); }
      out[k] += (re * re + im * im) * 4 / n / n;
    }
  }
  return Array.from(out, (v, k) => [k * rate / n, Math.sqrt(v)]);
}
