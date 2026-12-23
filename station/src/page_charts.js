/* Curves over time, and recording. */
import { Plot } from './plot.js';
import { h, put, saveFile, signalName, t, text } from './ui.js';

const PLOTS = [['RPM', ['SETPOINT']], ['EGT', []], ['FUEL', ['THROTTLE']], ['VIB_1X', []], ['V_BATTERY', []], ['P_AMBIENT', []]];
const kept = { seconds: 120, keys: PLOTS.map(p => p[0]), paused: false };

export function chartsPage(ecu) {
  const grid = h('div.plots'), legend = keys => keys.length > 1 ? h('span.legend', keys.map((k, i) => h('span', h('i', { style: `background:var(--s${i + 1})` }), signalName(k)))) : null;
  let plots = [];
  const time = v => { const a = Math.abs(v); return a >= 60 ? `${v < 0 ? '-' : ''}${Math.floor(a / 60)}:${String(Math.round(a % 60)).padStart(2, '0')}` : String(Math.round(v)); };
  function build() {
    plots = kept.keys.map(key => {
      const extra = PLOTS.find(p => p[0] === key)?.[1] || [], keys = [key, ...extra], sig = ecu.signals.find(x => x?.key === key), un = sig?.unit === 'C' ? '°C' : sig?.unit || '';
      const p = new Plot({ height: 170, label: signalName(key), x: { min: -kept.seconds, max: 0, unit: kept.seconds > 60 ? '' : 's', format: time }, y: { unit: un, span: { RPM: 1000, EGT: 20, FUEL: 5, V_BATTERY: 1, P_AMBIENT: 1 }[key] || 0.5, min: ['RPM', 'EGT', 'FUEL', 'VIB_1X'].includes(key) ? 0 : undefined },
        onHover: (x, off) => { for (const q of plots) if (q.p !== p) { if (off) { q.p.cursor = null; q.p.tip.hidden = true; q.p.draw(); } else q.p.show(x); } } });
      const now = h('b', { dir: 'ltr' });
      return { key, keys, p, now, un, d: sig?.decimals ?? 1, e: h('figure.panel', h('figcaption', h('span', signalName(key)), legend(keys), now), p.el) };
    });
    put(grid, plots.map(p => p.e)); draw(true);
  }
  function draw(force) {
    if (kept.paused && !force) return;
    for (const q of plots) { q.p.set({ series: q.keys.map((k, i) => ({ name: signalName(k), points: ecu.series(k, kept.seconds), color: '--s' + (i + 1) })) }); text(q.now, `${(ecu.s[q.key] ?? 0).toFixed(q.d)} ${q.un}`); }
  }
  const range = h('select', { id: 'range', 'aria-label': t('بازه', 'Range'), onchange: () => { kept.seconds = +range.value; build(); } }, [30, 60, 120, 300, 600].map(x => h('option', { value: String(x), selected: x === kept.seconds }, x < 60 ? t(`${x} ثانیه`, `${x} seconds`) : t(`${x / 60} دقیقه`, `${x / 60} min`))));
  const add = h('select', { id: 'addsignal', 'aria-label': t('سیگنال', 'Signal'), onchange: () => { const k = add.value; if (!k) return; kept.keys = kept.keys.includes(k) ? kept.keys.filter(x => x !== k) : [...kept.keys, k]; options(); build(); } });
  const options = () => put(add, h('option', { value: '' }, t('افزودن یا برداشتن نمودار…', 'Add or remove a curve…')), ecu.signals.filter(x => !/^CMD_|IO_|PHASE|FAULT|START_BLOCK|ERPM/.test(x.key)).map(x => h('option', { value: x.key }, (kept.keys.includes(x.key) ? '✓ ' : '') + signalName(x.key))));
  const pause = h('button', { type: 'button', onclick: () => { kept.paused = !kept.paused; label(); } }), rec = h('button', { type: 'button', onclick: () => {
    if (!ecu.log) ecu.log = []; else { saveFile(`jetcu-${new Date().toISOString().slice(0, 19).replace(/[:T]/g, '-')}.csv`, ecu.csv()); ecu.log = null; } label();
  } });
  const label = () => { text(pause, kept.paused ? t('ادامه', 'Continue') : t('ایست نمودار', 'Pause')); text(rec, ecu.log ? t('پایان ضبط و گرفتن فایل', 'Stop and save the recording') : t('ضبط همه‌ی مقدارها', 'Record all values')); rec.className = ecu.log ? 'main' : ''; };
  const count = h('span.note');
  options(); label(); build();
  let n = 0;
  return { el: h('div.page.wrap', h('h2', t('نمودارها', 'Charts')), h('div.row', range, add, pause, rec, count), grid), update() { if (++n % 3 === 0) draw(); text(count, ecu.log ? t(`${ecu.log.length} سطر ضبط شده`, `${ecu.log.length} rows recorded`) : ''); } };
}
