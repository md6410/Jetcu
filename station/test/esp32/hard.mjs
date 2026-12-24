/*
 * The hard cases for the ESP32: strangers, slow and dead phones, a broken serial line, bad
 * updates. node hard.mjs <folder> <qemu> <ecu wasm> <flash image> <program image>
 */
import fs from 'node:fs';
import { program as ecuProgram } from '../program.mjs';
import { ADDRESS, connect, http, Page, pause, renamed, Rig } from './rig.mjs';

const [folder, qemu, wasm, flash, program] = process.argv.slice(2);
const FROM = { Origin: `http://${ADDRESS}` }, PASS = 'long enough 1', image = fs.readFileSync(program);
let bad = 0, checks = 0;
const check = (ok, what) => { checks++; if (!ok) { bad++; console.log('wrong: ' + what); } };
const until = async (f, what, ms = 8000) => { for (const end = Date.now() + ms; Date.now() < end; await pause(20)) if (await Promise.resolve().then(f).catch(() => false)) { checks++; return true; } check(false, what); return false; };

const r = await Rig.make({ folder, qemu, wasm, flash });
const info = async () => JSON.parse((await http(r.port, 'GET', '/api/info')).body);
const post = async (url, body, headers = FROM) => { const a = await http(r.port, 'POST', url, { body: Buffer.from(body), headers, timeout: 40000 }); return [a.status, String(a.body)]; };
const wifi = o => post('/api/wifi', JSON.stringify({ ssid: 'Jet', pass: '', ...o }));
const ready = async from => { await r.says(/station: ready/, 25000, from); await until(async () => (await info()).line === 'serial', 'serial line works'); };
const again = async f => { const from = r.log.length; await f(); await ready(from); };
const refused = async o => { try { const p = await Page.open(r.port, o); await pause(300); const c = p.closed; p.close(); return c; } catch { return true; } };

