/* All settings, made from what the ECU says about them. */
import { ACT, FLAG } from './link.js';
import { Plot } from './plot.js';
import { GROUPS } from './texts.js';
import { app, ask, cls, control, describe, dialog, groupName, h, num, openFile, pick, put, remember, saveFile, sentence, show, t, text, toast, unit } from './ui.js';

const kept = { group: 'engine', query: '', changed: false };
const MOTORS = ['starter', 'pump', 'separator'];

/* Curves that can be pulled with the finger */
function fuelEditor(ecu) {
  const xs = [0, 1, 2, 3, 4, 5], v = k => ecu.value(k), points = f => xs.map(i => [v('fuel.rpm_' + i), v(`fuel.${f}_` + i) * 100]);
  let edit = null;
  const plot = new Plot({ height: 300, label: t('جدول سوخت', 'Fuel table'), x: { min: 0, max: v('engine.max_rpm') * 1.05, unit: 'rpm' }, y: { min: 0, max: 100, fixed: true, unit: '%' },
    onDrag(s, i, at, end) {
      if (ecu.running) return;
      const f = s ? 'max' : 'min';
      if (!end) { const y = Math.round(Math.min(100, Math.max(0, at[1])) * 2) / 2; edit = { f, i, y }; draw(); } else if (edit) { ecu.set(`fuel.${edit.f}_${edit.i}`, edit.y / 100); edit = null; }
    } });
  const draw = () => {
    const row = (f, name, color) => ({ name, color, dots: true, drag: true, points: points(f).map((p, i) => edit && edit.f === f && edit.i === i ? [p[0], edit.y] : p) });
    plot.set({ series: [row('min', t('کمترین', 'Least'), '--s1'), row('max', t('بیشترین', 'Most'), '--s2')], lines: [{ x: v('engine.idle_rpm'), name: t('آرام', 'idle'), color: '--dim' }, ...(ecu.running ? [{ x: ecu.s.RPM, name: t('الان', 'now'), color: '--s3' }] : [])] });
  };
  return { e: h('figure', h('figcaption', h('span', t('نقطه‌ها را بکشید', 'Pull the points')), h('span.legend', h('span', h('i', { style: 'background:var(--s1)' }), t('کمترین', 'Least')), h('span', h('i', { style: 'background:var(--s2)' }), t('بیشترین', 'Most')))), plot.el), draw };
}
function pumpEditor(ecu) {
  const at = [0, 25, 50, 75, 100]; let edit = null;
  const plot = new Plot({ height: 240, label: t('منحنی پمپ', 'Pump curve'), x: { min: 0, max: 104, unit: t('٪ سوخت', '% fuel') }, y: { min: 0, max: 100, fixed: true, unit: '%' },
    onDrag(s, i, p, end) { if (ecu.running) return; if (!end) { edit = [i, Math.round(Math.min(100, Math.max(0, p[1])))]; draw(); } else if (edit) { ecu.set('pump.curve_' + at[edit[0]], edit[1] / 100); edit = null; } } });
  const draw = () => plot.set({ series: [{ name: t('فرمان پمپ', 'Pump command'), dots: true, drag: true, points: at.map((x, i) => [x, edit && edit[0] === i ? edit[1] : ecu.value('pump.curve_' + x) * 100]) }] });
  return { e: h('figure', h('figcaption', t('منحنی پمپ: برای هر مقدار سوخت، پمپ چند درصد بچرخد', 'Pump curve: speed for each amount of fuel')), plot.el), draw };
}
function throttleCurve(ecu) {
  const plot = new Plot({ height: 200, label: t('شکل گاز', 'Throttle curve'), x: { min: 0, max: 100, unit: '%' }, y: { min: 0, max: 100, fixed: true, unit: '%' } });
  const draw = () => { const c = ecu.value('command.curve'); plot.set({ series: [{ name: t('گاز', 'Throttle'), points: Array.from({ length: 41 }, (_, i) => { const x = i / 40; return [x * 100, 100 * (x + c * x * (1 - x))]; }) }] }); };
  return { e: h('figure', h('figcaption', t('حرکت دسته (افقی) و گاز موتور (عمودی)', 'Stick (across) and throttle (up)')), plot.el), draw };
}
const EXTRA = { fuel: fuelEditor, pump: pumpEditor, command: throttleCurve };

