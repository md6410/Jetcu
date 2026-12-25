/* The page's message code against the real ECU program (as WebAssembly). */
import fs from 'node:fs';
import assert from 'node:assert/strict';
import { program } from './program.mjs';
import { Ecu, ACT, CMD, GET, programHead, protocolRead, protocolWrite, spectrum, Reader, frame } from '../src/link.js';
import { Demo } from '../src/demo.js';
import { PARAMS, SIGNALS, SENTENCES, FAULTS } from '../src/texts.js';

const ecu = new Ecu(), demo = new Demo(fs.readFileSync(process.argv[2]));
const got = {}; for (const n of ['ack', 'map', 'tune', 'protocol', 'monitor', 'scope', 'text', 'state']) ecu.addEventListener(n, e => { (got[n] ||= []).push(e.detail); });
ecu.attach(demo);
await new Promise(r => setTimeout(r, 200));
clearInterval(demo.timer); demo.onbeat = null;
const run = s => { for (let t = 0; t < s; t += 0.2) { ecu.send(0x86, [0, ...new Uint8Array(new Float32Array([ecu.throttle]).buffer)]); demo.steps(20); } };
run(3);
assert.equal(Object.keys(ecu.byKey).length, ecu.paramCount); assert.equal(ecu.signals.length, ecu.signalCount);
for (const k of Object.keys(ecu.byKey)) assert.ok(PARAMS[k] || PARAMS[k.replace(/^(starter|pump|separator)\./, 'motor.')] || PARAMS[k.replace(/_\d+$/, '_#')], 'no text for ' + k);
for (const s of ecu.signals) assert.ok(SIGNALS[s.key], 'no text for ' + s.key);

ecu.command(CMD.START); run(30);
assert.equal(ecu.s.PHASE, 7); assert.ok(Math.abs(ecu.s.RPM - 45000) < 900);
ecu.action(ACT.LEARN, 1); ecu.throttle = 0.5; run(15); assert.ok(Math.abs(ecu.s.RPM - 97500) < 1500);
ecu.get(GET.MAP); assert.equal(got.map.at(-1).bins, 64); assert.ok(got.map.at(-1).map.some(v => v > 0));
ecu.get(GET.SCOPE); run(0.4);
const sp = spectrum(got.scope[0]), top = sp.reduce((a, b) => b[1] > a[1] ? b : a);
assert.ok(Math.abs(top[0] - ecu.s.RPM / 60) < 30, 'spectrum peak ' + top[0]);
ecu.get(GET.SWIWIN); run(0.3);
const p = protocolRead(got.protocol[0]);
assert.ok(!p.can && p.messages.length > 5); assert.deepEqual(protocolWrite(p), got.protocol[0]);
ecu.sendProtocol(protocolWrite(p)); assert.equal(got.ack.at(-1).text, 'stop the engine first');
ecu.command(CMD.STOP); run(70); assert.equal(ecu.s.PHASE, 0);
ecu.sendProtocol(protocolWrite({ ...p, name: 'Mine' })); assert.equal(got.ack.at(-1).result, 0);
ecu.set('comm.serial', 3); assert.equal(ecu.value('comm.serial'), 3); ecu.get(GET.MONITOR); run(1); assert.ok(got.monitor.length > 10);
ecu.set('engine.idle_rpm', 200000); run(0.1); assert.ok(ecu.state.error && SENTENCES[ecu.state.error]);
ecu.set('engine.idle_rpm', 45000); run(0.1); assert.equal(ecu.state.error, '');
ecu.set('starter.pole_pairs', 1); ecu.set('starter.i_max', 70); run(0.1); assert.equal(ecu.state.motor, 1); assert.ok(SENTENCES[ecu.state.error]);
ecu.action(ACT.DEFAULTS); run(2); assert.equal(ecu.value('starter.i_max'), 40);
assert.equal(ecu.value('engine.confirmed'), 0);
assert.ok(ecu.series('RPM', 60).length > 500); assert.ok([...ecu.events.values()].length > 5);
ecu.log = []; run(1); assert.ok(ecu.csv().split('\n').length > 5);
for (const f of Object.keys(FAULTS)) assert.ok(FAULTS[f].length === 5);