try {
  await again(() => r.power());

  /* factory password, strangers */
  let i = await info();
  check(i.locked && /^Jetcu-/.test(i.ssid) && i.part === 'ota_0' && i.reset === 1, 'first start: ' + JSON.stringify(i));
  check((await post('/api/update', image.subarray(0, 5000)))[0] === 403, 'update with the factory password');
  check((await post('/api/wifi', '{}', {}))[0] === 403 && (await post('/api/wifi', '{}', { Origin: 'http://evil.example' }))[0] === 403, 'Wi-Fi settings from a stranger');
  check(await refused({ origin: 'http://evil.example' }) && await refused({ host: 'evil.example', origin: 'http://evil.example' }), 'WebSocket of a stranger');
  check((await http(r.port, 'GET', '/', { headers: { Cookie: 'x'.repeat(1200) } })).status === 200, 'a browser with long headers');
  for (const [o, e] of [[{ pass: 'short' }, /10 to 63/], [{ pass: 'jetcu-setup' }, /factory/], [{ pass: PASS, ssid: '' }, /1 to 32/], [{ pass: '' }, /10 to 63/], [{ pass: PASS, channel: 12 }, /channel/], [{ pass: PASS, off_min: -1 }, /minutes/]]) {
    const a = await wifi(o); check(a[0] === 400 && e.test(a[1]), 'Wi-Fi setting ' + JSON.stringify(o) + ': ' + a);
  }
  { const a = await http(r.port, 'POST', '/api/wifi', { body: Buffer.from('{"ssid":"Jet","pass":"short"}'), headers: FROM, late: 900 }).catch(e => ({ status: e.message })); check(a.status === 400, 'Wi-Fi settings over a weak radio: ' + a.status); }
  await again(async () => { check((await wifi({ pass: PASS, channel: 3 }))[0] === 200, 'new password'); });
  i = await info(); check(!i.locked && i.ssid === 'Jet' && i.channel === 3 && i.reset === 3, 'after the new password: ' + JSON.stringify(i));
  await again(async () => { check((await wifi({ ssid: 'Jet 2' }))[0] === 200, 'new name, old password'); });
  r.steady = false; await again(() => r.power());  /* power gone; from here on in real time */
  i = await info(); check(!i.locked && i.ssid === 'Jet 2' && i.channel === 3, 'settings after switching off: ' + JSON.stringify(i));

  /* the engine runs, one page has control */
  const a = await Page.open(r.port), ecu = a.ecu();
  await until(() => a.control && ecu.paramCount && Object.keys(ecu.byKey).length === ecu.paramCount && ecu.signals.length === ecu.signalCount, 'all settings read', 15000);
  r.speed = 6; ecu.command(2); await until(() => ecu.s.PHASE === 7, 'start', 25000); r.speed = 1;
  ecu.throttle = 0.5; await until(() => ecu.s.THROTTLE > 45, 'throttle');
  check((await info()).running, 'the station knows that the engine runs');
  check((await wifi({}))[1] === 'the engine is running', 'restart with a running engine');
  { const [s, t] = await post('/api/update', image); check(s === 409 && t === 'the engine is running', `update with a running engine: ${s} ${t}`); }

  /* deaf pages, half downloads, idle connections and new visitors must not delay the pilot */
  {
    let last = Date.now(), quiet = 0, lost = false, values = 0; const seen = () => { values++; quiet = Math.max(quiet, Date.now() - last); last = Date.now(); lost ||= ecu.faults.has(43); };
    ecu.addEventListener('data', seen); const sent = a.got; r.controls.length = 0; ecu.send(0x85, [20, 0]);
    const junk = [];
    for (let k = 0; k < 2; k++) { const p = await Page.open(r.port); p.sock.pause(); junk.push(p); }
    for (let k = 0; k < 3; k++) { const s = connect(r.port); s.on('error', () => {}); s.pause(); s.write(`GET / HTTP/1.1\r\nHost: ${ADDRESS}\r\n\r\n`); junk.push({ close: () => s.destroy() }); }
    for (let k = 0; k < 8; k++) { const s = connect(r.port); s.on('error', () => {}); if (k & 1) s.write('GET / HT'); junk.push({ close: () => s.destroy() }); await pause(150); }
    const closed = () => (r.log.match(/takes no data/g) || []).length === 2;
    for (const from = Date.now(); Date.now() < from + (closed() ? 13000 : 30000);) { ecu.askParams(); await pause(100); ecu.askParams(); await info().catch(() => {}); await pause(100); }      /* much to send: fills the memory of the deaf ones */
    const gap = Math.max(...r.controls.slice(1).map((t, k) => t - r.controls[k]));
    console.log(`with slow phones: longest pause of the commands ${gap} ms, of the values ${quiet} ms`);
    check(r.controls.length > 40 && gap < 600 && !lost, `commands were late: ${r.controls.length}, ${lost ? 'and the ECU noticed' : ''}`); check(values > 80 && quiet < 900, `values were late: ${values}`); check(!a.closed, 'the page with control was closed');
    { const n = (await info()).pages; check(n === 1, `deaf pages are closed: ${n}, sent ${a.got - sent}`); } ecu.send(0x85, [100, 0]);
    for (const j of junk) j.close(); ecu.removeEventListener('data', seen);
    check((await http(r.port, 'GET', '/')).body.length > 200000, 'page after that');
  }
  /* four pages, the fifth hears why not */
  {
    const more = [await Page.open(r.port), await Page.open(r.port), await Page.open(r.port)], five = await Page.open(r.port); await pause(200);
    check(five.texts[0].full && five.closed && !more[2].closed && !more[2].control, 'fifth page');
    more[0].take(); await until(() => more[0].control && !a.control, 'other page takes control'); a.take(); await until(() => a.control, 'and back');
    for (const p of more) p.close(); await until(async () => (await info()).pages === 1, 'pages closed');
  }

  /* the serial line breaks: over CAN, at 50 kbit/s like the TJ100 about 400 messages per second */
  check(r.canGot === 0, 'the station was on the CAN bus without need');
  r.canRate = 400; r.serialOn = false;
  const dead = Date.now(), before_can = (await info()).damaged; let way;
  await until(async () => (way = await info()).line === 'can', 'change to CAN');
  console.log(`change to CAN after ${Date.now() - dead} ms, damaged messages ${way.damaged - before_can}, from the station ${r.canGot}`);
  ecu.askParams();                                 /* much to send on a slow bus: the values must go on */
  ecu.throttle = 0.7; await until(() => ecu.s.THROTTLE > 65, 'throttle over CAN', 3000);
  const before = ecu.time; await pause(1500); check(ecu.time > before, 'values over CAN');
  r.serialOn = true; await until(async () => (await info()).line === 'serial', 'back to the serial line');
  await pause(300); const count = r.canGot; await pause(1000); check(r.canGot === count, 'the station stays on the CAN bus');
  ecu.throttle = 0.4; await until(() => ecu.s.THROTTLE < 45, 'throttle after that');

  /* the ECU is silent, then comes back */
  r.silent = true; await until(async () => (await info()).line === 'none', 'silent ECU'); r.silent = false; await until(async () => (await info()).line === 'serial', 'ECU again');
  ecu.command(1); r.speed = 6; await until(() => ecu.s.PHASE === 0, 'engine off', 40000); r.speed = 1;
  await until(async () => !(await info()).running, 'the station knows that the engine is off');

  /* updates that must not work */
  a.close(); r.steady = true; await again(() => r.power());
  const hurt = Buffer.from(image); hurt[400000] ^= 1;
  const other = renamed(image, 'x'); other.fill(0, 80, 112); other.write('other', 80);
  for (const [f, e, what] of [[Buffer.alloc(200000, 7), /not a program/, 'rubbish'], [other, /not a program/, 'another program'], [hurt, /damaged/, 'damaged'], [image.subarray(0, 600000), /damaged/, 'cut off'], [Buffer.alloc(0), /damaged|not a program/, 'empty']]) {
    const [s, t] = await post('/api/update', f); check(s === 400 && e.test(t), `update with a ${what} file: ${s} ${t}`);
  }
  { const s = connect(r.port); s.on('error', () => {}); s.write(`POST /api/update HTTP/1.1\r\nHost: ${ADDRESS}\r\nOrigin: http://${ADDRESS}\r\nContent-Length: ${image.length}\r\n\r\n`); s.write(image.subarray(0, 300000)); await pause(1500); s.destroy(); }
  await until(async () => (await post('/api/update', Buffer.alloc(0)))[1] !== 'an update is running', 'connection lost during an update', 20000);
  /* phones that disappear during an update while others ask: once broke the memory of the network */
  for (let k = 0; k < 15; k++) {
    const s = connect(r.port); s.on('error', () => {});
    s.write(`POST /api/update HTTP/1.1\r\nHost: ${ADDRESS}\r\nOrigin: http://${ADDRESS}\r\nContent-Length: ${image.length}\r\n\r\n`); s.write(image.subarray(0, 60000)); await pause(400); s.destroy();
    await until(async () => (await post('/api/update', Buffer.alloc(0)))[1] !== 'an update is running', 'ready for the next update', 15000);
  }
  i = await info(); check(i.part === 'ota_0' && i.reset === 1, 'still the first program, without a restart');

  /* a good one stays, a broken one goes */
  await again(async () => { const x = await post('/api/update', renamed(image, 'second')); check(x[0] === 200, 'update: ' + x); });
  i = await info(); check(i.version === 'second' && i.part === 'ota_1' && i.ssid === 'Jet 2', 'after the update: ' + JSON.stringify(i));
  await r.says(/the new program works/, 30000);
  await again(async () => { const x = await post('/api/update', renamed(image, 'broken')); check(x[0] === 200, 'update: ' + x); });
  i = await info(); check(i.version === 'second' && i.part === 'ota_1', 'after the broken update: ' + JSON.stringify(i));

  /* a new program for the ECU itself goes through the station, which stays on */
  const install = async (e, version, size, ms) => {
    const t = Date.now(); e.sendProgram(ecuProgram(version, size)); await until(() => !e.file, 'the ECU has got its new program', ms);
    console.log(`${size} bytes for the ECU: ${Date.now() - t} ms`); check(e.program.state === 2, 'the file for the ECU: ' + JSON.stringify(e.program));
    e.installProgram(); await until(() => e.program?.state === 0 && e.program.version === version, 'the new program of the ECU answers', 20000);
    await until(() => !e.program?.trial && e.program?.result === 1, 'and is kept', 20000);
    await until(() => e.paramCount && Object.keys(e.byKey).length === e.paramCount && e.signals.length === e.signalCount, 'its settings are read again', 15000);
  };
  {
    const c = await Page.open(r.port), e = c.ecu(), before = (await info()).seconds; await until(() => c.control && e.online, 'page for the update of the ECU');
    e.get(7); await until(() => e.program?.version === 'demo', 'version of the ECU');
    await install(e, 'ecu 2', 150000, 30000); i = await info(); check(i.seconds >= before + 5 && i.part === 'ota_1' && !c.closed, 'the station stayed on: ' + JSON.stringify(i)); c.close();
  }

  /* password forgotten */
  await again(() => r.chip.stdin.write('hello forforget\n'));
  i = await info(); check(i.locked && /^Jetcu-/.test(i.ssid), 'password forgotten: ' + JSON.stringify(i));
  /* serial line dead from the start: the station still knows the speed of the bus */
  r.steady = false; r.serialOn = false; const from = r.log.length; await r.power(); await r.says(/station: ready/, 25000, from);
  await until(async () => (await info()).line !== 'serial' && /now on CAN/.test(r.log.slice(from)), 'CAN after a start without the serial line', 12000);
  const b = await Page.open(r.port), e2 = b.ecu(); await until(() => e2.online && e2.s.PHASE === 0, 'page over CAN from the start', 20000);

  check(r.log.match(/Guru Meditation|abort\(\) was called|assert failed/g)?.length === 1, 'only the broken program crashes');
  console.log(`least free memory ${i.free} bytes, damaged messages ${i.damaged}`);
} catch (e) { check(false, e.stack); }
fs.writeFileSync(folder + '/console.log', r.log);
await r.close();
console.log(bad ? `ESP32: ${bad} problems` : `ESP32: ${checks} checks passed`);
process.exit(bad ? 1 : 0);
