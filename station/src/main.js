import { CMD, Ecu, FLAG } from './link.js';
import { FAULTS, PHASES, SENTENCES, UI } from './texts.js';
import { enginePage } from './page_engine.js';
import { chartsPage } from './page_charts.js';
import { vibrationPage } from './page_vibration.js';
import { errorText, settingsPage } from './page_settings.js';
import { setupPage } from './page_setup.js';
import { protocolPage } from './page_protocols.js';
import { eventsPage, stationPage } from './page_other.js';
import { app, cls, describe, h, pick, put, sentence, show, t, text, toast } from './ui.js';

const PAGES = { engine: enginePage, charts: chartsPage, vibration: vibrationPage, tuning: setupPage, settings: settingsPage, protocols: protocolPage, events: eventsPage, station: stationPage };
const ICON = {
  engine: 'M3 7l5 2v6l-5 2zM8 9h9l4-3v12l-4-3H8zM12 9v6M15 9v6', charts: 'M4 4v16h16M7 15l4-5 3 3 5-7', vibration: 'M3 12h3l2-6 4 12 3-9 2 3h4', tuning: 'M5 6h14M5 12h14M5 18h14M9 4v4M15 10v4M8 16v4',
  settings: 'M12 9a3 3 0 100 6 3 3 0 000-6zM12 3v3M12 18v3M3 12h3M18 12h3M5.6 5.6l2.2 2.2M16.2 16.2l2.2 2.2M5.6 18.4l2.2-2.2M16.2 7.8l2.2-2.2', protocols: 'M4 8h13l-3-3M20 16H7l3 3', events: 'M12 3a9 9 0 100 18 9 9 0 000-18zM12 7v5l3 2', station: 'M5 10a10 10 0 0114 0M8 13.5a5.5 5.5 0 018 0M12 17.5v.5',
};
const icon = n => { const s = document.createElementNS('http://www.w3.org/2000/svg', 'svg'), p = document.createElementNS(s.namespaceURI, 'path'); s.setAttribute('viewBox', '0 0 24 24'); s.setAttribute('aria-hidden', 'true'); p.setAttribute('d', ICON[n]); s.append(p); return s; };