export const errorText = ecu => ecu.state.error ? (ecu.state.motor ? groupName(MOTORS[ecu.state.motor - 1]) + ': ' : '') + sentence(ecu.state.error) : '';

export function exportConfig(ecu) {
  const o = { jetcu: 1, settings: Object.fromEntries(ecu.params.map(p => [p.key, +p.value.toPrecision(7)])) };
  saveFile('jetcu-settings.json', JSON.stringify(o, null, 1));
}
export function importConfig(ecu) {
  openFile('.json,application/json', async s => {
    let o; try { o = JSON.parse(s).settings; if (!o) throw 0; } catch { toast(t('این فایل تنظیمات Jetcu نیست', 'Not a Jetcu settings file'), 1); return; }
    const diff = ecu.params.filter(p => typeof o[p.key] === 'number' && Math.abs(o[p.key] - p.value) > 1e-6 * Math.max(1e-9, Math.abs(p.value)) && p.key !== 'engine.confirmed');
    const unknown = Object.keys(o).filter(k => !ecu.byKey[k]).length;
    const list = h('div.scroll', h('table', h('tbody', diff.map(p => h('tr', h('td', groupName(p.group) + ' · ' + describe(p.key)[0]), h('td', { dir: 'ltr' }, `${show(p)} → ${num(o[p.key] * unit(p)[1])} ${unit(p)[0]}`))))));
    if (!diff.length) { toast(t('همه‌ی مقدارها همین حالا یکی هستند', 'Everything is the same already')); return; }
    if (await dialog(t(`${diff.length} مقدار عوض می‌شود`, `${diff.length} values change`), h('div', list, unknown ? h('p.note', t(`${unknown} مقدار ناشناخته نادیده گرفته می‌شود.`, `${unknown} unknown values are ignored.`)) : null, h('p.note', t('بعد از این، مشخصات موتور باید دوباره تأیید شود.', 'Afterwards the engine data have to be confirmed again.'))), [[t('نه', 'No'), false], [t('اعمال کن', 'Apply'), true, 'main']])) {
      ecu.set('engine.confirmed', 0); for (const p of diff) ecu.set(p.key, o[p.key]);
    }
  });
}
export const PRESETS = [
  [0, ['توربوجت کوچک مدل', 'Small model turbojet'], ['۴۵٬۰۰۰ تا ۱۵۰٬۰۰۰ دور، بدون ژنراتور', '45,000 to 150,000 rpm, no generator']],
  [1, ['PBS TJ100', 'PBS TJ100'], ['ژنراتور، جداکننده‌ی روغن و پروتکل CAN کارخانه. عددها هنوز با یک موتور واقعی تأیید نشده‌اند.', 'Generator, oil separator and the factory CAN protocol. The numbers are not confirmed on a real engine yet.']],
];
export async function usePreset(ecu, i) {
  if (await ask(pick(PRESETS[i][1]), t('مقدارهای موتور، سوخت، استارت و دما با این الگو عوض شود؟ بعد باید آن‌ها را با دفترچه‌ی موتور خودتان مقایسه و تأیید کنید.', 'Replace the engine, fuel, start and temperature values with this template? Compare them with your engine manual and confirm them afterwards.'), t('عوض کن', 'Replace'))) ecu.action(ACT.PRESET, i);
}