/* a new program for the ECU, over a line that loses messages */
{
  const send = demo.send.bind(demo), wait = ms => new Promise(r => setTimeout(r, ms));
  ecu.get(GET.PROGRAM); assert.deepEqual([ecu.program.version, ecu.program.previous, ecu.program.can, ecu.program.trial], ['demo', '', true, false]);
  assert.equal(programHead(program('x')).version, 'x'); assert.equal(programHead(program('x').subarray(0, 5000)), null); assert.equal(programHead(new Uint8Array(10)), null);
  const through = async () => { for (let i = 0; i < 80 && ecu.file; i++) { await wait(100); ecu.tick(); } };
  ecu.sendProgram(program('other', 9000, 'V8')); await through(); assert.equal(ecu.program.error, 'the program is for another board'); assert.equal(ecu.file, null);
  let k = 0, dropped = 0; demo.send = b => { if (b[2] === 0x8b && b[6] === 2 && ++k % 7 === 0) dropped++; else send(b); };
  ecu.sendProgram(program('two')); await through();
  demo.send = send; assert.ok(dropped > 3); assert.equal(ecu.program.state, 2); assert.equal(ecu.program.got, 20000);
  ecu.sendProgram(program('large', 500000)); await through(); assert.equal(ecu.program.state, 2);
  ecu.sendProgram(program('two')); await through(); assert.equal(ecu.program.state, 2);
  let again = 0; ecu.addEventListener('restart', () => again++); run(5);
  ecu.installProgram(); assert.equal(ecu.program.state, 3); run(1);
  for (let i = 0; i < 40 && !again; i++) { ecu.tick(); run(0.2); }
  run(3); assert.equal(again, 1); assert.deepEqual([ecu.program.version, ecu.program.previous, ecu.program.trial], ['two', 'demo', true]);
  assert.equal(Object.keys(ecu.byKey).length, ecu.paramCount); assert.equal(ecu.signals.length, ecu.signalCount);
  ecu.command(CMD.START); run(0.4); assert.equal(got.text.at(-1).text, 'start refused: the new program is still on trial');
  run(11); assert.equal(ecu.program.trial, false); assert.equal(ecu.program.result, 1);
  ecu.sendProgram(program('three')); demo.send = () => {}; ecu.file && ecu.cancelProgram(); demo.send = send; assert.equal(ecu.file, null);
}

/* a page that is opened while the ECU already sends values for another one */
{
  const late = new Ecu(); let sent = [], values = 0; const t = { open: () => t.onstate(true), send: b => sent.push(b), control: true };
  late.addEventListener('data', () => values++); late.attach(t); clearInterval(late.beat);
  const n = ecu.signals.length, u = (v, k) => Array.from({ length: k }, (_, i) => v >>> 8 * i & 255), tele = frame(5, new Array(12 + 4 * n).fill(0));
  t.onbytes(tele); t.onbytes(frame(1, [1, ...u(0, 2), ...u(n, 2), 88, 0])); t.onbytes(tele);
  for (let i = 0; i < n; i++) t.onbytes(frame(4, [...u(i, 2), 0, 65 + i % 26, 48 + i % 10, 65 + (i / 26 | 0), 0, 0]));
  t.onbytes(tele); t.onbytes(tele); assert.equal(values, 2); assert.equal(late.histN, 2);
  /* the ECU restarts: everything is read again, the recording stays */
  const at = ms => frame(5, [...u(ms, 4), ...new Array(8 + 4 * n).fill(0)]); late.log = []; t.onbytes(at(5000)); assert.equal(late.log.length, 1); sent = [];
  t.onbytes(at(300)); assert.equal(late.signalCount, 0); assert.equal(late.online, false); assert.equal(late.log.length, 1); assert.deepEqual(sent.map(b => b[2]), [0x81, 0x89]);
}

/* every sentence of the firmware has a translation */
const src = ['firmware/core/jetcu_profile.c', 'firmware/lib/motor/jl_motor.c', 'firmware/lib/comm/jl_proto.c', 'firmware/app/ecu_app.c', 'firmware/app/ecu_tune.c', 'firmware/app/ecu_link.c', 'firmware/lib/update/jl_update.c'].map(f => fs.readFileSync(new URL('../../' + f, import.meta.url), 'utf8')).join('\n');
for (const m of src.matchAll(/(?:return|error =|ecu_text\(a, \d,|finish\(a, ECU_TS_\w+,|text = )\s*"([^"]{3,})"/g)) assert.ok(SENTENCES[m[1]] || ['no profile', 'unknown'].includes(m[1]), 'no translation: ' + m[1]);

/* and those of the boards: whatever looks like a sentence there */
const board = fs.globSync(new URL('../../firmware/board/*/*.c', import.meta.url).pathname).map(f => fs.readFileSync(f, 'utf8').replace(/\/\*[^]*?\*\//g, '')).join('\n');
const spoken = [...board.matchAll(/"([a-z][^"\\%]{12,})"/g)].map(m => m[1]).filter(s => / \S+ /.test(s) && !s.endsWith(': '));
assert.ok(spoken.length > 30); for (const s of spoken) assert.ok(SENTENCES[s], 'no translation: ' + s);

/* and those of the ESP32 */
const esp = ['bridge.c', 'web.c', 'update.c'].map(f => fs.readFileSync(new URL('../esp32/main/' + f, import.meta.url), 'utf8')).join('\n');
const said = [...esp.matchAll(/(?:return|error = (?:[^;"]*\? )?|sendstr\(r,|HTTPD_403_FORBIDDEN,|\?|:)\s*"([a-z][^"\\%]{6,})"/g)].map(m => m[1]).filter(s => / /.test(s) || s === 'refused');
assert.ok(said.length > 12); for (const s of said) assert.ok(SENTENCES[s], 'no translation: ' + s);

/* damaged bytes */
let n = 0; const r = new Reader(() => n++), good = frame(5, [1, 2, 3]);
r.push(new Uint8Array([1, 0xa5, 0x5a, 7, 7, 3, 0, 1, 2, 3, 0, 0, 0xa5])); for (const b of good) r.push([b]); r.push(good);
assert.equal(n, 2);
console.log('station link: all passed');
process.exit(0);
