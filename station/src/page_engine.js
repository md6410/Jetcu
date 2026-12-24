/* The engine: 3D picture, control, all values. */
import { ACT, CMD } from './link.js';
import { BLOCKS, FAULTS, PHASES } from './texts.js';
import { app, ask, cls, h, holdButton, num, pick, put, remember, signalName, t, text, toast } from './ui.js';
import { HEAT } from './engine3d.js';

const deg = v => Number.isFinite(v) ? v.toFixed(0) : '–';

export function enginePage(ecu, view) {
  const s = ecu.s, v = k => ecu.value(k) ?? 0;
  /* figures on the picture */
  const big = (name, unitText) => { const n = h('b', { dir: 'ltr' }, '–'), bar = h('i'), mark = h('u'), e = h('div.big', h('span', name), h('div', { dir: 'ltr' }, n, h('small', unitText)), h('div.meter', bar, mark)); return { e, n, bar, mark }; };
  const rpm = big(t('دور', 'Speed'), 'rpm'), egt = big(t('دمای خروجی', 'Exhaust'), '°C');
  const alert = h('div.alert', { role: 'alert', hidden: true });
  const LABELS = [
    ['inlet', [-2.75, 1.25, 0.2], t('هوای ورودی', 'Inlet air'), () => `${deg(s.T_INLET)} °C  ${num(+(s.P_AMBIENT || 0).toFixed(1))} kPa`],
    ['comb', [0.15, 1.75, 0], t('سوخت', 'Fuel'), () => `${(s.FUEL || 0).toFixed(1)} %  ${deg(s.FUEL_FLOW)} ml/min`],
    ['bear', [0.95, -1.75, 0.2], t('لرزش محور', 'Shaft vibration'), () => `${(s.VIB_1X || 0).toFixed(1)} mm/s`],
    ['pump', [-1.75, -2.2, 0.2], t('پمپ', 'Pump'), () => `${deg(s.RPM_PUMP)} rpm  ${(s.I_PUMP || 0).toFixed(1)} A`],
    ['out', [3.0, -1.0, 0], t('رانش تقریبی', 'Thrust, estimate'), () => v('engine.thrust_max') ? `${deg(s.THRUST)} N` : '–'],
  ].map(([id, at, name, get]) => { const b = h('b', { dir: 'ltr' }); return { id, at, get, b, e: h('div.tag', h('span', name), b) }; });
  const tags = h('div.tags', LABELS.map(l => l.e));
  const toggle = (label, on, action) => { const b = h('button.chip', { type: 'button', 'aria-pressed': String(on), onclick: () => { const x = b.getAttribute('aria-pressed') !== 'true'; b.setAttribute('aria-pressed', String(x)); action(x); } }, label); return b; };
  const scale = h('div.scale', { hidden: view.engine?.view !== 'heat', dir: 'ltr' }, h('i', { style: `background:linear-gradient(90deg,${HEAT.map(([c, x]) => `#${x.toString(16).padStart(6, '0')} ${c / 9.5}%`)})` }), h('span', '0'), h('span', '475'), h('span', '950 °C'));
  const tools = h('div.tools',
    toggle(t('نمای دما', 'Temperatures'), view.engine?.view === 'heat', x => { view.engine?.setView(x ? 'heat' : 'real'); scale.hidden = !x; }),
    toggle(t('باز شده', 'Exploded'), !!view.engine?.explodeTo, x => view.engine?.setExplode(x)),
    toggle(t('برچسب‌ها', 'Labels'), app.labels !== false, x => { app.labels = x; remember(); tags.hidden = !x; }),
    h('button.chip', { type: 'button', onclick: () => view.engine?.reset() }, t('نمای اول', 'Reset view')));
  tags.hidden = app.labels === false;
  const steps = h('ol.steps', [1, 2, 4, 5, 6, 7].map(i => h('li', { 'data-i': i }, pick(PHASES[i]))));
  const stage = h('section.stage', { 'aria-label': t('تصویر موتور', 'Picture of the engine') }, view.box, tags, h('div.figures', rpm.e, egt.e), h('div.corner', alert), tools, scale, steps);
  if (view.failed) stage.append(h('p.nogl', t('این مرورگر تصویر سه‌بعدی را نشان نمی‌دهد؛ بقیه‌ی ایستگاه کار می‌کند.', 'This browser cannot show the 3D picture; everything else works.')));

  /* control */
  const out = h('output', { dir: 'ltr' }, '0 %');
  let had = true;
  const slider = h('input.throttle', { type: 'range', min: '0', max: '100', step: '0.5', id: 'throttle', 'aria-label': t('گاز', 'Throttle'), oninput: () => { ecu.throttle = slider.value / 100; paint(); } });
  slider.value = String(ecu.throttle * 100);
  const paint = () => { text(out, slider.value + ' %'); slider.style.setProperty('--v', slider.value + '%'); };
  paint();
  const start = holdButton(t('استارت', 'Start'), '.go', () => { ecu.throttle = 0; slider.value = '0'; paint(); ecu.command(CMD.START); });
  const cool = h('button', { type: 'button', onclick: () => ecu.command(CMD.COOL) }, t('خنک‌کاری', 'Cool'));
  const crank = h('button', { type: 'button', onclick: () => ecu.command(CMD.CRANK) }, t('چرخش بدون سوخت', 'Crank without fuel'));
  const why = h('p.why'), source = h('p.note');
  const take = h('button.main', { type: 'button', hidden: true, onclick: () => ecu.transport.takeControl?.() }, t('گرفتن فرمان', 'Take control'));
  const box = h('section.panel.control', h('div.buttons', start, cool, crank, take), h('div.gas', h('label', { for: 'throttle' }, t('گاز', 'Throttle')), slider, out), why, source);

  /* all values */
  const GROUPS = [
    [t('سوخت', 'Fuel'), ['FUEL', 'FUEL_FLOW', 'FUEL_USED', 'P_FUEL', 'RPM_PUMP', 'V_PUMP', 'I_PUMP']],
    [t('برق', 'Power'), ['V_BATTERY', 'V_GENERATOR', 'I_CONVERTER', 'I_SUPPLY', 'RPM_STARTER', 'I_STARTER', 'RPM_SEPARATOR', 'I_SEPARATOR']],
    [t('هوا', 'Air'), ['P_AMBIENT', 'T_INLET', 'ALTITUDE', 'AIR_FACTOR', 'THRUST']],
    [t('دمای برد', 'Electronics'), ['T_BOARD', 'T_STARTER', 'T_PUMP', 'T_CONVERTER']],
    [t('لرزش', 'Vibration'), ['VIB_1X', 'VIB_2X', 'VIB_HALF', 'VIB_HIGH', 'VIB_TOTAL', 'VIB_CONDITION']],
    [t('کارکرد', 'Use'), ['SETPOINT', 'RUN_SECONDS', 'TOTAL_HOURS', 'STARTS']],
  ];
  const cells = [];
  const values = h('section.values', GROUPS.map(([name, keys]) => h('div.panel', h('h3', name), h('dl', keys.map(k => { const d = h('dd', { dir: 'ltr' }, '–'); cells.push([k, d]); return h('div', h('dt', signalName(k)), d); })))));

  /* the simulated engine can be broken */
  let demo = null;
  if (ecu.transport?.demo) {
    const range = (name, what, min, max, at, step, unitText, f = x => x) => { const o = h('output', { dir: 'ltr' }), i = h('input', { type: 'range', min: String(min), max: String(max), step: String(step), 'aria-label': name, oninput: () => { text(o, `${i.value} ${unitText}`); view.sim[what] = +i.value; ecu.transport.change(what, f(+i.value)); } }); i.value = String(view.sim[what] ?? at); text(o, `${i.value} ${unitText}`); return h('label.sim', h('span', name), i, o); };
    const flip = (name, what) => { const i = h('input.switch', { type: 'checkbox', role: 'switch', checked: !!view.sim[what], onchange: () => { view.sim[what] = i.checked; ecu.transport.change(what, i.checked ? 1 : 0); } }); return h('label.sim', h('span', name), i); };
    demo = h('section.panel.demo', h('h3', t('موتور شبیه‌سازی‌شده: خرابش کنید', 'Simulated engine: break it')),
      h('p.note', t('برنامه‌ی ECU در همین صفحه اجرا می‌شود و موتور، یک مدل ساده است. این‌ها را عوض کنید تا ببینید ECU چه می‌کند.', 'The ECU program runs in this page; the engine is a simple model. Change these and watch what the ECU does.')),
      h('div.sims', range(t('نابالانسی پره‌ها', 'Imbalance'), 0, 1, 20, 1, 0.5, '×'), range(t('ساییدن پره به بدنه', 'Blade rub'), 1, 0, 8, 0, 0.5, 'g'), range(t('خرابی بلبرینگ', 'Bearing damage'), 2, 0.15, 6, 0.15, 0.05, 'g'),
        range(t('فشار هوا', 'Air pressure'), 3, 50, 105, 101, 1, 'kPa', x => x * 1000), range(t('دمای هوا', 'Air temperature'), 4, -30, 50, 15, 1, '°C'), range(t('بار اضافی روی محور', 'Extra load'), 11, 0, 0.4, 0, 0.02, ''),
        flip(t('شعله نگیرد', 'Does not light'), 5), flip(t('شعله خاموش شود', 'Flame goes out'), 6), flip(t('قطع سیم دور', 'Speed wire cut'), 7), flip(t('قطع ترموکوپل', 'Thermocouple cut'), 8), flip(t('استارتر خراب', 'Starter dead'), 9), flip(t('پمپ خراب', 'Pump dead'), 10)));
  }

  const page = h('div.page.enginepage', stage, h('div.wrap', box, demo, values));

  function update() {
    const max = v('engine.max_rpm') || 1, running = s.PHASE > 0, f = FAULTS[s.FAULT], warn = [45, 46, 43].find(x => ecu.faults.has(x) && (x !== 43 || running));
    text(rpm.n, Math.round(s.RPM || 0).toLocaleString('en-US')); text(egt.n, deg(s.EGT));
    rpm.bar.style.width = Math.min(100, 100 * (s.RPM || 0) / (v('engine.overspeed_rpm') || max)) + '%';
    rpm.mark.style.insetInlineStart = 100 * (s.SETPOINT || 0) / (v('engine.overspeed_rpm') || max) + '%'; rpm.mark.hidden = !s.SETPOINT;
    egt.bar.style.width = Math.min(100, 100 * (s.EGT || 0) / (v('temp.trip') || 1000)) + '%'; egt.mark.style.insetInlineStart = 100 * v('temp.limit_run') / (v('temp.trip') || 1000) + '%';
    cls(rpm.bar, 'hot', s.RPM > max * 1.01); cls(egt.bar, 'hot', s.EGT > v('temp.limit_run'));
    const w = f || (warn ? FAULTS[warn] : null);
    alert.hidden = !w; cls(alert, 'warn', !f);
    if (w) { const key = (f ? 'f' : 'w') + (f ? s.FAULT : warn) + app.lang; if (alert.dataset.k !== key) { alert.dataset.k = key; put(alert, h('b', pick([w[0], w[2]])), h('span', pick([w[1], w[3]]))); } }
    steps.hidden = !(s.PHASE >= 1 && s.PHASE <= 6);
    for (const li of steps.children) { const i = +li.dataset.i, now = s.PHASE === 3 ? 4 : s.PHASE; cls(li, 'done', i < now); cls(li, 'now', i === now); }
    for (const [k, d] of cells) { const m = ecu.signals.find(x => x.key === k); if (m) text(d, `${(s[k] ?? 0).toFixed(m.decimals)} ${m.unit === 'C' ? '°C' : m.unit}`); }
    const src = v('command.source'), here = src === 0 || src === 3, ctl = ecu.transport?.control !== false;
    start.disabled = !ecu.online || running || !here || !ctl; cool.disabled = crank.disabled = !ecu.online || (running && s.PHASE !== 8) || !here || !ctl;
    slider.disabled = !ecu.online || src !== 0 || !ctl; take.hidden = ctl || ecu.transport.locked || !ecu.linked;
    if (!ctl || !had) { slider.value = ctl ? (ecu.throttle * 100).toFixed(1) : (s.THROTTLE || 0).toFixed(1); paint(); }
    had = ctl;
    const e = ecu.state.error, b = s.START_BLOCK | 0;
    text(why, !ecu.online || !ctl ? '' : running ? '' : e ? t('استارت ممکن نیست: تنظیمات خطا دارد', 'Cannot start: the settings contain an error') : b ? t('مانع استارت: ', 'Cannot start: ') + pick(BLOCKS[b]) : t('آماده. برای استارت دکمه را یک ثانیه نگه دارید. کلید Esc موتور را خاموش می‌کند.', 'Ready. Hold the button for a second to start. The Esc key stops the engine.'));
    cls(why, 'bad', !running && ecu.online && (e || b));
    text(source, !ctl && !ecu.linked ? '' : !ctl && ecu.transport.locked ? t('فرمان‌دادن بسته است تا رمز کارخانه‌ی وای‌فای در صفحه‌ی «ایستگاه» عوض شود. توقف کار می‌کند.', 'Commands stay locked until the factory Wi-Fi password is changed on the "Station" page. STOP works.') : !ctl ? t('فرمان دست صفحه‌ی دیگری است. توقف از همین‌جا هم کار می‌کند.', 'Another page has control. STOP works from here too.') : src === 0 ? '' : t('فرمان از جای دیگری می‌آید (تنظیمات، «منبع فرمان»). توقف از همین‌جا هم کار می‌کند.', 'Commands come from another source (settings, "Command source"). STOP works from here too.'));
    source.hidden = !source.textContent;
  }
  function frame() {
    if (tags.hidden || !view.engine) return;
    const W = view.box.clientWidth, H = view.box.clientHeight, gone = view.engine.explode > 0.05;
    for (const l of LABELS) { l.e.hidden = gone || (l.id === 'pump' && !steps.hidden); if (l.e.hidden) continue; text(l.b, l.get()); const [x, y] = view.engine.place(...l.at), w = l.e.offsetWidth, hh = l.e.offsetHeight; l.e.style.transform = `translate(${Math.min(Math.max(x - w / 2, 8), W - w - 8)}px,${Math.min(Math.max(y - hh / 2, 8), H - hh - 62)}px)`; }
  }
  return { el: page, update, frame };
}
