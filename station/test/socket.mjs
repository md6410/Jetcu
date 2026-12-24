/*
 * The page of the ESP32 in two browsers, over real WebSockets. This program plays the ESP32:
 * its rules (esp32/main/bridge.c) and the ECU with the simulated engine run as WebAssembly.
 */
import { createRequire } from 'node:module';
import { createHash } from 'node:crypto';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import http from 'node:http';
import os from 'node:os';
import path from 'node:path';
const { chromium } = createRequire(import.meta.url)('playwright');
const here = import.meta.dirname, top = path.join(here, '../..'), dist = path.join(here, '../dist'), out = process.argv[2];
let bad = 0;
const check = (ok, what) => { if (!ok) { bad++; console.log('wrong: ' + what); } };

const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'bridge-')), file = path.join(tmp, 'b.wasm');
execFileSync('clang', ['--target=wasm32', '-Os', '-ffreestanding', '-nostdlib', '-mbulk-memory', '-Wall', '-Wextra', '-Werror', '-Wl,--no-entry', '-I' + here + '/include', '-I' + top + '/firmware/lib', '-I' + top + '/station/esp32/main', path.join(here, 'bridge.c'), top + '/station/esp32/main/bridge.c', top + '/firmware/lib/comm/jl_link.c', top + '/firmware/lib/comm/jl_proto.c', '-o', file], { stdio: 'inherit' });
const ecu = (await WebAssembly.instantiate(fs.readFileSync(path.join(dist, 'demo.wasm')), {})).instance.exports;
const rules = (await WebAssembly.instantiate(fs.readFileSync(file), { env: { to_ecu: (p, n) => { new Uint8Array(ecu.memory.buffer, ecu.input(), n).set(new Uint8Array(rules.memory.buffer, p, n)); ecu.feed(n); flush(); } } })).instance.exports;
fs.rmSync(tmp, { recursive: true });
const give = (d, f) => { for (let i = 0; i < d.length; i += 4096) { const part = d.subarray(i, i + 4096); new Uint8Array(rules.memory.buffer, rules.input(), 4096).set(part); f(part.length); } };

/* the least of a WebSocket server */
const pages = [null, null, null, null];
function put(sock, op, d) {
  const h = d.length < 126 ? [0x80 | op, d.length] : d.length < 65536 ? [0x80 | op, 126, d.length >> 8, d.length & 255] : null;
  if (h) sock.write(Buffer.concat([Buffer.from(h), d])); else for (let i = 0; i < d.length; i += 60000) put(sock, op, d.subarray(i, i + 60000));
}
const tell = () => pages.forEach((s, k) => s && put(s, 1, Buffer.from(JSON.stringify({ control: rules.holder() === k, locked: !!rules.locked() }))));
function flush() { const n = ecu.taken(); if (!n) return; const d = Buffer.from(new Uint8Array(ecu.memory.buffer, ecu.output(), n)); give(d, m => rules.from_ecu(m)); for (const s of pages) if (s) put(s, 2, d); }
let quiet = false;                               /* the ECU does not answer */
const server = http.createServer((q, r) => {
  if (q.url === '/') { r.writeHead(200, { 'Content-Type': 'text/html; charset=utf-8', 'Content-Encoding': 'gzip' }); r.end(fs.readFileSync(path.join(dist, 'station.html.gz'))); }
  else if (q.url === '/api/info') r.end(JSON.stringify({ ssid: 'Jetcu-TEST', channel: 6, off_min: 0, locked: !!rules.locked(), line: 'serial', damaged: 0, running: false, pages: pages.filter(Boolean).length, version: 'test', date: 'today', part: 'ota_0', seconds: 5, reset: 1, free: 100000, chip_c: 45 }));
  else if (q.url === '/api/wifi') { let s = ''; q.on('data', d => { s += d; }); q.on('end', () => { const { pass } = JSON.parse(s); r.end('ok'); if (pass === 'long enough 1') { rules.init(0); pages.forEach(p => p?.destroy()); } }); }
  else { r.writeHead(404); r.end(); }
});
server.on('upgrade', (q, sock) => {
  const k = pages.indexOf(null);
  if (k < 0) { sock.destroy(); return; }
  sock.write('HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: ' + createHash('sha1').update(q.headers['sec-websocket-key'] + '258EAFA5-E914-47DA-95CA-C5AB0DC85B11').digest('base64') + '\r\n\r\n');
  pages[k] = sock; rules.open(k); tell();
  let b = Buffer.alloc(0);
  sock.on('data', d => {
    b = Buffer.concat([b, d]);
    for (;;) {
      if (b.length < 2) return;
      let n = b[1] & 127, at = 2;
      if (n === 126) { if (b.length < 4) return; n = b.readUInt16BE(2); at = 4; }
      if (b.length < at + 4 + n) return;
      const mask = b.subarray(at, at + 4), data = Buffer.from(b.subarray(at + 4, at + 4 + n)), op = b[0] & 15;
      data.forEach((v, i) => { data[i] = v ^ mask[i & 3]; }); b = b.subarray(at + 4 + n);
      if (op === 2 && !quiet) give(data, m => rules.data(k, m));
      else if (op === 1 && String(data) === 'take') { rules.take(k); tell(); }
      else if (op === 8) sock.end();
    }
  });
  sock.on('error', () => {});
  sock.on('close', () => { pages[k] = null; rules.shut(k); tell(); });
});
await new Promise(r => server.listen(0, '127.0.0.1', r));
ecu.boot(1); rules.init(1);
let last = Date.now(), speed = 1;
const clock = setInterval(() => { const n = Math.min(Math.floor((Date.now() - last) / 10), 40); last += n * 10; if (!quiet) { for (let i = 0; i < speed; i++) ecu.run(n); flush(); } }, 40);

