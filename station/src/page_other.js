/* Events, and the station itself. */
import { GET, programHead } from './link.js';
import { FAULTS, PHASES } from './texts.js';
import { app, ask as question, cls, h, pick, put, remember, sentence, t, text, toast } from './ui.js';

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
  const program = programForm(ecu), info = h('dl.kv'), demo = ecu.transport.demo, state = {}, wifi = demo ? h('p.note', t('در این نمایش، برد و وای‌فای وجود ندارد.', 'There is no board and no Wi-Fi in this demo.')) : wifiForm();
  const ask = () => demo ? null : fetch('/api/info').then(r => r.json()).then(i => { Object.assign(state, i, { known: true }); draw(); });
  const timer = demo ? 0 : setInterval(() => ask().catch(() => {}), 3000);
  const line = { serial: t('سریال', 'Serial'), can: t('CAN (سریال قطع است!)', 'CAN (serial line silent!)'), none: t('ECU جواب نمی‌دهد', 'The ECU does not answer') };
  /* esp_reset_reason(): only what tells the owner something */
  const reset = { 1: t('روشن‌شدن برق', 'Power on'), 3: t('خود برنامه', 'By the program'), 4: t('خطای برنامه', 'Program error'), 5: t('نگهبان', 'Watchdog'), 6: t('نگهبان', 'Watchdog'), 7: t('نگهبان', 'Watchdog'), 9: t('افت ولتاژ تغذیه', 'Supply voltage too low') };
  const draw = () => {
    const list = [['ECU', ecu.name || '–'], [t('تعداد تنظیمات', 'Settings'), String(ecu.paramCount)], [t('بسته‌های خراب', 'Damaged messages'), String(ecu.reader.bad)], [t('تصویر در ثانیه', 'Pictures per second'), view.engine ? view.engine.fps.toFixed(0) : '–']];
    if (state.known) list.push([t('برنامه‌ی ایستگاه', 'Program of the station'), `${state.version} (${state.date})`], [t('راه ارتباط با ECU', 'Way to the ECU'), line[state.line] || '–'], [t('صفحه‌های باز', 'Open pages'), `${state.pages} / 4`], [t('دمای تراشه‌ی ایستگاه', 'Chip temperature of the station'), state.chip_c === undefined ? '–' : `${state.chip_c} °C`], [t('روشن از', 'Running for'), clock(state.seconds)], [t('علت آخرین شروع', 'Reason of the last start'), reset[state.reset] || t('نامعلوم', 'Unknown') + ` (${state.reset})`]);
    if (info.children.length !== list.length) put(info, list.map(([k]) => h('div', h('dt', k), h('dd', { dir: 'auto' })))); list.forEach(([, v], i) => text(info.children[i].lastChild, v));
  };
  if (!demo) ask().then(() => wifi.fill(state)).catch(() => {});
  return {
    el: h('div.page.wrap', h('h2', t('ایستگاه', 'Station')), look, h('div.panel', h('h3', t('وای‌فای و رمز', 'Wi-Fi and password')), demo ? wifi : wifi.form), h('div.panel', h('h3', t('به‌روزرسانی ECU', 'Update of the ECU')), program.form), !demo && h('div.panel', h('h3', t('به‌روزرسانی ایستگاه', 'Update of the station')), updateForm(state)), h('div.panel', h('h3', t('درباره', 'About')), info)),
    update: draw,
    close() { clearInterval(timer); program.close(); },
  };
}

const post = (url, body, progress) => new Promise(ok => {
  const x = new XMLHttpRequest(); x.open('POST', url); x.upload.onprogress = e => progress?.(e.loaded / e.total);
  x.onload = () => ok({ good: x.status === 200, text: x.responseText }); x.onerror = () => ok({ good: false, text: t('ارتباط قطع شد', 'the connection was lost') }); x.send(body);
});

