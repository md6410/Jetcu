/* Vibration: over the speed, over the frequency, and the ranges to avoid. */
import { ACT, GET, spectrum } from './link.js';
import { Plot, short } from './plot.js';
import { ask, control, h, num, put, t, text } from './ui.js';

export const mapData = (ecu, m) => ({
  series: [
    ...(m.base.some(v => v !== null) ? [{ name: t('سالم', 'Healthy'), points: m.base.map((v, i) => [(i + 0.5) * m.top / m.bins, v]), color: '--s2', dash: true }] : []),
    { name: t('اندازه‌گیری‌شده', 'Measured'), points: m.map.map((v, i) => [(i + 0.5) * m.top / m.bins, v]), color: '--s1' }],
  bands: [0, 1, 2, 3].map(i => ({ low: ecu.value('avoid.low_' + i), high: ecu.value('avoid.high_' + i), name: String(i + 1) })).filter(b => b.high > 0),
});

export function vibrationPage(ecu) {
  const max = ecu.value('engine.max_rpm') || 1;
  const map = new Plot({ height: 270, label: t('لرزش در هر دور', 'Vibration over speed'), x: { min: 0, max: max * 1.05, unit: 'rpm' }, y: { min: 0, unit: 'mm/s', span: 5 } });
  const spec = new Plot({ height: 230, label: t('طیف لرزش', 'Spectrum'), x: { min: 0, max: 4000, unit: 'Hz' }, y: { min: 0, unit: 'g', span: 0.5 } });
  const state = h('div.verdict'), avoid = h('div'), found = h('div'), learn = h('button', { type: 'button', onclick: () => ecu.action(ACT.LEARN, ecu.state.learning ? 0 : 1) });
  const onMap = e => { map.set(mapData(ecu, e.detail)); foundBands(e.detail.bands); };
  const onScope = e => { spec.set({ series: [{ name: t('شدت', 'Strength'), points: spectrum(e.detail), color: '--s1' }] }); };
  function foundBands(list) {
    put(found, list.length ? [h('h3', t('دورهایی که لرزش در آن‌ها زیاد می‌شود', 'Speeds with resonance')), h('table', h('thead', h('tr', [t('از', 'From'), t('تا', 'To'), t('لرزش', 'Vibration'), ''].map(x => h('th', x)))), h('tbody', list.map(b => h('tr', h('td', { dir: 'ltr' }, short(b.low)), h('td', { dir: 'ltr' }, short(b.high)), h('td', { dir: 'ltr' }, num(+b.peak.toFixed(1)) + ' mm/s'), h('td', h('button.small', { type: 'button', disabled: ecu.running, onclick: () => use(b) }, t('ممنوع شود', 'Avoid')))))))] : h('p.note', t('هنوز قله‌ی مشخصی پیدا نشده است.', 'No clear peak found yet.')));
  }
  function use(b) {
    const i = [0, 1, 2, 3].find(k => !(ecu.value('avoid.high_' + k) > 0) || (ecu.value('avoid.low_' + k) < b.high && ecu.value('avoid.high_' + k) > b.low));
    if (i === undefined) return;
    ecu.set('avoid.high_' + i, b.high); ecu.set('avoid.low_' + i, b.low); setTimeout(() => ecu.get(GET.MAP), 300);
  }
  const rows = ['avoid', 'vibration'].flatMap(g => ecu.params.filter(p => p.group === g)).map(p => control(ecu, p));
  put(avoid, rows);
  const onValue = () => rows.forEach(r => r.sync());
  for (const [n, f] of [['map', onMap], ['scope', onScope], ['value', onValue]]) ecu.addEventListener(n, f);
  let k = 0; ecu.get(GET.MAP);
  const btn = (label, a, q, kind) => h('button', { type: 'button', onclick: async () => { if (await ask(label, q, label, kind)) { ecu.action(a); ecu.get(GET.MAP); } } }, label);
  const steps = h('p.note', t('موتور سالم را از دور آرام تا کامل آهسته بالا ببرید (یا «نقشه‌برداری» را در صفحه‌ی راه‌اندازی بزنید)، بعد «این حالت سالم است» را بزنید. از آن به بعد ECU هر لرزش را با همان دور در حالت سالم مقایسه می‌کند.', 'Take a healthy engine slowly from idle to full speed (or run the survey on the set-up page), then press "This is healthy". From then on the ECU compares every vibration with the healthy one at the same speed.'));
  return {
    el: h('div.page.wrap', h('h2', t('لرزش', 'Vibration')), state, h('figure.panel', h('figcaption', h('span', t('لرزش محور در هر دور', 'Shaft vibration over speed')), h('span.legend', h('span', h('i', { style: 'background:var(--s1)' }), t('اندازه‌گیری‌شده', 'Measured')), h('span', h('i', { style: 'background:var(--s2)' }), t('سالم', 'Healthy')), h('span', h('i.band'), t('بازه‌ی ممنوع', 'Avoided')))), map.el,
      h('div.row', learn, btn(t('این حالت سالم است', 'This is healthy'), ACT.BASELINE, t('نقشه‌ی فعلی به‌عنوان حالت سالم ذخیره شود؟ فقط برای موتوری که مطمئنید سالم است.', 'Keep the present map as the healthy state? Only for an engine that is surely healthy.')), btn(t('پاک‌کردن نقشه', 'Clear the map'), ACT.CLEAR_MAP, t('نقشه‌ی اندازه‌گیری‌شده پاک شود؟ حالت سالم باقی می‌ماند.', 'Clear the measured map? The healthy one stays.'), 'danger')), steps),
    h('div.two', h('figure.panel', h('figcaption', h('span', t('طیف لرزش همین لحظه', 'Spectrum now'))), spec.el, h('p.note', t('خط ۱ یعنی دور محور (نابالانسی)، ½ ساییدن یا لقی، ۲ ناهم‌محوری. صدای پراکنده در فرکانس بالا از بلبرینگ است.', 'Line 1 is the shaft speed (imbalance), ½ is rubbing or looseness, 2 is misalignment. Scattered high frequencies come from the bearings.'))), h('div.panel', found)),
    h('div.panel', h('h3', t('بازه‌های ممنوع و حدها', 'Ranges to avoid and limits')), avoid)),
    update() {
      if (++k % 20 === 0) ecu.get(GET.MAP);
      if (k % 6 === 1) ecu.get(GET.SCOPE);
      const f = ecu.s.RPM / 60; spec.lines = f > 5 ? [[0.5, '½'], [1, '1'], [2, '2']].map(([m, name]) => ({ x: f * m, name, color: '--dim' })).filter(l => l.x < 4000) : [];
      map.lines = f > 5 ? [{ x: ecu.s.RPM, name: t('الان', 'now'), color: '--dim' }] : [];
      if (k % 3 === 0) map.draw();
      const bad = ecu.faults.has(33), warn = ecu.faults.has(45);
      state.className = 'verdict ' + (bad ? 'critical' : warn ? 'warning' : 'good');
      text(state, bad ? t('✕ لرزش خطرناک؛ موتور را بررسی کنید', '✕ Dangerous vibration; check the engine') : warn ? t('⚠ لرزش بیشتر از حالت سالم است', '⚠ More vibration than when healthy') : !ecu.state.baseline ? t('حالت سالم هنوز ثبت نشده؛ فعلاً فقط حدهای ثابت بررسی می‌شود', 'The healthy state is not recorded yet; only the fixed limits are checked') : ecu.running ? t('✓ لرزش عادی است', '✓ Vibration is normal') : t('✓ حالت سالم ثبت شده است', '✓ The healthy state is recorded'));
      text(learn, ecu.state.learning ? t('پایان ثبت نقشه', 'Stop mapping') : t('ثبت نقشه هنگام کار', 'Map while running')); learn.className = ecu.state.learning ? 'main' : '';
    },
    close() { for (const [n, f] of [['map', onMap], ['scope', onScope], ['value', onValue]]) ecu.removeEventListener(n, f); },
  };
}
