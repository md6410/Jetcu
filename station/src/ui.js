/* Small helpers shared by all pages. */
import { GROUPS, PARAMS, SENTENCES, SIGNALS } from './texts.js';
import { FLAG, TYPE } from './link.js';

export const app = { lang: 'fa', theme: 'auto', expert: false, quality: 'auto', units: {} };
const store = 'jetcu-station';
try { Object.assign(app, JSON.parse(localStorage.getItem(store) || '{}')); } catch { /* private window */ }
export function remember() { try { const { lang, theme, expert, quality, labels } = app; localStorage.setItem(store, JSON.stringify({ lang, theme, expert, quality, labels })); } catch { /* same */ } }

export const t = (fa, en) => app.lang === 'fa' ? fa : en;
export const pick = a => a ? a[app.lang === 'fa' ? 0 : 1] : '';
export const sentence = s => {
  if (app.lang !== 'fa') return s;
  const m = /^(starter|pump|separator) off: (.*)$/.exec(s);          /* a motor and its fault */
  return m ? `${SENTENCES[m[1]]} خاموش شد: ${SENTENCES[m[2]] || m[2]}` : SENTENCES[s] || s;
};

/* h('div.name', { onclick, ... }, children) */
export function h(tag, attrs, ...kids) {
  const [name, ...cls] = tag.split('.'), e = document.createElement(name || 'div');
  if (cls.length) e.className = cls.join(' ');
  if (attrs && (typeof attrs !== 'object' || attrs instanceof Node || Array.isArray(attrs))) { kids.unshift(attrs); attrs = null; }
  for (const [k, v] of Object.entries(attrs || {})) {
    if (v === undefined || v === null || v === false) continue;
    if (k.startsWith('on')) e.addEventListener(k.slice(2), v); else if (k in e && k !== 'list' && typeof v !== 'string') e[k] = v; else e.setAttribute(k, v === true ? '' : v);
  }
  e.append(...kids.flat(9).filter(x => x !== null && x !== undefined && x !== false));
  return e;
}
export const put = (e, ...kids) => { e.replaceChildren(...kids.flat(9).filter(x => x !== null && x !== undefined && x !== false)); return e; };
/* Only touches the page when something changed */
export const text = (e, s) => { s = String(s); if (e.textContent !== s) e.textContent = s; };
export const cls = (e, c, on) => { if (e.classList.contains(c) !== !!on) e.classList.toggle(c, !!on); };

/* Values as a person reads them */
const UNIT = { H: ['µH', 1e6], Vs: ['mWb', 1e3], kgm2: ['g·cm²', 1e7], 1: ['%', 100], C: ['°C', 1], x: ['×', 1], us: ['µs', 1], kPa: ['kPa', 1], ohm: ['Ω', 1], deg: ['°', 1] };
export function unit(p) {
  if (p.unit === 'ohm' && /\.r$/.test(p.key)) return ['mΩ', 1000];
  return UNIT[p.unit] || [p.unit, 1];
}
export const num = v => { if (!Number.isFinite(v)) return '–'; const a = Math.abs(v); return String(+v.toPrecision(a >= 1e5 ? 6 : 5)); };
export const show = p => p.type === TYPE.BOOL ? (p.value > 0.5 ? t('روشن', 'on') : t('خاموش', 'off')) : num(p.value * unit(p)[1]);

export function describe(key) {
  const n = key.match(/_(\d+)$/)?.[1], m = key.replace(/^(starter|pump|separator)\./, 'motor.');
  const a = PARAMS[key] || PARAMS[m] || PARAMS[key.replace(/_\d+$/, '_#')];
  if (!a) return [key, ''];
  const k = n === undefined ? '' : key.startsWith('pump.curve') ? n : String(+n + 1);
  return (app.lang === 'fa' ? a.slice(0, 2) : a.slice(2)).map(s => s.replace('#', k));
}
export const groupName = g => pick([GROUPS[g]?.[0] || g, GROUPS[g]?.[2] || g]);
export const signalName = k => pick(SIGNALS[k]) || k;

/* Dialogs of the page itself: confirm() is refused in some frames */
export function dialog(title, body, buttons) {
  return new Promise(done => {
    const d = h('dialog', h('h3', title), body, h('div.row.end', buttons.map(([label, value, kind], i) => h('button' + (kind ? '.' + kind : ''), { onclick: () => { d.close(); done(value); }, autofocus: i === buttons.length - 1 }, label))));
    d.addEventListener('cancel', () => done(null)); d.addEventListener('close', () => d.remove());
    document.body.append(d); d.showModal();
  });
}
export const ask = (title, body, yes, kind = 'main') => dialog(title, h('p', body), [[t('نه', 'No'), false], [yes, true, kind]]);

const toasts = h('div.toasts', { role: 'status' });
export function toast(s, level = 0) {
  if (!toasts.isConnected) document.body.append(toasts);
  const e = h('div.toast.l' + level, s); toasts.append(e);
  while (toasts.children.length > 4) toasts.firstChild.remove();
  setTimeout(() => e.remove(), level ? 7000 : 3500);
}