function wifiForm() {
  const f = (id, name, o = {}) => h('div.param', h('div.what', h('label', { for: id }, name), o.help && h('small', o.help)), h('div.field', h('input', { id, dir: 'ltr', autocomplete: o.type === 'password' ? 'new-password' : 'off', maxlength: '63', type: 'text', ...o, help: null })));
  const note = h('p.note'), form = h('form', f('ssid', t('نام شبکه', 'Network name')), f('pass', t('رمز تازه‌ی وای‌فای', 'New Wi-Fi password'), { type: 'password', help: t('حداقل ۱۰ حرف. تا رمز کارخانه عوض نشود، فرمان‌دادن و تغییر تنظیمات بسته است. خالی: رمز فعلی می‌ماند.', 'At least 10 characters. Commands and settings stay locked until the factory password is changed. Empty: the present one stays.') }), f('pass2', t('تکرار رمز', 'Repeat'), { type: 'password' }),
    f('channel', t('کانال وای‌فای', 'Wi-Fi channel'), { type: 'number', min: 1, max: 11, value: 6, help: t('۱ تا ۱۱. اگر رادیوکنترل ۲٫۴ گیگاهرتز کنار برد است، کانالی دور از آن بگذارید.', '1 to 11. With a 2.4 GHz remote control close to the board, choose one away from it.') }),
    f('off_min', t('خاموشی خودکار وای‌فای (دقیقه)', 'Wi-Fi off by itself (minutes)'), { type: 'number', min: 0, max: 60, value: 0, help: t('اگر این مدت هیچ صفحه‌ای باز نباشد، وای‌فای تا روشن‌شدن بعدی خاموش می‌ماند. ۰: همیشه روشن.', 'After this time without an open page, Wi-Fi stays off until the next power-on. 0: always on.') }),
    h('div.row', h('button.main', { type: 'submit' }, t('ذخیره و شروع دوباره', 'Save and restart'))), note);
  const g = id => form.querySelector('#' + id); let locked = true;
  form.addEventListener('submit', async e => {
    e.preventDefault(); const pass = g('pass').value;
    if (pass !== g('pass2').value) { toast(t('دو رمز یکی نیستند', 'The passwords differ'), 1); return; }
    if (pass.length < 10 && (locked || pass)) { toast(t('رمز کوتاه است', 'The password is too short'), 1); return; }
    const r = await post('/api/wifi', JSON.stringify({ ssid: g('ssid').value, pass, channel: +g('channel').value, off_min: +g('off_min').value }));
    text(note, r.good ? t('ذخیره شد. ایستگاه دوباره روشن می‌شود؛ با نام و رمز تازه وصل شوید.', 'Saved. The station restarts; connect with the new name and password.') : t('ذخیره نشد: ', 'Not saved: ') + sentence(r.text));
  });
  return { form, fill(i) { locked = i.locked; g('ssid').value = i.ssid; g('channel').value = i.channel ?? 6; g('off_min').value = i.off_min ?? 0; cls(form, 'locked', i.locked); } };
}

/* The program of the ECU itself. It checks the file, keeps the old program, and goes back to it if the new one does not work. */
function programForm(ecu) {
  const file = h('input', { id: 'ecufile', type: 'file', accept: '.ecu' }), go = h('button.main', { type: 'submit' }, t('فرستادن و نصب', 'Send and install')), stop = h('button', { type: 'button', hidden: true, onclick: () => ecu.cancelProgram() }, t('لغو', 'Cancel'));
  const back = h('button', { type: 'button' }, t('برگشت به برنامه‌ی قبلی', 'Back to the program before')), bar = h('progress', { max: 1, value: 0, hidden: true }), list = h('dl.kv'), note = h('p.note'), help = h('p.note', t('فایل jetcu_v7.ecu. فقط با موتور خاموش. برنامه‌ی تازه تا ۱۰ ثانیه امتحان می‌شود و در این مدت استارت بسته است. اگر درست بالا نیاید، برنامه‌ی قبلی خودش برمی‌گردد.', 'The file jetcu_v7.ecu. Only with the engine off. The new program is on trial for 10 seconds, without a start of the engine. If it does not come up, the old one comes back by itself.'));
  const form = h('form', list, h('div.param', h('div.what', h('label', { for: 'ecufile' }, t('برنامه‌ی تازه', 'New program'))), h('div.field', file)), h('div.row', go, stop, back, bar), note, help);
  const result = { 1: t('انجام شد', 'Done'), 2: t('برنامه‌ی تازه کار نکرد؛ برنامه‌ی قبلی برگشت', 'The new program did not work; the old one is back'), 3: t('ناموفق؛ برنامه عوض نشد', 'Failed; the program is the same') };
  let mine = false, was = 0, asked = 0;
  const say = (s, bad) => { text(note, s); cls(note, 'bad', !!bad); };
  const draw = () => {
    const p = ecu.program, busy = !!ecu.file || p?.state === 3;
    put(list, [[t('برنامه‌ی فعلی', 'This program'), p?.version || '–'], [t('برنامه‌ی قبلی', 'The program before'), p?.previous || '–'], p?.result ? [t('آخرین به‌روزرسانی', 'Last update'), result[p.result] || '–'] : null].filter(Boolean).map(([k, v]) => h('div', h('dt', k), h('dd', { dir: 'auto' }, v))));
    go.disabled = busy || !p?.can || p.trial || ecu.running; back.hidden = !p?.previous; back.disabled = go.disabled; stop.hidden = !ecu.file; bar.hidden = !busy;
    if (!p) return;
    if (ecu.file) { bar.value = p.got / ecu.file.bytes.length; say(t('در حال فرستادن…', 'Sending…')); }
    else if (p.state === 2 && mine) { mine = false; ecu.installProgram(); }
    else if (p.state === 3) { bar.removeAttribute('value'); say(t('نصب می‌شود. برق را قطع نکنید؛ چند ثانیه صبر کنید…', 'Being installed. Leave the power on and wait a few seconds…')); }
    else if (p.state === 0 && p.error) { mine = false; say(t('انجام نشد: ', 'Not done: ') + sentence(p.error), 1); }
    else if (p.trial) say(t('برنامه‌ی تازه روشن شد و امتحان می‌شود…', 'The new program is running and on trial…'));
    else if (was) { const [s, tr] = was; if (s === 3 || tr) say(result[p.result] || '', p.result > 1); }
    was = p.state === 3 || p.trial ? [p.state, p.trial] : 0;
  };
  /* what is not saved in the ECU is gone after its restart */
  const sure = async () => ecu.transport.control === false ? (ecu.tell('refused'), false) : !ecu.state.unsaved || question(t('تنظیمات ذخیره نشده', 'Settings are not saved'), t('تغییرهایی هست که در ECU ذخیره نشده و با این کار از بین می‌رود.', 'There are changes that are not saved in the ECU. They will be lost.'), t('ادامه بده', 'Go on'), 'danger');
  form.addEventListener('submit', async e => {
    e.preventDefault(); if (!file.files[0]) { toast(t('اول فایل را انتخاب کنید', 'Choose the file first'), 1); return; }
    const bytes = new Uint8Array(await file.files[0].arrayBuffer()), head = programHead(bytes);
    if (!head) { say(t('انجام نشد: ', 'Not done: ') + sentence('this is not a program for the ECU'), 1); return; }
    if (!await sure()) return;
    mine = true; ecu.sendProgram(bytes); draw();
  });
  back.addEventListener('click', async () => { if (await sure() && await question(t('برگشت به برنامه‌ی قبلی', 'Back to the program before'), ecu.program.previous, t('برگرد', 'Go back'))) ecu.installProgram(true); });
  const look = () => { if (!ecu.program && ecu.online && Date.now() - asked > 1000) { asked = Date.now(); ecu.get(GET.PROGRAM); } };
  const events = ['program', 'data', 'link']; let last = 0;
  const on = e => { look(); if (e.type !== 'data' || Date.now() - last > 500) { last = Date.now(); draw(); } };
  events.forEach(n => ecu.addEventListener(n, on)); look(); draw();
  return { form, close() { events.forEach(n => ecu.removeEventListener(n, on)); if (ecu.file) ecu.cancelProgram(); } };
}

