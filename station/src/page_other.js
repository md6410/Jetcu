/* Events, and the station itself. */
import { FAULTS, PHASES } from './texts.js';
import { app, cls, h, pick, put, remember, t, text, toast } from './ui.js';

const clock = s => `${Math.floor(s / 3600)}:${String(Math.floor(s / 60) % 60).padStart(2, '0')}:${String(s % 60).padStart(2, '0')}`;
export function eventsPage(ecu) {
  const body = h('tbody'), empty = h('p.note', t('هنوز چیزی ثبت نشده است.', 'Nothing recorded yet.'));
  function draw() {
    const list = [...ecu.events.entries()].sort((a, b) => b[0] - a[0]); empty.hidden = list.length > 0;
    put(body, list.map(([, e]) => { const f = FAULTS[e.code], bad = e.code >= 0 && e.code < 40, w = e.code >= 40; return h('tr', h('td', { dir: 'ltr' }, clock(e.second)), h('td', h('span.state' + (bad ? '.critical' : w ? '.warning' : ''), bad ? '✕' : w ? '⚠' : '•')), h('td', f ? h('b', pick([f[0], f[2]])) : e.code === -1 ? t('ECU روشن شد', 'ECU switched on') : e.code <= -10 ? pick(PHASES[-10 - e.code]) : String(e.code)), h('td', f ? pick([f[1], f[3]]) : '')); }));
  }
  ecu.addEventListener('events', draw); draw();
  return { el: h('div.page.wrap', h('h2', t('رویدادها', 'Events')), h('p.lead', t('زمان از لحظه‌ی روشن‌شدن ECU حساب می‌شود.', 'Times count from switching on the ECU.')), h('div.panel', empty, h('div.scroll', h('table', body)))), update() {}, close() { ecu.removeEventListener('events', draw); } };
}

export function stationPage(ecu, view) {
  const choose = (name, id, list, v, set) => h('div.param', h('div.what', h('label', { for: id }, name)), h('div.field', h('select', { id, onchange: e => set(e.target.value) }, list.map(([k, l]) => h('option', { value: k, selected: k === v }, l)))));
  const speed = ecu.transport.demo && choose(t('سرعت زمان نمایش', 'Speed of the demo'), 'demospeed', [['1', '×1'], ['3', '×3'], ['8', '×8']], String(ecu.transport.speed), v => { ecu.transport.speed = +v; });
  const look = h('div.panel', h('h3', t('ظاهر', 'Look')), choose('زبان / Language', 'lang', [['fa', 'فارسی'], ['en', 'English']], app.lang, v => { app.lang = v; remember(); view.rebuild(); }),
    choose(t('رنگ', 'Colours'), 'theme', [['auto', t('مثل دستگاه', 'As the device')], ['light', t('روشن (زیر آفتاب)', 'Light (in the sun)')], ['dark', t('تیره', 'Dark')]], app.theme, v => { app.theme = v; remember(); view.theme(); }),
    choose(t('کیفیت تصویر سه‌بعدی', 'Quality of the 3D picture'), 'quality', [['auto', t('خودکار', 'Automatic')], ['high', t('زیاد', 'High')], ['low', t('کم (گوشی قدیمی)', 'Low (old phones)')]], app.quality, v => { app.quality = v; remember(); view.quality(v); }), speed);
  const info = h('dl.kv'), wifi = ecu.transport.demo ? h('p.note', t('در این نمایش، برد و وای‌فای وجود ندارد.', 'There is no board and no Wi-Fi in this demo.')) : wifiForm(view);
  return {
    el: h('div.page.wrap', h('h2', t('ایستگاه', 'Station')), look, h('div.panel', h('h3', t('وای‌فای و رمز', 'Wi-Fi and password')), wifi), h('div.panel', h('h3', t('درباره', 'About')), info)),
    update() { const list = [['ECU', ecu.name || '–'], [t('تعداد تنظیمات', 'Settings'), String(ecu.paramCount)], [t('بسته‌های خراب', 'Damaged messages'), String(ecu.reader.bad)], [t('تصویر در ثانیه', 'Pictures per second'), view.engine ? view.engine.fps.toFixed(0) : '–']]; if (info.children.length !== list.length) put(info, list.map(([k]) => h('div', h('dt', k), h('dd', { dir: 'ltr' })))); list.forEach(([, v], i) => text(info.children[i].lastChild, v)); },
  };
}

function wifiForm(view) {
  const f = (id, name, o = {}) => h('div.param', h('div.what', h('label', { for: id }, name), o.help && h('small', o.help)), h('div.field', h('input', { id, dir: 'ltr', autocomplete: o.type ? 'new-password' : 'off', type: o.type || 'text', maxlength: '63' })));
  const note = h('p.note'), form = h('form', f('ssid', t('نام شبکه', 'Network name')), f('pass', t('رمز تازه‌ی وای‌فای', 'New Wi-Fi password'), { type: 'password', help: t('حداقل ۱۰ حرف. تا رمز کارخانه عوض نشود، فرمان‌دادن و تغییر تنظیمات بسته است.', 'At least 10 characters. Commands and settings stay locked until the factory password is changed.') }), f('pass2', t('تکرار رمز', 'Repeat'), { type: 'password' }), h('div.row', h('button.main', { type: 'submit' }, t('ذخیره و شروع دوباره', 'Save and restart'))), note);
  form.addEventListener('submit', async e => {
    e.preventDefault(); const g = id => form.querySelector('#' + id).value;
    if (g('pass') !== g('pass2')) { toast(t('دو رمز یکی نیستند', 'The passwords differ'), 1); return; }
    if (g('pass').length < 10) { toast(t('رمز کوتاه است', 'The password is too short'), 1); return; }
    const r = await fetch('/api/wifi', { method: 'POST', body: JSON.stringify({ ssid: g('ssid'), pass: g('pass') }) }).catch(() => null), s = r ? await r.text() : '';
    text(note, r?.ok ? t('ذخیره شد. ایستگاه دوباره روشن می‌شود؛ با رمز تازه وصل شوید.', 'Saved. The station restarts; connect with the new password.') : t('ذخیره نشد: ', 'Not saved: ') + s);
  });
  fetch('/api/info').then(r => r.json()).then(i => { form.querySelector('#ssid').value = i.ssid; cls(form, 'locked', i.locked); }).catch(() => {});
  return form;
}
