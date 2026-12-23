/* CAN and serial: choose, look, write an own protocol, watch the wires. */
import { GET, protocolRead, protocolWrite } from './link.js';
import { control, h, openFile, put, saveFile, signalName, t, text, toast } from './ui.js';

const F = { BE: 1, SIGNED: 2, FLOAT: 4, CONST: 8, MORE: 16 }, CRC = ['–', 'SUM-8', 'XOR-8', 'CRC-8 Maxim', 'CRC-8 CCITT', 'CRC-16 Modbus', 'CRC-16 CCITT'];
const hex = (v, n = 2) => v.toString(16).toUpperCase().padStart(n, '0');
const kept = { own: null, watching: false };

export function protocolPage(ecu) {
  const rows = ecu.params.filter(p => p.group === 'comm').map(p => control(ecu, p)), viewer = h('div'), editor = h('div'), wires = h('tbody');
  let want = '';
  const names = () => ecu.signals.map(s => s.key);
  const field = f => f.flags & F.CONST ? t('ثابت ', 'fixed ') + '0x' + hex(f.scale >>> 0) : signalName(names()[f.signal] || '?');

  function table(p) {
    return h('div.scroll', h('table', h('thead', h('tr', [t('جهت', 'Direction'), p.can ? 'ID' : t('پیام', 'Message'), t('دوره', 'Period'), t('طول', 'Length'), t('محتوا', 'Content')].map(x => h('th', x)))),
      h('tbody', p.messages.map((m, i) => h('tr', h('td', m.flags & 2 ? t('به ECU', 'to ECU') : t('از ECU', 'from ECU')), h('td', { dir: 'ltr' }, p.can ? '0x' + hex(m.id, 3) : String(i + 1)), h('td', { dir: 'ltr' }, m.period ? m.period + ' ms' : '–'), h('td', { dir: 'ltr' }, String(m.len)), h('td', m.fields.filter(f => !(f.flags & F.CONST)).map(field).join(t('، ', ', ')) || '–'))))));
  }
  const ask = (what, how) => { want = how; ecu.get(what); };
  const onProtocol = e => {
    let p; try { p = protocolRead(e.detail); } catch { return; }
    if (want === 'edit') { kept.own = p; if (!/^Own/.test(p.name)) p.name = ('Own ' + p.name).slice(0, 23); edit(); } else put(viewer, h('h3', { dir: 'ltr' }, p.name), h('p.note', { dir: 'ltr' }, p.can ? `CAN ${p.baud / 1000} kbit/s` : `${p.baud} baud, 8N${p.stop || 1}`), table(p));
  };

  /* ---- own protocol */
  const n = (v, set, o = {}) => { const i = h('input', { type: 'text', dir: 'ltr', inputmode: 'decimal', 'aria-label': o.name || '', style: `width:${o.w || 4.2}em` }); i.value = o.hex ? '0x' + hex(v) : String(+(+v).toPrecision(7)); i.addEventListener('change', () => { const x = Number(i.value); if (Number.isFinite(x)) set(x); edit(); }); return i; };
  const sel = (list, v, set, name) => { const s = h('select', { 'aria-label': name }, list.map(([k, l]) => h('option', { value: String(k), selected: k === v }, l))); s.addEventListener('change', () => { set(+s.value); edit(); }); return s; };
  const bit = (o, b, name) => h('label.bit', h('input', { type: 'checkbox', checked: !!(o.flags & b), onchange: e => { o.flags = e.target.checked ? o.flags | b : o.flags & ~b; edit(); } }), name);
  function picture(m) {        /* which bits are used */
    const used = new Array(m.len * 8).fill(-1);
    m.fields.forEach((f, k) => { const bytes = Math.ceil((f.shift + f.bits) / 8); for (let b = 0; b < f.bits; b++) { const at = f.shift + b, byte = f.flags & F.BE ? f.byte + bytes - 1 - (at >> 3) : f.byte + (at >> 3), i = byte * 8 + 7 - (at & 7); if (i < used.length) used[i] = used[i] < 0 ? k : -2; } });
    const crc = m.crc ? (m.crc >= 5 ? 2 : 1) : 0;
    return h('div.bits', { dir: 'ltr' }, Array.from({ length: m.len }, (_, B) => h('div', h('small', String(B)), used.slice(B * 8, B * 8 + 8).map(k => h('i' + (B >= m.len - crc ? '.crc' : k === -2 ? '.twice' : k >= 0 ? '.u' + k % 2 : ''))))));
  }
  function edit() {
    const p = kept.own;
    if (!p) { put(editor, h('p.note', t('با یک نمونه شروع کنید و آن را عوض کنید، یا خالی شروع کنید.', 'Start from an example and change it, or start empty.')), h('div.row', h('button', { type: 'button', onclick: () => ask(GET.SWIWIN, 'edit') }, t('از روی Swiwin (سریال)', 'From Swiwin (serial)')), h('button', { type: 'button', onclick: () => ask(GET.JETCU, 'edit') }, t('از روی Jetcu (CAN)', 'From Jetcu (CAN)')), h('button', { type: 'button', disabled: !ecu.state.own, onclick: () => ask(GET.OWN, 'edit') }, t('آنچه در ECU است', 'The one in the ECU')),
      h('button', { type: 'button', onclick: () => { kept.own = { name: 'Own', can: true, stop: 1, baud: 500000, pairs: [], messages: [] }; edit(); } }, t('خالی', 'Empty')), h('button', { type: 'button', onclick: load }, t('بازکردن فایل', 'Open a file')))); return; }
    const sig = names().map((k, i) => [i, signalName(k)]), focus = document.activeElement?.getAttribute('aria-label');
    const name = h('input', { type: 'text', dir: 'ltr', maxlength: '23', id: 'pname', 'aria-label': t('نام', 'Name'), onchange: () => { p.name = name.value.replace(/[^\x20-\x7e]/g, ''); } }); name.value = p.name;
    put(editor, h('div.row', h('label', { for: 'pname' }, t('نام', 'Name')), name, sel([[1, 'CAN'], [0, t('سریال', 'Serial')]], p.can ? 1 : 0, v => { p.can = !!v; }, t('نوع', 'Kind')), n(p.baud, v => { p.baud = v; }, { w: 6, name: 'baud' }), h('span.unit', p.can ? 'bit/s' : 'baud')),
      p.messages.map((m, mi) => h('details.message', { open: m.open ? true : null, ontoggle: e => { m.open = e.target.open; } }, h('summary', h('b', { dir: 'ltr' }, p.can ? '0x' + hex(m.id, 3) : `#${mi + 1}`), ' ', m.flags & 2 ? t('به ECU', 'to ECU') : t('از ECU', 'from ECU'), h('small', m.fields.filter(f => !(f.flags & F.CONST)).map(field).join(t('، ', ', ')))),
        h('div.row', p.can && [h('span', 'ID'), n(m.id, v => { m.id = v >>> 0; }, { hex: true, w: 6, name: 'id' + mi }), bit(m, 4, t('۲۹ بیتی', '29 bit'))], sel([[1, t('از ECU', 'from ECU')], [2, t('به ECU', 'to ECU')]], m.flags & 3, v => { m.flags = m.flags & 4 | v; }, t('جهت', 'Direction')), h('span', t('دوره', 'Period')), n(m.period, v => { m.period = v; }, { name: 'period' + mi }), h('span.unit', 'ms'), h('span', t('طول', 'Length')), n(m.len, v => { m.len = Math.min(Math.max(1, v | 0), p.can ? 8 : 64); }, { w: 3, name: 'len' + mi }), h('span', t('کد بررسی', 'Check')), sel(CRC.map((c, i) => [i, c]), m.crc, v => { m.crc = v; }, 'crc' + mi), m.crc ? [h('span', t('از بایت', 'from byte')), n(m.crcFirst, v => { m.crcFirst = v; }, { w: 3, name: 'cf' + mi })] : null),
        picture(m),
        h('div.scroll', h('table.fields', h('thead', h('tr', [t('سیگنال', 'Signal'), t('بایت', 'Byte'), t('از بیت', 'Shift'), t('بیت', 'Bits'), t('ضریب یا مقدار ثابت', 'Scale or fixed value'), t('افزوده', 'Offset'), t('نوع', 'Kind'), ''].map(x => h('th', x)))), h('tbody', m.fields.map((f, fi) => h('tr', h('td', f.flags & F.CONST ? t('ثابت', 'fixed') : sel(sig, f.signal, v => { f.signal = v; }, 'sig')), h('td', n(f.byte, v => { f.byte = v; }, { w: 3, name: 'byte' })), h('td', n(f.shift, v => { f.shift = v; }, { w: 3, name: 'shift' })), h('td', n(f.bits, v => { f.bits = v; }, { w: 3, name: 'bits' })), h('td', n(f.scale, v => { f.scale = v; }, { w: 6, name: 'scale' })), h('td', n(f.offset, v => { f.offset = v; }, { w: 5, name: 'offset' })), h('td', bit(f, F.BE, t('بایت بزرگ اول', 'big-endian')), bit(f, F.SIGNED, t('علامت‌دار', 'signed')), bit(f, F.FLOAT, t('اعشاری', 'float')), bit(f, F.CONST, t('ثابت', 'fixed'))), h('td', h('button.quiet.small', { type: 'button', 'aria-label': t('حذف', 'Delete'), onclick: () => { m.fields.splice(fi, 1); edit(); } }, '✕'))))))),
        h('div.row', h('button.small', { type: 'button', onclick: () => { m.fields.push({ signal: 0, byte: 0, shift: 0, bits: 8, up: 0, flags: 0, map: 0, scale: 1, offset: 0 }); edit(); } }, t('+ فیلد', '+ field')), h('button.small.danger', { type: 'button', onclick: () => { p.messages.splice(mi, 1); edit(); } }, t('حذف پیام', 'Delete message'))))),
      h('div.row', h('button', { type: 'button', onclick: () => { p.messages.push({ id: 0x100, period: 100, flags: 1, len: 8, crc: 0, crcFirst: 0, fields: [], open: true }); edit(); } }, t('+ پیام', '+ message')), h('button.main', { type: 'button', disabled: ecu.running, onclick: () => ecu.sendProtocol(protocolWrite(p)) }, t('فرستادن به ECU', 'Send to the ECU')), h('button', { type: 'button', onclick: () => saveFile('protocol.json', JSON.stringify(p, null, 1)) }, t('گرفتن فایل', 'Save to a file')), h('button', { type: 'button', onclick: load }, t('بازکردن فایل', 'Open a file')), h('button', { type: 'button', onclick: () => { kept.own = null; edit(); } }, t('کنار گذاشتن', 'Discard'))));
    if (focus) editor.querySelector(`[aria-label="${CSS.escape(focus)}"]`)?.focus();
  }
  function load() { openFile('.json', s => { try { const p = JSON.parse(s); protocolWrite(p); kept.own = p; edit(); } catch { toast(t('این فایل پروتکل نیست', 'Not a protocol file'), 1); } }); }

  /* ---- wires */
  const seen = new Map();
  const onMonitor = e => {
    for (const m of e.detail) { const key = (m.serial ? 's' : 'c') + m.sent + (m.serial ? m.data.length : m.id), o = seen.get(key); if (o) { o.count++; o.gap = o.gap * 0.8 + (m.at - o.at) * 0.2; o.at = m.at; o.data = m.data; } else seen.set(key, { ...m, key, count: 1, gap: 0 }); }
    if (seen.size > 80) seen.delete(seen.keys().next().value);
    put(wires, [...seen.values()].sort((a, b) => a.serial - b.serial || a.id - b.id).map(m => h('tr', h('td', m.serial ? t('سریال', 'Serial') : 'CAN'), h('td', m.sent ? t('از ECU', 'from ECU') : t('به ECU', 'to ECU')), h('td', { dir: 'ltr' }, m.serial ? '–' : '0x' + hex(m.id, 3)), h('td', { dir: 'ltr' }, h('code', [...m.data].map(x => hex(x)).join(' '))), h('td', { dir: 'ltr' }, m.gap ? Math.round(m.gap) + ' ms' : '–'), h('td', { dir: 'ltr' }, String(m.count)))));
  };
  const watch = h('button', { type: 'button', onclick: () => { kept.watching = !kept.watching; if (kept.watching) { seen.clear(); ecu.get(GET.MONITOR); } label(); } }), label = () => { text(watch, kept.watching ? t('پایان تماشا', 'Stop watching') : t('تماشای پیام‌ها', 'Watch the messages')); watch.className = kept.watching ? 'main' : ''; };
  const onAck = e => { if (e.detail.what === 0x8a && !e.detail.result) toast(t('پروتکل در ECU است. حالا آن را بالا انتخاب و ذخیره کنید.', 'The ECU has the protocol. Now choose it above and save.')); };
  const onValue = () => rows.forEach(r => r.sync());
  const on = [['protocol', onProtocol], ['monitor', onMonitor], ['ack', onAck], ['value', onValue], ['state', () => { if (!kept.own) edit(); }]];
  on.forEach(([a, f]) => ecu.addEventListener(a, f));
  label(); edit(); let k = 0;
  return {
    el: h('div.page.wrap', h('h2', t('ارتباط با دستگاه‌های دیگر', 'Other devices')), h('div.panel', h('h3', t('پروتکل‌ها', 'Protocols')), rows,
      h('p.note', t('پروتکل TJ100 از برنامه‌ی V6.1 خودتان و پروتکل Swiwin از کد رسمی سال ۲۰۲۰ نوشته شده؛ هیچ‌کدام هنوز با دستگاه واقعی آزمایش نشده‌اند.', 'The TJ100 protocol is the one of the V6.1 program and the Swiwin protocol from the official code of 2020; neither has been tried with a real device yet.')),
      h('div.row', h('button', { type: 'button', onclick: () => ask(GET.SWIWIN, 'show') }, t('دیدن پیام‌های Swiwin', 'Show the Swiwin messages')), h('button', { type: 'button', onclick: () => ask(GET.JETCU, 'show') }, t('دیدن پیام‌های Jetcu', 'Show the Jetcu messages'))), viewer),
    h('div.panel', h('h3', t('پیام‌های روی سیم', 'On the wires')), h('p.note', t('هر چیزی که روی CAN و سریال رد می‌شود. برای شناختن یک دستگاه ناشناس هم به درد می‌خورد.', 'Everything that passes on CAN and serial; also good for getting to know an unknown device.')), watch, h('div.scroll', h('table', h('thead', h('tr', [t('سیم', 'Wire'), t('جهت', 'Direction'), 'ID', t('داده', 'Data'), t('فاصله', 'Interval'), t('تعداد', 'Count')].map(x => h('th', x)))), wires))),
    h('div.panel', h('h3', t('پروتکل خودتان', 'Your own protocol')), editor)),
    update() { if (kept.watching && ++k % 80 === 0) ecu.get(GET.MONITOR); },
    close() { on.forEach(([a, f]) => ecu.removeEventListener(a, f)); },
  };
}