export function settingsPage(ecu) {
  const body = h('div.params'), nav = h('nav.groups', { 'aria-label': t('گروه‌ها', 'Groups') }), problem = h('div.alert.inline', { hidden: true });
  let rows = [], extra = null;
  const visible = p => (app.expert || !(p.flags & FLAG.ADVANCED)) && (!kept.changed || Math.abs(p.value - p.std) > 1e-6 * Math.max(1e-9, Math.abs(p.std)));
  const search = h('input', { type: 'search', id: 'search', placeholder: t('جستجو در همه‌ی تنظیمات', 'Search all settings'), 'aria-label': t('جستجو', 'Search'), oninput: () => { kept.query = search.value.trim().toLowerCase(); build(); } });
  search.value = kept.query;
  const flip = (id, label, on, f) => h('label.flip', { for: id }, h('input.switch', { id, type: 'checkbox', role: 'switch', checked: on, onchange: e => f(e.target.checked) }), label);
  function build() {
    const q = kept.query, groups = [...new Set(ecu.params.map(p => p.group))];
    put(nav, groups.map(g => h('button', { type: 'button', 'aria-current': !q && g === kept.group ? 'true' : null, onclick: () => { kept.group = g; kept.query = search.value = ''; build(); body.scrollIntoView({ block: 'nearest' }); } }, groupName(g), h('small', String(ecu.params.filter(p => p.group === g && visible(p)).length)))));
    const list = ecu.params.filter(p => q ? (p.key + ' ' + describe(p.key).join(' ') + ' ' + groupName(p.group)).toLowerCase().includes(q) && (app.expert || !(p.flags & FLAG.ADVANCED)) : p.group === kept.group && visible(p));
    rows = list.map(p => control(ecu, p)); extra = !q && EXTRA[kept.group] ? EXTRA[kept.group](ecu) : null;
    const hidden = q ? 0 : ecu.params.filter(p => p.group === kept.group).length - list.length;
    put(body, h('h3', q ? t(`نتیجه: ${list.length}`, `${list.length} found`) : groupName(kept.group)), !q && h('p.note', pick([GROUPS[kept.group]?.[1], GROUPS[kept.group]?.[3]])), extra?.e,
      !q && MOTORS.includes(kept.group) && h('p.note', t('مقاومت، اندوکتانس، شار و اینرسی را ECU خودش اندازه می‌گیرد: صفحه‌ی راه‌اندازی، «شناسایی موتورها».', 'The ECU measures resistance, inductance, flux and inertia itself: set-up page, "Identify the motors".')),
      q ? list.map((p, i) => [i === 0 || list[i - 1].group !== p.group ? h('h4', groupName(p.group)) : null, rows[i]]) : rows, hidden > 0 && !kept.changed && h('p.note', t(`${hidden} مقدار پیشرفته پنهان است؛ «حالت حرفه‌ای» را روشن کنید.`, `${hidden} advanced values are hidden; switch on "Expert".`)));
    extra?.draw();
  }
  const onValue = () => { rows.forEach(r => r.sync()); extra?.draw(); };
  ecu.addEventListener('value', onValue); ecu.addEventListener('params', onValue);
  const wasRunning = { v: ecu.running }; let n = 0;
  build();
  const defaults = h('button', { type: 'button', onclick: async () => { if (await ask(t('برگشت همه به پیش‌فرض', 'Reset everything'), t('همه‌ی تنظیمات پاک و به مقدار اول برگردد؟ تا وقتی «ذخیره» را نزنید، حافظه‌ی ECU عوض نمی‌شود.', 'Put every setting back to standard? The memory of the ECU does not change until you press Save.'), t('برگردان', 'Reset'), 'danger')) ecu.action(ACT.DEFAULTS); } }, t('پیش‌فرض همه', 'Reset all'));
  return {
    el: h('div.page.wrap', h('h2', t('تنظیمات', 'Settings')), problem,
      h('div.row', search, flip('expert', t('حالت حرفه‌ای', 'Expert'), app.expert, v => { app.expert = v; remember(); build(); }), flip('changed', t('فقط تغییرکرده‌ها', 'Only changed'), kept.changed, v => { kept.changed = v; build(); })),
      h('div.settings', nav, h('div.panel', body)),
      h('div.row', PRESETS.map(p => h('button', { type: 'button', onclick: () => usePreset(ecu, p[0]) }, t('الگوی ', 'Template: ') + pick(p[1]))), h('button', { type: 'button', onclick: () => exportConfig(ecu) }, t('گرفتن فایل', 'Save to a file')), h('button', { type: 'button', onclick: () => importConfig(ecu) }, t('بازکردن فایل', 'Open a file')), defaults)),
    update() {
      const e = errorText(ecu); problem.hidden = !e; text(problem, e ? t('این تنظیمات هنوز فعال نیست: ', 'These settings are not active yet: ') + e : '');
      if (wasRunning.v !== ecu.running) { wasRunning.v = ecu.running; onValue(); }
      if (extra && kept.group === 'fuel' && ecu.running && ++n % 5 === 0) extra.draw();
    },
    close() { ecu.removeEventListener('value', onValue); ecu.removeEventListener('params', onValue); },
  };
}