const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
async function visitor(name) {
  const p = await (await browser.newContext({ viewport: { width: 1000, height: 760 } })).newPage();
  p.on('pageerror', e => check(false, `${name}: ${e.message}`));
  await p.addInitScript(() => localStorage.setItem('jetcu-station', JSON.stringify({ lang: 'fa', quality: 'low' })));
  await p.goto(`http://127.0.0.1:${server.address().port}/`);
  await until(p, () => station.ecu.signals.length > 40 && Object.keys(station.ecu.byKey).length === station.ecu.paramCount, name + ': settings read');
  return p;
}
const until = (p, f, what) => p.waitForFunction(f, null, { timeout: 15000 }).then(() => true, () => { check(false, what); return false; });
const shot = (p, n) => out && p.screenshot({ path: path.join(out, `socket_${n}.png`) });
const pause = ms => new Promise(r => setTimeout(r, ms));
const phase = p => p.evaluate(() => station.ecu.s.PHASE);
const start = p => p.evaluate(() => station.ecu.command(2));

const a = await visitor('first');
/* factory password: only looking */
await until(a, () => station.ecu.transport.locked, 'page knows that it is locked');
await until(a, () => /رمز کارخانه/.test(document.querySelector('.control').textContent), 'page says why it is locked'); await shot(a, 'locked');
await start(a); await a.evaluate(() => station.ecu.set('fuel.max_3', 0.33)); await pause(500);
check(await phase(a) === 0 && await a.evaluate(() => Math.abs(station.ecu.value('fuel.max_3') - 0.33) > 0.01), 'locked station let a command through');
check(rules.can_kbit() === 500, 'speed of the CAN bus');
/* new password, the station restarts */
await a.evaluate(() => { location.hash = 'station'; }); await a.waitForSelector('#ssid'); await until(a, () => document.querySelector('#ssid').value === 'Jetcu-TEST', 'name of the network');
await a.fill('#pass', 'long enough 1'); await a.fill('#pass2', 'long enough 1'); await a.click('form button.main');
await until(a, () => station.ecu.transport.control && station.ecu.online && Object.keys(station.ecu.byKey).length === station.ecu.paramCount, 'control after the new password');
/* the first page flies, the second one looks */
const b = await visitor('second');
await until(b, () => !station.ecu.transport.control && !document.querySelector('.control .main:not([hidden])')?.disabled, 'second page offers to take control'); await shot(b, 'second');
await start(b); await pause(300); check(await phase(b) === 0, 'second page could start');
speed = 6; await start(a); await until(a, () => station.ecu.s.PHASE === 7, 'start'); speed = 1;
await a.evaluate(() => { station.ecu.throttle = 0.5; }); await until(b, () => station.ecu.s.THROTTLE > 45, 'throttle of the first page');
await b.evaluate(() => [...document.querySelectorAll('.control button.main')].find(x => !x.hidden && /گرفتن/.test(x.textContent)).click());
await until(b, () => station.ecu.transport.control, 'second page took control'); await until(a, () => !station.ecu.transport.control, 'first page lost control');
await pause(800); { const x = await b.evaluate(() => [station.ecu.s.THROTTLE, station.ecu.throttle]); check(x[0] > 45, 'throttle jumped when control changed: ' + x); }
/* the page with control is closed: idle, and STOP still works from the other one */
await b.context().close(); await until(a, () => station.ecu.faults.has(43) && station.ecu.s.SETPOINT < 60000, 'idle after the controlling page was closed');
await a.keyboard.press('Escape'); await until(a, () => station.ecu.s.PHASE === 8, 'STOP without control');
/* the ECU stops talking, and comes back */
quiet = true; await until(a, () => !station.ecu.online, 'page notices that the ECU is silent'); quiet = false; await until(a, () => station.ecu.online, 'page finds the ECU again');

clearInterval(clock); await browser.close(); server.close(); pages.forEach(p => p?.destroy());
console.log(bad ? `station over WebSocket: ${bad} problems` : 'station over WebSocket: all passed');
process.exit(bad ? 1 : 0);