/* The new program goes to the free half of the flash; if it does not start, the station takes the old one again. */
function updateForm(state) {
  const file = h('input', { id: 'program', type: 'file', accept: '.bin' }), go = h('button.main', { type: 'submit' }, t('فرستادن', 'Send')), bar = h('progress', { max: 1, value: 0, hidden: true }), note = h('p.note', t('فایل jetcu_station.bin. فقط با موتور خاموش. اگر برنامه‌ی تازه درست کار نکند، برنامه‌ی قبلی برمی‌گردد.', 'The file jetcu_station.bin. Only with the engine off. If the new program does not work, the old one comes back.'));
  const form = h('form', h('div.param', h('div.what', h('label', { for: 'program' }, t('برنامه‌ی تازه', 'New program'))), h('div.field', file)), h('div.row', go, bar), note);
  form.addEventListener('submit', async e => {
    e.preventDefault(); if (!file.files[0]) { toast(t('اول فایل را انتخاب کنید', 'Choose the file first'), 1); return; }
    go.disabled = true; bar.hidden = false;
    const r = await post('/api/update', file.files[0], v => { bar.value = v; });
    bar.hidden = true; go.disabled = false;
    if (!r.good) { text(note, t('انجام نشد: ', 'Not done: ') + sentence(r.text)); return; }
    text(note, t('رسید. ایستگاه با برنامه‌ی تازه روشن می‌شود…', 'Received. The station starts with the new program…')); go.disabled = true;
    const old = state.part, limit = Date.now() + 60000; let gone = false;
    const end = s => { clearInterval(wait); go.disabled = false; text(note, s); };
    const wait = setInterval(async () => {
      const i = await fetch('/api/info', { signal: AbortSignal.timeout(1500) }).then(x => x.json()).catch(() => null);
      if (!i) gone = true; else if (i.part !== old) { clearInterval(wait); location.reload(); return; } else if (gone) { end(t('برنامه‌ی تازه روشن نشد؛ برنامه‌ی قبلی برگشت.', 'The new program did not start; the old one is back.')); return; }
      if (Date.now() > limit) end(t('ایستگاه هنوز پیدا نشد. دوباره به وای‌فای آن وصل شوید.', 'The station is not back yet. Connect to its Wi-Fi again.'));
    }, 2000);
  });
  return form;
}