export function run(transport, Engine3D) {
  const ecu = new Ecu(), root = document.getElementById('app');
  let page = null, name = '', dirty = true;
  const view = {
    box: h('div.gl'), engine: null, failed: false, sim: {},
    go(n) { if (location.hash.slice(1) !== n) location.hash = n; else open(n); },
    rebuild() { shell(); name = ''; open(location.hash.slice(1)); },
    theme() { const d = document.documentElement; if (app.theme === 'auto') { if (view.given) d.dataset.theme = view.given; else delete d.dataset.theme; } else d.dataset.theme = app.theme; },
    quality() { if (view.engine) { view.engine.renderer.dispose(); view.box.replaceChildren(); view.engine = null; } three(); },
  };
  view.given = document.documentElement.dataset.theme; view.theme();
  function three() {
    try { view.engine = new Engine3D(view.box, { quality: app.quality, still: matchMedia('(prefers-reduced-motion: reduce)').matches }); view.failed = false; } catch (e) { console.warn(e); view.failed = true; }
  }

  /* frame around the pages */
  const link = h('span.link'), phase = h('span.chip.state'), nav = h('nav.main'), main = h('main'), bar = h('div.savebar', { hidden: true });
  const stop = h('button.stop', { type: 'button', onclick: () => halt() });
  function halt() { ecu.throttle = 0; ecu.command(CMD.STOP); const s = document.getElementById('throttle'); if (s && !s.disabled) { s.value = '0'; s.dispatchEvent(new Event('input')); } }
  const saveText = h('span'), save = h('button.main', { type: 'button', onclick: () => ecu.save() });
  bar.append(saveText, save);
  function shell() {
    const d = document.documentElement; d.lang = app.lang; d.dir = app.lang === 'fa' ? 'rtl' : 'ltr';
    text(stop, pick(UI.stop)); text(save, pick(UI.save)); text(saveText, pick(UI.unsaved));
    put(nav, Object.keys(PAGES).map(k => h('a', { href: '#' + k, 'data-k': k }, icon(k), h('span', pick(UI[k])))));
    if (!root.children.length) root.append(h('header', h('strong', { dir: 'ltr' }, 'Jetcu'), link, phase, stop), nav, main, bar);
  }
  function open(n) {
    if (!PAGES[n]) n = 'engine';
    if (n === name) return;
    page?.close?.(); page = null; name = n;
    for (const a of nav.children) { const on = a.dataset.k === n; if (on) a.setAttribute('aria-current', 'page'); else a.removeAttribute('aria-current'); }
    if (!ready() && n !== 'engine' && n !== 'station') put(main, h('div.page.wrap', h('p.lead', ecu.linked ? t('در حال خواندن تنظیمات از ECU…', 'Reading the settings from the ECU…') : transport.full ? t('چهار صفحه‌ی دیگر باز است. یکی را ببندید.', 'Four other pages are open. Close one of them.') : t('منتظر ارتباط با ECU…', 'Waiting for the ECU…')), h('progress', { id: 'loading', max: 1, value: 0 })));
    else { page = PAGES[n](ecu, view); put(main, page.el); if (n === 'engine') view.engine?.resize(); }
    scrollTo(0, 0); dirty = true;
  }
  const ready = () => ecu.paramCount > 0 && Object.keys(ecu.byKey).length === ecu.paramCount && ecu.signals.length === ecu.signalCount;
  let was = false;
  function check() { const r = ready(); if (r && !was) { was = true; const n = name; name = ''; open(n); } else if (!r) { was = false; const p = document.getElementById('loading'); if (p) p.value = Object.keys(ecu.byKey).length / (ecu.paramCount || 1); } }

  for (const n of ['data', 'link', 'state', 'params', 'signals', 'control']) ecu.addEventListener(n, () => { dirty = true; });
  ecu.addEventListener('text', e => toast(sentence(e.detail.text), e.detail.level));
  ecu.addEventListener('ack', e => { const a = e.detail; if (a.result === 1) toast(sentence(a.text), 1); else if (a.what === 0x87) toast(t('در حافظه‌ی ECU ذخیره شد', 'Saved in the ECU')); else if (a.what === 5) toast(t('نتیجه اعمال شد؛ یادتان باشد ذخیره کنید', 'Applied; remember to save')); });
  ecu.addEventListener('value', e => { const { p, result } = e.detail; dirty = true; if (p && result) toast(describe(p.key)[0] + ': ' + (result === 3 ? t('هنگام کار موتور عوض نمی‌شود', 'cannot change while running') : t(`بیرون از محدوده است؛ ${show(p)} ماند`, `is out of range; still ${show(p)}`)), 1); });
  let wasFull = false;
  ecu.addEventListener('control', () => { if (transport.full && !wasFull) toast(t('چهار صفحه‌ی دیگر باز است. یکی را ببندید.', 'Four other pages are open. Close one of them.'), 1); wasFull = !!transport.full; });
  ecu.addEventListener('refused', () => { dirty = true; toast(transport.locked ? t('اول رمز وای‌فای را در صفحه‌ی «ایستگاه» عوض کنید', 'First change the Wi-Fi password on the "Station" page') : t('فرمان دست صفحه‌ی دیگری است؛ در صفحه‌ی «موتور» آن را بگیرید', 'Another page has control; take it on the "Engine" page'), 1); });
  let told = new Set();
  ecu.addEventListener('data', () => { for (const f of ecu.faults) if (!told.has(f) && FAULTS[f] && f !== 44) toast(pick([FAULTS[f][0], FAULTS[f][2]]), f < 40 ? 2 : 1); told = ecu.faults; });

  let drawn = 0;
  function loop(now) {
    requestAnimationFrame(loop);
    if (document.hidden) return;
    if (dirty && now - drawn > 90) {
      dirty = false; drawn = now; check();
      const s = ecu.s, bad = FAULTS[s.FAULT];
      text(link, ecu.online ? (transport.demo ? t('موتور شبیه‌سازی‌شده', 'Simulated engine') : t('وصل', 'Connected')) : transport.full ? t('پر است', 'Full') : t('قطع', 'No link')); link.className = 'link ' + (ecu.online ? 'on' : 'off');
      text(phase, ecu.online ? bad ? '✕ ' + pick([bad[0], bad[2]]) : pick(PHASES[s.PHASE | 0]) : '–'); cls(phase, 'critical', bad); cls(phase, 'live', s.PHASE > 0 && !bad);
      bar.hidden = !ecu.state.unsaved || !ecu.online; save.disabled = ecu.running;
      const e = errorText(ecu); text(saveText, e ? t('هنوز فعال نیست: ', 'Not active yet: ') + e : ecu.running ? t('تغییرات بعد از خاموشی ذخیره می‌شود', 'Changes can be saved after the engine is off') : pick(UI.unsaved));
      if (view.engine) { const f = FAULTS[s.FAULT] || (ecu.faults.has(45) ? FAULTS[45] : null), io = s.IO_OUT | 0; view.engine.set({ rpm: s.RPM || 0, max: ecu.value('engine.max_rpm') || 150000, egt: s.EGT ?? 15, fuel: (s.FUEL || 0) / 100, air: s.T_INLET ?? 15, vib: s.VIB_1X || 0, phase: s.PHASE | 0, valve: !!(io & 1), igniter: !!(io & 2), starter: s.I_STARTER || 0, pump: s.RPM_PUMP || 0, fault: f ? f[4] : '' }); }
      page?.update();
    }
    if (name === 'engine' && view.engine) { view.engine.frame(); page?.frame?.(); }
  }
  addEventListener('hashchange', () => open(location.hash.slice(1)));
  addEventListener('keydown', e => { if (e.key === 'Escape' && !document.querySelector('dialog[open]')) halt(); });
  addEventListener('beforeunload', e => { if (ecu.running && !transport.demo) e.preventDefault(); });
  shell(); three(); ecu.transport = transport; open(location.hash.slice(1)); ecu.attach(transport); requestAnimationFrame(loop);
  return { ecu, view };
}
