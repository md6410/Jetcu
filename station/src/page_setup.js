/* Setting up a new engine, step by step, with the automatic tuning. */
import { ACT, CMD } from './link.js';
import { Plot, short } from './plot.js';
import { BLOCKS, PHASES } from './texts.js';
import { PRESETS, errorText, usePreset } from './page_settings.js';
import { cls, control, h, holdButton, num, pick, put, sentence, t, text } from './ui.js';

export function setupPage(ecu, view) {
  const s = ecu.s, rows = [], items = [];
  const params = (...keys) => h('div.params', keys.filter(k => ecu.byKey[k]).map(k => { const r = control(ecu, ecu.byKey[k]); rows.push(r); return r; }));
  const go = (label, page) => h('button', { type: 'button', onclick: () => view.go(page) }, label);
  const tune = (label, kind, which = 0, when = () => true) => { const b = h('button', { type: 'button', onclick: () => ecu.action(ACT.TUNE, kind, which) }, label); live.push(() => { b.disabled = !ecu.online || ecu.tune?.state === 1 || !when(); }); return b; };
  const live = [], off = () => !ecu.running, run = () => s.PHASE === 7;
  const step = (title, note, state, ...body) => {
    const mark = h('i.mark'), e = h('details.panel.step', h('summary', mark, h('span', title), h('small', h('bdi'))), h('p.note', note), body);
    live.push(() => { const [ok, txt] = state(); mark.className = 'mark ' + (ok === true ? 'ok' : ok === false ? 'no' : ''); text(mark, ok === true ? '✓' : ok === false ? '!' : '•'); text(e.querySelector('summary bdi'), txt); });
    items.push(e); return e;
  };
  const check = (name, get) => { const m = h('i.mark'), b = h('b', { dir: 'ltr' }), e = h('li', m, h('span', name), b); live.push(() => { const [ok, txt] = get(); m.className = 'mark ' + (ok ? 'ok' : 'no'); text(m, ok ? '✓' : '!'); text(b, txt); }); return e; };
  const test = (label, what, value) => { const b = h('button', { type: 'button', onclick: () => ecu.action(ACT.TEST, s.CMD_TEST === what ? 0 : what, value ? value() : 0) }); live.push(() => { text(b, s.CMD_TEST === what ? t('پایان: ', 'Stop: ') + label : label); b.className = s.CMD_TEST === what ? 'main' : ''; b.disabled = !ecu.online || ecu.running; }); return b; };
  const trip = (name, bit) => { const m = h('i.mark'); live.push(() => { const on = (s.IO_TRIP | 0) & bit; m.className = 'mark ' + (on ? 'no' : 'ok'); text(m, on ? '!' : '✓'); }); return h('li', m, h('span', name)); };
  const reading = (name, key, unit, digits) => { const b = h('b', { dir: 'ltr' }); live.push(() => text(b, `${(s[key] || 0).toFixed(digits)} ${unit}`)); return h('div', h('dt', name), h('dd', b)); };
  const speed = h('input', { type: 'range', min: '5', max: '100', value: '30', id: 'testspeed', 'aria-label': t('سرعت آزمایش', 'Test speed') });

  /* result of the tuning runs */
  const bar = h('i'), bars = h('div.meter.wide', bar), title = h('h3'), said = h('p'), result = h('div'), yes = h('button.main', { type: 'button', onclick: () => ecu.action(ACT.ACCEPT) }, t('پذیرفتن نتیجه', 'Accept the result')), no = h('button', { type: 'button', onclick: () => ecu.action(ACT.TUNE_STOP) });
  const panel = h('section.panel.result', { hidden: true }, title, bars, said, result, h('div.row', yes, no));
  const NAMES = [null, t('نقشه‌برداری دورها', 'Survey of the speeds'), t('تنظیم گاورنر', 'Governor'), t('شناسایی موتور', 'Motor identification'), t('کالیبره‌ی دسته‌ی گاز', 'Throttle calibration')];
  const MOTOR = [t('استارتر', 'starter'), t('پمپ', 'pump'), t('جداکننده', 'separator')];
  const kv = list => h('dl.kv', list.map(([k, v]) => h('div', h('dt', k), h('dd', { dir: 'ltr' }, v))));
  let fuel = null, vib = null, shown = '';
  function onTune() {
    const r = ecu.tune; panel.hidden = !r || r.kind === 0 || (r.state === 0 && !r.points.length);
    if (panel.hidden) return;
    text(title, NAMES[r.kind] + (r.kind === 3 ? ': ' + MOTOR[r.which] : '')); bar.style.width = (r.state === 2 ? 100 : r.progress) + '%'; bars.hidden = r.state === 0;
    text(said, r.state === 3 ? '✕ ' + sentence(r.text) : sentence(r.text)); cls(said, 'bad', r.state === 3);
    yes.hidden = r.state !== 2; text(no, r.state === 1 ? t('قطع آزمون', 'Stop the test') : t('کنار گذاشتن', 'Discard')); no.className = r.state === 1 ? 'danger' : '';
    if (r.kind === 1 && r.points.length) {
      if (shown !== 'survey') {
        const x = { min: 0, max: ecu.value('engine.max_rpm') * 1.05, unit: 'rpm' };
        fuel = new Plot({ height: 220, label: t('سوخت لازم', 'Fuel needed'), x, y: { min: 0, unit: '%', span: 20 } }); vib = new Plot({ height: 220, label: t('لرزش', 'Vibration'), x, y: { min: 0, unit: 'mm/s', span: 5 } });
        put(result, h('div.two', h('figure', h('figcaption', t('سوخت لازم در هر دور', 'Fuel needed at each speed')), fuel.el), h('figure', h('figcaption', t('لرزش در هر دور؛ بازه‌های رنگی ممنوع پیشنهاد می‌شوند', 'Vibration at each speed; the shaded ranges are proposed as avoided')), vib.el))); shown = 'survey';
      }
      fuel.set({ series: [{ name: t('سوخت', 'Fuel'), dots: true, points: r.points.map(p => [p.rpm, p.fuel * 100]) }] }); vib.set({ series: [{ name: t('لرزش', 'Vibration'), dots: true, points: r.points.map(p => [p.rpm, p.shaft]) }], bands: r.bands });
    } else {
      const k = r.kind + '/' + r.state + '/' + r.value.join(); if (shown === k) return; shown = k; const x = r.value;
      put(result, r.kind === 2 && r.state === 2 ? kv([['P', num(+x[0].toFixed(2))], ['I', num(+x[1].toFixed(2)) + ' 1/s'], [t('زمان پاسخ موتور', 'Time constant of the engine'), x[2].toFixed(2) + ' s'], [t('بهره', 'Gain'), x[3].toFixed(2)]])
        : r.kind === 3 && r.state === 2 ? kv([[t('مقاومت', 'Resistance'), num(+(x[0] * 1e3).toFixed(1)) + ' mΩ'], ['Ld', num(+(x[1] * 1e6).toFixed(1)) + ' µH'], ['Lq', num(+(x[2] * 1e6).toFixed(1)) + ' µH'], [t('شار', 'Flux'), num(+(x[3] * 1e3).toFixed(3)) + ' mWb'], [t('اینرسی', 'Inertia'), num(+(x[4] * 1e7).toFixed(2)) + ' g·cm²']])
        : r.kind === 4 ? h('p', { dir: 'ltr' }, `${num(+x[0].toFixed(2))} … ${num(+x[1].toFixed(2))}`) : null);
    }
    if (r.state === 2 && ecu.running) said.append(t('؛ ', '. '), t('برای پذیرفتن، اول موتور را خاموش کنید.', 'Stop the engine to accept it.'));
  }
  const e0 = () => errorText(ecu);
  const list = [
    step(t('الگوی موتور', 'Engine template'), t('نزدیک‌ترین الگو را انتخاب کنید. بعد عددها را با دفترچه‌ی موتور خودتان عوض می‌کنید.', 'Choose the nearest template; then replace its numbers with those of your engine manual.'), () => [null, `${short(ecu.value('engine.idle_rpm') || 0)}–${short(ecu.value('engine.max_rpm') || 0)} rpm`],
      h('div.cards', PRESETS.map(p => h('button.card', { type: 'button', onclick: () => usePreset(ecu, p[0]) }, h('b', pick(p[1])), h('small', pick(p[2])))))),
    step(t('حدود موتور', 'Limits of the engine'), t('این‌ها موتور را حفظ می‌کنند. از دفترچه‌ی موتور وارد کنید.', 'These protect the engine. Take them from its manual.'), () => e0() ? [false, e0()] : [true, t('خطایی ندارد', 'no error')],
      params('engine.idle_rpm', 'engine.max_rpm', 'engine.overspeed_rpm', 'temp.limit_start', 'temp.limit_run', 'temp.trip', 'start.crank_rpm', 'start.starter_cutoff_rpm', 'start.preheat_s', 'engine.has_generator', 'engine.has_separator', 'engine.has_oil_switch', 'engine.thrust_max')),
    step(t('حسگرها', 'Sensors'), t('با موتور خاموش باید همه درست باشند. موتور سرد باید همان دمای هوا را نشان بدهد.', 'All of them must be right with the engine off. A cold engine must show the air temperature.'), () => { const b = s.START_BLOCK; return [5, 6, 9].includes(b) ? [false, pick(BLOCKS[b])] : [true, `${(s.EGT || 0).toFixed(0)} °C`]; },
      h('ul.checks', check(t('دمای خروجی', 'Exhaust temperature'), () => [s.START_BLOCK !== 6 && s.EGT > -40, `${(s.EGT || 0).toFixed(0)} °C`]), check(t('دمای ورودی', 'Inlet temperature'), () => [s.T_INLET > -60 && s.T_INLET < 80 && s.T_INLET !== 0, `${(s.T_INLET || 0).toFixed(1)} °C`]),
        check(t('فشار هوا', 'Air pressure'), () => [s.P_AMBIENT > 45 && s.P_AMBIENT < 110, `${(s.P_AMBIENT || 0).toFixed(1)} kPa  ${(s.ALTITUDE || 0).toFixed(0)} m`]), check(t('حسگر لرزش', 'Vibration sensor'), () => [s.VIB_TOTAL >= 0, `${(s.VIB_TOTAL || 0).toFixed(2)} g`]),
        check(t('باتری', 'Battery'), () => [s.V_BATTERY > ecu.value('start.battery_min_v'), `${(s.V_BATTERY || 0).toFixed(1)} V`]), check(t('دور', 'Speed'), () => [s.START_BLOCK !== 5, `${(s.RPM || 0).toFixed(0)} rpm`]))),
    step(t('منبع فرمان و کالیبره‌ی گاز', 'Commands and throttle'), t('انتخاب کنید چه چیزی موتور را روشن کند. برای RC یا ولوم، کالیبره را بزنید و دسته یا ولوم را چند بار از اول تا آخر ببرید.', 'Choose what may start the engine. For RC or the knob press Calibrate and move it a few times over its whole way.'), () => [null, `${(s.THROTTLE || 0).toFixed(0)} %`],
      params('command.source', 'command.switch', 'command.curve', 'command.timeout_s'), h('div.row', tune(t('کالیبره‌ی دسته', 'Calibrate the stick'), 4, 0, () => off() && ecu.value('command.source') >= 2))),
    step(t('شناسایی موتورها', 'Identify the motors'), t('ECU مقاومت، اندوکتانس، شار و اینرسی هر موتور را اندازه می‌گیرد. اول جفت‌قطب و جریان را وارد کنید. پمپ در این کار می‌چرخد: مسیر سوخت را ببندید یا به ظرف برگردانید.', 'The ECU measures resistance, inductance, flux and inertia. Enter pole pairs and current first. The pump turns meanwhile: lead its fuel back into a can.'), () => [null, 'FOC'],
      params('starter.pole_pairs', 'starter.i_max', 'pump.pole_pairs', 'pump.i_max', 'separator.pole_pairs'), h('div.row', tune(MOTOR[0], 3, 0, off), tune(MOTOR[1], 3, 1, off), tune(MOTOR[2], 3, 2, () => off() && ecu.value('engine.has_separator') > 0))),
    step(t('آزمایش تک‌تک قطعه‌ها', 'Test every part'), t('فقط با موتور خاموش و ساکن. جرقه و شیر بعد از ۳ ثانیه و موتورها بعد از ۱۰ ثانیه خودشان خاموش می‌شوند. شیر و پمپ هیچ‌وقت با هم روشن نمی‌شوند.', 'Only with the engine off and still. Igniter and valve stop after 3 s, motors after 10 s. Valve and pump are never on together.'), () => [null, ''],
      h('div.row', test(t('جرقه', 'Igniter'), 1), test(t('شیر سوخت', 'Fuel valve'), 2), test(t('پمپ', 'Pump'), 3, () => speed.value / 100), test(t('جداکننده', 'Separator'), 4, () => speed.value / 100), h('label', { for: 'testspeed' }, t('سرعت', 'Speed')), speed), h('div.row', h('button', { type: 'button', onclick: () => ecu.command(CMD.CRANK) }, t('چرخش بدون سوخت', 'Crank without fuel')))),
    step(t('تأیید مشخصات', 'Confirm the data'), t('وقتی همه‌ی عددها را بررسی کردید روشن کنید. بدون این، استارت ممکن نیست.', 'Switch on after checking every number. No start without it.'), () => ecu.value('engine.confirmed') > 0 ? [true, t('تأیید شده', 'confirmed')] : [false, t('تأیید نشده', 'not confirmed')], params('engine.confirmed')),
    step(t('اولین استارت', 'First start'), t('در فضای باز، با کپسول آتش‌نشانی و دور از صفحه‌ی توربین. دستتان نزدیک توقف باشد.', 'Outdoors, with a fire extinguisher, away from the plane of the turbine. Keep a hand near STOP.'), () => run() ? [true, pick(PHASES[7])] : [null, pick(PHASES[s.PHASE | 0])], h('div.row', go(t('رفتن به صفحه‌ی موتور', 'Go to the engine page'), 'engine'))),
    step(t('نقشه‌برداری خودکار دورها', 'Automatic survey'), t('ECU خودش از دور آرام تا گاز کامل می‌رود، در هر دور صبر می‌کند و سوخت، دما و لرزش را ثبت می‌کند. نتیجه: جدول سوخت، بازه‌های ممنوع و نقشه‌ی سالم لرزش. این صفحه باید باز بماند.', 'The ECU goes from idle to full throttle by itself, waits at each speed and records fuel, temperature and vibration. Result: fuel table, ranges to avoid and the healthy vibration map. Keep this page open.'), () => ecu.state.baseline ? [true, t('انجام شده', 'done')] : [null, t('انجام نشده', 'not done')],
      params('tune.points', 'tune.top', 'tune.settle_s'), h('div.row', tune(t('شروع نقشه‌برداری', 'Start the survey'), 1, 0, () => run() && ecu.value('command.source') === 0))),
    step(t('تنظیم خودکار گاورنر', 'Automatic governor tuning'), t('ECU سوخت را کمی کم و زیاد می‌کند، پاسخ موتور را اندازه می‌گیرد و ضریب‌ها را حساب می‌کند. دور چند درصد تکان می‌خورد.', 'The ECU changes the fuel a little, measures the answer of the engine and computes the gains. The speed moves by a few percent.'), () => [null, `P ${num(+(ecu.value('governor.kp_speed') || 0).toFixed(2))}  I ${num(+(ecu.value('governor.ki_speed') || 0).toFixed(2))}`],
      params('tune.response_s', 'tune.step'), h('div.row', tune(t('شروع تنظیم', 'Start tuning'), 2, 0, () => run() && ecu.value('command.source') === 0))),
    step(t('برد نو روی میز', 'A new board on the bench'), t('فقط برای برد نو و بدون موتور جت، طبق برنامه‌ی تست (docs/BENCH_TEST.md). هر آزمون با بستن صفحه یا با توقف قطع می‌شود. گیت‌ها: هر سه فاز نصف زمان بالا و نصف زمان پایین.', 'Only for a new board without the engine, following docs/BENCH_TEST.md. Every test ends when the page is closed. Gates: all three phases half high, half low.'), () => [(s.IO_TRIP | 0) ? false : null, (s.IO_TRIP | 0) ? t('حفاظت فعال', 'trip active') : ''],
      h('ul.checks', trip(t('جریان استارتر', 'Starter current'), 1), trip(t('جریان پمپ', 'Pump current'), 2), trip(t('جریان جداکننده', 'Separator current'), 4), trip(t('جریان مبدل', 'Converter current'), 8), trip(t('جریان برعکس مبدل', 'Converter reverse current'), 16), trip(t('تغذیه‌ی ۱۲ ولت گیت', '12 V gate supply'), 32), trip(t('ولتاژ ۱۰۰ یا ۲۸ ولت زیاد', '100 V or 28 V too high'), 64)),
      h('dl.kv', reading(t('سمت ۲۸ ولت', '28 V side'), 'V_BATTERY', 'V', 2), reading(t('سمت ۱۰۰ ولت', '100 V side'), 'V_GENERATOR', 'V', 1), reading(t('جریان مبدل', 'Converter current'), 'I_CONVERTER', 'A', 1), reading(t('دمای مبدل', 'Converter temperature'), 'T_CONVERTER', '°C', 0)),
      h('div.row', h('b', t('گیت‌ها', 'Gates')), MOTOR.map((m, i) => test(m, 7 + i))),
      h('div.row', h('b', t('مبدل', 'Converter')), test(t('۱۰۰ به ۲۸ ولت', '100 V to 28 V'), 5), test(t('باطری به سمت ۱۰۰ ولت', 'Battery to the 100 V side'), 6)),
      params('power.out_i_max', 'power.out_v', 'power.gen_min_v', 'power.rectifier')),
  ];
  const first = list.findIndex((_, i) => i === (ecu.value('engine.confirmed') > 0 ? (run() ? 8 : 7) : 0)); list[Math.max(first, 0)].open = true;
  const onValue = () => rows.forEach(r => r.sync());
  ecu.addEventListener('tune', onTune); ecu.addEventListener('value', onValue); ecu.addEventListener('params', onValue); onTune();
  let was = null;
  return {
    el: h('div.page.wrap', h('h2', t('راه‌اندازی موتور', 'Set up an engine')), h('p.lead', t('از بالا به پایین بروید. نتیجه‌ی هر آزمون خودکار فقط پیشنهاد است و تا نپذیرید اعمال نمی‌شود.', 'Go from top to bottom. The result of each automatic test is only a proposal until you accept it.')), panel, list),
    update() { live.forEach(f => f()); if (was !== ecu.running) { was = ecu.running; onValue(); } yes.disabled = ecu.running; },
    close() { ecu.removeEventListener('tune', onTune); ecu.removeEventListener('value', onValue); ecu.removeEventListener('params', onValue); },
  };
}
