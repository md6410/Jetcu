/*
 * The page as a user sees it, delivered by the ESP32 itself: new password, start of the engine,
 * two phones, update. node browser.mjs <folder> <qemu> <ecu wasm> <flash image> <program image> [folder for pictures]
 */
import { createRequire } from 'node:module';
import fs from 'node:fs';
import path from 'node:path';
import { ADDRESS, pause, renamed, Rig } from './rig.mjs';
const { chromium } = createRequire(import.meta.url)('playwright');

const [folder, qemu, wasm, flash, program, out] = process.argv.slice(2);
let bad = 0;
const check = (ok, what) => { if (!ok) { bad++; console.log('wrong: ' + what); } };
const r = await Rig.make({ folder, qemu, wasm, flash });
const until = (p, f, what, ms = 25000) => p.waitForFunction(f, null, { timeout: ms }).then(() => true, () => { check(false, what); return false; });
const shot = (p, n) => out && p.screenshot({ path: path.join(out, `esp32_${n}.png`), fullPage: true });
const READ = () => station.ecu.online && station.ecu.signals.length > 40 && Object.keys(station.ecu.byKey).length === station.ecu.paramCount;
const NEXT = 'the page finds the station again';
let browser;
try {
  await r.power(); await r.says(/station: ready/);
  browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist', `--host-resolver-rules=MAP ${ADDRESS}:80 127.0.0.1:${r.port}`, '--no-proxy-server'] });
  const visitor = async name => {
    const p = await (await browser.newContext({ viewport: { width: 1000, height: 760 } })).newPage();
    p.on('pageerror', e => check(false, `${name}: ${e.message}`));
    await p.addInitScript(() => localStorage.setItem('jetcu-station', JSON.stringify({ lang: 'fa', quality: 'low' })));
    const t = Date.now(); await p.goto(`http://${ADDRESS}/`); await until(p, READ, name + ': settings read'); console.log(`${name} page: complete after ${Date.now() - t} ms`);
    return p;
  };
  const a = await visitor('first');
  await until(a, () => station.ecu.transport.locked && !station.ecu.transport.control, 'locked');
  await a.evaluate(() => { location.hash = 'station'; }); await until(a, () => /^Jetcu-/.test(document.querySelector('#ssid')?.value), 'name of the network');
  await until(a, () => /سریال/.test([...document.querySelectorAll('dl.kv')].at(-1).textContent), 'way to the ECU'); await shot(a, 'station');
  await a.fill('#pass', 'long enough 1'); await a.fill('#pass2', 'long enough 1'); await a.fill('#channel', '11'); await a.click('form button.main');
  await until(a, () => /ذخیره شد/.test(document.querySelector('form.locked .note').textContent), 'saved');
  await until(a, () => station.ecu.transport.control && !station.ecu.transport.locked, NEXT); await until(a, READ, 'settings read again');

  const b = await visitor('second'); await until(b, () => !station.ecu.transport.control, 'second page looks only');
  await until(b, () => { const t = station.ecu.time; window.t0 ??= t; return t > window.t0 + 500; }, 'values in the second page');
  r.speed = 6; await a.evaluate(() => station.ecu.command(2)); await until(a, () => station.ecu.s.PHASE === 7, 'start'); r.speed = 1;
  await a.evaluate(() => { station.ecu.throttle = 0.5; }); await until(b, () => station.ecu.s.THROTTLE > 45, 'throttle, seen in the second page');
  await a.evaluate(() => { location.hash = 'engine'; }); await pause(500); await shot(a, 'engine');
  /* the phone with control disappears: idle, and the other one can still stop */
  await a.context().close(); await until(b, () => station.ecu.faults.has(43), 'idle after the page with control was closed');
  await b.keyboard.press('Escape'); await until(b, () => station.ecu.s.PHASE === 8, 'STOP without control');
  r.speed = 8; await until(b, () => station.ecu.s.PHASE === 0, 'engine off', 40000); r.speed = 1;

  await b.evaluate(() => { location.hash = 'station'; }); await until(b, () => document.querySelector('#channel')?.value === '11', 'channel kept');
  const file = path.join(folder, 'update.bin'); fs.writeFileSync(file, renamed(fs.readFileSync(program), 'browser test'));
  await b.setInputFiles('#program', file); await pause(3500); await b.click('form:has(#program) button.main');
  await until(b, () => document.querySelector('form:has(#program) progress').value > 0.2, 'progress of the update'); await shot(b, 'update');
  await b.waitForEvent('load', { timeout: 45000 });      /* the page loads itself again, it may be newer too */
  await until(b, () => /browser test/.test([...document.querySelectorAll('dl.kv')].at(-1)?.textContent), 'new version on the page', 45000); await until(b, READ, 'settings after the update'); await shot(b, 'updated');
} catch (e) { check(false, e.stack); }
fs.writeFileSync(path.join(folder, 'console.log'), r.log);
await browser?.close(); await r.close();
console.log(bad ? `ESP32 in the browser: ${bad} problems` : 'ESP32 in the browser: all passed');
process.exit(bad ? 1 : 0);
