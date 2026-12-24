/*
 * The real program of the ESP32 in Espressif's emulator, wired up like on the board: the ECU
 * program with the simulated engine on its serial line and on the CAN bus, and the network on a
 * local port. Only the radio is missing: the test build uses the wired network of the emulator.
 */
import { spawn, execFileSync } from 'node:child_process';
import { createHash, randomBytes } from 'node:crypto';
import dgram from 'node:dgram';
import fs from 'node:fs';
import net from 'node:net';
import path from 'node:path';
import { Ecu, Reader } from '../../src/link.js';

const here = import.meta.dirname;
export const ADDRESS = '192.168.4.1';
export const pause = ms => new Promise(r => setTimeout(r, ms));
const freePort = () => new Promise(r => { const s = net.createServer().listen(0, '127.0.0.1', () => { const { port } = s.address(); s.close(() => r(port)); }); });

export class Rig {
  /* folder: for the picture of the flash and the log. qemu: program. wasm: the ECU for tests. flash: 16 MB image */
  static async make({ folder, qemu, wasm, flash }) {
    const r = new Rig(); Object.assign(r, { folder, qemu, log: '', serialOn: true, canOn: true, speed: 1, steady: true, controls: [], canSent: [], canGot: 0, canRate: 400 });
    fs.mkdirSync(folder, { recursive: true });
    fs.copyFileSync(flash, r.flash = path.join(folder, 'flash.bin'));
    execFileSync('cc', ['-shared', '-fPIC', '-O1', '-Wall', '-Wextra', '-Werror', '-o', r.shim = path.join(folder, 'shim.so'), path.join(here, 'shim.c'), '-ldl']);
    r.ecu = (await WebAssembly.instantiate(fs.readFileSync(wasm), {})).instance.exports;
    r.ecu.boot(1);
    const heard = new Reader(t => { if (t === 0x86) r.controls.push(Date.now()); });       /* when CONTROL arrived at the ECU */
    r.uart = net.createServer(s => { r.line = s; s.setNoDelay(true); s.on('data', d => { if (!r.serialOn) return; heard.push(d); r.give(d, n => r.ecu.feed(n)); }); s.on('error', () => {}); s.on('close', () => { if (r.line === s) r.line = null; }); });
    await new Promise(ok => r.uart.listen(0, '127.0.0.1', ok));
    r.can = dgram.createSocket('udp4');
    r.can.on('message', (d, from) => {
      r.canPeer = from.port; if (d.length !== 16) return;
      const id = d.readUInt32LE(0); r.canGot++;
      if (r.canOn) r.give(d.subarray(8, 8 + d[4]), n => r.ecu.can_feed(id & 0x1fffffff, id >>> 31, n));
    });
    await new Promise(ok => r.can.bind(0, '127.0.0.1', ok));
    let last = Date.now(), room = 0;
    r.clock = setInterval(() => {
      const steps = Math.min(Math.floor((Date.now() - last) / 10), 40); last += steps * 10; if (last < Date.now() - 400) last = Date.now();
      r.ecu.can_space(Math.max(0, 128 - r.canSent.length));                  /* the queue of the board */
      for (let i = 0; i < r.speed && !r.silent; i++) r.ecu.run(steps);
      const n = r.ecu.taken();
      if (n && r.line && r.serialOn) r.line.write(Buffer.from(new Uint8Array(r.ecu.memory.buffer, r.ecu.output(), n)));
      const c = r.ecu.can_taken();
      if (c) r.canSent.push(...Array.from({ length: c }, (_, i) => Buffer.from(new Uint8Array(r.ecu.memory.buffer, r.ecu.can_output() + 16 * i, 16))));
      room = Math.min(room + steps * r.canRate / 100, 4);              /* the chip keeps five */
      while (room >= 1 && r.canSent.length) { room--; const f = r.canSent.shift(); if (r.canOn && r.canPeer) r.can.send(f, r.canPeer, '127.0.0.1'); }
    }, 10);
    return r;
  }
  give(d, f) { for (let i = 0; i < d.length; i += 1024) { const p = d.subarray(i, i + 1024); new Uint8Array(this.ecu.memory.buffer, this.ecu.input(), 1024).set(p); f(p.length); } }
  /*
   * steady: both cores of the chip in one thread. Without it the emulator is fast enough to measure times, but
   * QEMU 9.2.2 itself crashes now and then when the chip restarts or writes its flash.
   */
  async power(on = true) {
    if (this.chip) { const gone = new Promise(r => this.chip.once('close', r)); this.chip.kill('SIGKILL'); await gone; this.chip = null; }
    if (!on) return;
    this.port = await freePort(); this.canPeer = 0;
    this.chip = spawn(this.qemu, [...(this.steady ? ['-accel', 'tcg,thread=single'] : []), '-M', 'esp32s3', '-m', '2M', '-display', 'none', '-monitor', 'none', '-serial', 'stdio', '-serial', `tcp:127.0.0.1:${this.uart.address().port}`,
      '-drive', `file=${this.flash},if=mtd,format=raw`, '-global', 'driver=timer.esp32s3.timg,property=wdt_disable,value=true',
      '-object', 'can-bus,id=canbus0', '-object', 'can-host-socketcan,id=canhost0,if=vcan0,canbus=canbus0', '-global', 'driver=esp32s3.twai,property=canbus,value=canbus0',
      '-nic', `user,model=open_eth,net=192.168.4.0/24,host=192.168.4.2,dhcpstart=192.168.4.20,hostfwd=tcp:127.0.0.1:${this.port}-${ADDRESS}:80`],
    { env: { ...process.env, LD_PRELOAD: this.shim, JETCU_CAN_PORT: String(this.can.address().port) }, stdio: ['pipe', 'pipe', 'pipe'] });
    const take = d => { this.log += d; };
    this.chip.stdout.on('data', take); this.chip.stderr.on('data', take);
  }
  async says(what, ms = 20000, from = 0) {
    for (const end = Date.now() + ms; this.chip.exitCode === null && Date.now() < end; await pause(50)) { const m = this.log.slice(from).match(what); if (m) return m; }
    throw new Error(`the ESP32 did not say ${what}:\n${this.log.slice(-1500)}`);
  }
  async close() { clearInterval(this.clock); await this.power(false); this.uart.close(); this.line?.destroy(); this.can.close(); }
}