/* Files: a download, or a text to copy where downloads are not allowed */
export function saveFile(name, content) {
  if (window.self === window.top) {
    const a = h('a', { href: URL.createObjectURL(new Blob([content], { type: 'text/plain' })), download: name });
    a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 5000);
    return;
  }
  const area = h('textarea', { readOnly: true, rows: 10, dir: 'ltr', 'aria-label': name }); area.value = content;
  dialog(name, area, [[t('بستن', 'Close'), 0], [t('کپی', 'Copy'), 1, 'main']]).then(v => { if (v) navigator.clipboard?.writeText(content).then(() => toast(t('کپی شد', 'Copied')), () => toast(t('کپی نشد', 'Could not copy'), 1)); });
}
export function openFile(accept, then) {
  const i = h('input', { type: 'file', accept }); i.addEventListener('change', async () => { if (i.files[0]) then(await i.files[0].text()); }); i.click();
}

/* Has to be held, so that a slip of the finger does nothing */
export function holdButton(label, kind, action, ms = 900) {
  let timer = 0, since = 0;
  const b = h('button.hold' + kind, { type: 'button', title: t('نگه دارید', 'Hold') }, h('span', label));
  const end = () => { clearTimeout(timer); timer = 0; b.classList.remove('held'); };
  const done = () => { end(); action(); };
  /* a slow phone may handle the release before the timer: the time of the events counts */
  const release = e => { if (timer && e.timeStamp - since >= ms) done(); else end(); };
  const begin = e => { if (b.disabled || timer) return; e.preventDefault(); b.classList.add('held'); since = e.timeStamp; timer = setTimeout(done, ms); };
  b.style.setProperty('--ms', ms + 'ms');
  b.addEventListener('pointerdown', e => { b.setPointerCapture(e.pointerId); begin(e); });
  b.addEventListener('pointerup', release); for (const n of ['pointercancel', 'blur']) b.addEventListener(n, end);
  b.addEventListener('keydown', e => { if ((e.key === 'Enter' || e.key === ' ') && !e.repeat) begin(e); });
  b.addEventListener('keyup', release); b.addEventListener('contextmenu', e => e.preventDefault());
  return b;
}

/* The control for one setting. ecu.set() asks; the answer updates the page. */
export function control(ecu, p, { bare = false } = {}) {
  const [name, help] = describe(p.key), [u, k] = unit(p), id = 'p-' + p.key.replace('.', '-');
  let input;
  const change = async v => {
    if (!Number.isFinite(v)) { sync(); return; }
    if (v !== p.value && p.flags & FLAG.DANGER && !await ask(name, help || t('این مقدار روی ایمنی موتور اثر دارد. تغییر کند؟', 'This value matters for the safety of the engine. Change it?'), t('تغییر بده', 'Change'))) { sync(); return; }
    ecu.set(p.key, v);
  };
  if (p.type === TYPE.BOOL) input = h('input.switch', { type: 'checkbox', role: 'switch', id, onchange: () => change(input.checked ? 1 : 0) });
  else if (p.type === TYPE.CHOICE) input = h('select', { id, onchange: () => change(+input.value) }, p.choices.map((c, i) => h('option', { value: String(i) }, choice(c))));
  else input = h('input', { id, type: 'text', inputmode: 'decimal', dir: 'ltr', autocomplete: 'off', onchange: () => change(+input.value.replace(/[۰-۹]/g, d => '۰۱۲۳۴۵۶۷۸۹'.indexOf(d)).replace(/[٫,]/g, '.') / k), onkeydown: e => { if (e.key === 'Enter') input.blur(); } });
  const reset = h('button.quiet.small', { type: 'button', onclick: () => change(p.std), title: t('برگشت به پیش‌فرض', 'Back to standard') }, '↺');
  const row = h('div.param', { 'data-key': p.key }, !bare && h('div.what', h('label', { for: id }, name), help && h('small', help)), h('div.field', input, u && h('span.unit', { dir: 'ltr' }, u), reset),
    !bare && p.type < 2 && h('small.limits', { dir: 'ltr' }, `${num(p.min * k)} … ${num(p.max * k)}`));
  if (bare) input.setAttribute('aria-label', name);
  function sync() {
    if (p.type === TYPE.BOOL) input.checked = p.value > 0.5; else if (p.type === TYPE.CHOICE) input.value = String(p.value); else if (document.activeElement !== input) input.value = num(p.value * k);
    const same = Math.abs(p.value - p.std) <= 1e-6 * Math.max(1e-9, Math.abs(p.std));
    reset.style.visibility = same ? 'hidden' : ''; cls(row, 'changed', !same);
    input.disabled = reset.disabled = !!(p.flags & FLAG.STOPPED) && ecu.running || !ecu.online;
  }
  row.sync = sync; row.param = p; sync();
  return row;
}
const CHOICE = {
  Ignore: 'کاری نکن', Warn: 'فقط هشدار', 'Go to idle': 'برود به دور آرام', 'Stop the engine': 'موتور خاموش شود', 'Six-step (ESC)': 'شش‌پله‌ای (ESC)', 'FOC, ESC if it fails': 'FOC و اگر مشکل خورد ESC',
  Automatic: 'خودکار', Continuous: 'پیوسته', Clamped: 'کم‌کلید', 'Not used': 'استفاده نمی‌شود', 'Opening stops': 'باز شدن: خاموش', 'Closing starts, opening stops': 'بسته شدن: روشن، باز شدن: خاموش', 'Web station': 'ایستگاه وب', 'CAN or serial': 'CAN یا سریال', 'RC signal': 'سیگنال RC', 'Analog input': 'ورودی ولتاژ',
  Off: 'خاموش', 'Own protocol': 'پروتکل خودم',
};
export const choice = c => app.lang === 'fa' ? CHOICE[c] || c : c;