/* The same program with another version in it */
export function renamed(image, version) {
  const b = Buffer.from(image), n = b[1]; let at = 24, sum = 0xef;
  b.fill(0, 48, 80); b.write(version, 48);       /* esp_app_desc_t.version */
  for (let i = 0; i < n; i++) { const len = b.readUInt32LE(at + 4); for (let k = at + 8; k < at + 8 + len; k++) sum ^= b[k]; at += 8 + len; }
  at |= 15; b[at] = sum; at++;
  if (b[23]) createHash('sha256').update(b.subarray(0, at)).digest().copy(b, at);
  return b;
}

/*
 * Every connection from a port of its own. The station remembers a closed one for two minutes, as TCP
 * wants it, and Linux gives a number again after a few hundred connections: that one gets no answer.
 */
let own = 10000 + Math.floor(Math.random() * 20000);
export const connect = port => net.connect({ port, host: '127.0.0.1', localPort: own++ });

/* One HTTP request on a connection of its own */
export function http(port, method, url, { body, headers = {}, host = ADDRESS, timeout = 20000, late = 0 } = {}) {
  return new Promise((ok, no) => {
    const s = connect(port), parts = [];
    s.setTimeout(timeout, () => { s.destroy(); no(new Error(`${method} ${url}: no answer`)); });
    s.on('error', no); s.on('data', d => {
      parts.push(d); const all = Buffer.concat(parts), at = all.indexOf('\r\n\r\n'); if (at < 0) return;
      const head = all.subarray(0, at).toString(), n = +(head.match(/content-length: *(\d+)/i)?.[1] ?? 0);
      if (all.length >= at + 4 + n) { s.destroy(); ok({ status: +head.split(' ')[1], head, body: all.subarray(at + 4, at + 4 + n) }); }
    });
    s.on('close', () => no(new Error(`${method} ${url}: closed`)));
    const h = { Host: host, ...(body ? { 'Content-Length': body.length } : {}), ...headers };
    s.write(`${method} ${url} HTTP/1.1\r\n${Object.entries(h).map(([k, v]) => `${k}: ${v}\r\n`).join('')}\r\n`); if (body) setTimeout(() => s.write(body), late);   /* late: a weak radio */
  });
}

/* A WebSocket page without a browser, which can also go deaf */
export class Page {
  static open(port, { origin = `http://${ADDRESS}`, host = ADDRESS } = {}) {
    return new Promise((ok, no) => {
      const p = new Page(); p.bytes = []; p.texts = []; p.got = 0; p.closed = false; let b = Buffer.alloc(0), up = false;
      const s = p.sock = connect(port);
      s.setTimeout(10000, () => { if (!up) { s.destroy(); no(new Error('no handshake')); } });
      s.write(`GET /ws HTTP/1.1\r\nHost: ${host}\r\nOrigin: ${origin}\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Version: 13\r\nSec-WebSocket-Key: ${randomBytes(16).toString('base64')}\r\n\r\n`);
      s.on('error', no); s.on('close', () => { p.closed = true; no(new Error('closed')); });
      s.on('data', d => {
        b = Buffer.concat([b, d]);
        if (!up) { const at = b.indexOf('\r\n\r\n'); if (at < 0) return; if (!/^HTTP\/1.1 101/.test(b.toString('latin1'))) { s.destroy(); return; } up = true; b = b.subarray(at + 4); }
        for (;;) {
          if (b.length < 2) return; let n = b[1] & 127, at = 2;
          if (n === 126) { if (b.length < 4) return; n = b.readUInt16BE(2); at = 4; }
          if (b.length < at + n) return;
          const data = b.subarray(at, at + n), op = b[0] & 15; b = b.subarray(at + n);
          if (op === 1) { p.texts.push(JSON.parse(data)); ok(p); } else if (op === 2) { p.got += data.length; p.onbytes?.(data); } else if (op === 9) p.put(10, data);
        }
      });
    });
  }
  put(op, d) { const m = randomBytes(4), n = d.length, h = n < 126 ? [0x80 | op, 0x80 | n] : [0x80 | op, 0xfe, n >> 8, n & 255]; this.sock.write(Buffer.concat([Buffer.from(h), m, Buffer.from(d.map((v, i) => v ^ m[i & 3]))])); }
  send(bytes) { this.put(2, Buffer.from(bytes)); }
  take() { this.put(1, Buffer.from('take')); }
  get control() { return !!this.texts.at(-1)?.control; }
  /* the program of the web page on top of this connection */
  ecu() {
    const e = new Ecu(), page = this, t = { get control() { return page.control; }, open: () => t.onstate(true), send: b => page.send(b) };
    e.attach(t); this.onbytes = b => t.onbytes(new Uint8Array(b)); this.sock.on('close', () => { clearInterval(e.beat); t.onstate(false); }); return e;
  }
  close() { this.sock.destroy(); }
}
