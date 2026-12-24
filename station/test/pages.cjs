/* Opens the demo in Chromium, starts the engine and visits every page. node test/pages.cjs [folder for pictures] */
const { chromium } = require('playwright'), path = require('path'), out = process.argv[2];
const args = ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'];
const url = 'file://' + path.join(__dirname, '../dist/demo.html');
async function visit(browser, size, name, lang, run) {
  const errors = [], ctx = await browser.newContext({ viewport: size, colorScheme: name.includes('light') ? 'light' : 'dark' }), p = await ctx.newPage();
  p.on('pageerror', e => errors.push(name + ': ' + e.message)); p.on('console', m => { if (m.type() === 'error') errors.push(name + ': ' + m.text()); });
  await p.addInitScript(l => { if (!localStorage.getItem('jetcu-station')) localStorage.setItem('jetcu-station', JSON.stringify({ lang: l, quality: 'low' })); }, lang);
  await p.goto(url); await p.waitForFunction(() => station.ecu.signals.length > 40 && Object.keys(station.ecu.byKey).length === station.ecu.paramCount);
  const shot = n => out && p.screenshot({ path: path.join(out, `${name}_${n}.png`) });
  const skip = s => p.evaluate(s => { const d = station.ecu.transport; for (let t = 0; t < s; t += 0.2) { d.steps(20); } }, s);
  const open = async n => { await p.evaluate(n => { location.hash = n; }, n); await p.waitForTimeout(700); const w = await p.evaluate(() => document.documentElement.scrollWidth - innerWidth); if (w > 1) errors.push(`${name} ${n}: page is ${w} px too wide`); };
  try { await run({ p, shot, skip, open, errors }); } catch (e) { errors.push(name + ': ' + e.message); }
  await ctx.close();
  return errors;
}
(async () => {
  const b = await chromium.launch({ args });
  const all = await Promise.all([
    visit(b, { width: 1360, height: 860 }, 'wide', 'fa', async ({ p, shot, skip, open, errors }) => {
      await p.waitForTimeout(600); await shot('0_off');
      const start = await p.locator('.hold.go').boundingBox(); await p.mouse.move(start.x + 40, start.y + 20); await p.mouse.down(); await p.waitForTimeout(1100); await p.mouse.up();
      await skip(6); await p.waitForTimeout(500); await shot('1_start');
      if (!await p.evaluate(() => station.ecu.running)) errors.push('did not start');
      await skip(25); await p.fill('#throttle', '85'); await skip(12); await p.waitForTimeout(1200); await shot('2_run');
      if (await p.evaluate(() => Math.abs(station.ecu.s.RPM - 134250) > 2500)) errors.push('wrong speed ' + await p.evaluate(() => station.ecu.s.RPM));
      for (const n of ['charts', 'vibration', 'tuning', 'settings', 'protocols', 'events', 'station']) { await open(n); await shot('3_' + n); }
      await open('tuning'); await p.evaluate(() => { station.ecu.throttle = 0; }); await skip(8); await p.evaluate(() => station.ecu.action(3, 1, 0)); await skip(100); await p.waitForTimeout(500); await shot('4_survey');
      if (await p.evaluate(() => station.ecu.tune.state !== 2)) errors.push('survey not finished');
      await p.keyboard.press('Escape'); await skip(0.4); if (await p.evaluate(() => station.ecu.s.PHASE !== 8)) errors.push('Esc did not stop');
      await skip(70); await p.waitForTimeout(400); await p.evaluate(() => [...document.querySelectorAll('.result button.main')][0].click()); await skip(1);
      if (await p.evaluate(() => !(station.ecu.value('avoid.high_1') > 0))) errors.push('survey not accepted');
      await open('tuning'); await p.evaluate(() => { const l = [...document.querySelectorAll('.step')]; l.forEach(e => { e.open = false; }); l.at(-1).open = true; l.at(-1).scrollIntoView(); });
      await p.evaluate(() => [...document.querySelectorAll('.step:last-of-type button')].find(b => /۱۰۰ به ۲۸/.test(b.textContent)).click()); await skip(0.4); await p.waitForTimeout(400); await shot('4_bench');
      if (await p.evaluate(() => station.ecu.s.CMD_TEST !== 5)) errors.push('converter test did not start');
      await p.evaluate(() => station.ecu.command(1)); await skip(0.4); if (await p.evaluate(() => station.ecu.s.CMD_TEST !== 0)) errors.push('STOP does not end a test');
      await open('station'); await skip(0.6); await p.waitForTimeout(300);
      const image = (await import('./program.mjs')).program('new one', 9000);
      const send = async (name, buffer) => { await p.setInputFiles('#ecufile', { name, mimeType: 'application/octet-stream', buffer }); await p.locator('form:has(#ecufile) button.main').click(); await p.waitForTimeout(400); };
      await send('wrong.ecu', Buffer.from('something else')); await shot('4_update_wrong');
      if (!await p.locator('form:has(#ecufile) .bad').count()) errors.push('a wrong file for the ECU is not refused');
      await send('jetcu_v7.ecu', image); if (await p.locator('dialog[open]').count()) { await p.locator('dialog[open] button').last().click(); await p.waitForTimeout(400); }
      await skip(0.4); await p.waitForTimeout(300); await shot('4_update');
      if (await p.evaluate(() => station.ecu.program.state !== 3)) errors.push('the program is not being installed');
      for (let i = 0; i < 40 && await p.evaluate(() => station.ecu.program?.version !== 'new one' || station.ecu.program.trial); i++) { await skip(1); await p.waitForTimeout(100); }
      await p.waitForTimeout(700); await shot('4_updated');
      if (!/انجام شد/.test(await p.locator('form:has(#ecufile)').innerText())) errors.push('the update is not finished on the page');
      await p.waitForFunction(() => Object.keys(station.ecu.byKey).length === station.ecu.paramCount && station.ecu.signals.length === station.ecu.signalCount, null, { timeout: 5000 });
      await open('vibration'); await skip(1); await p.waitForTimeout(600); await shot('5_vibration');
      await open('settings'); await p.evaluate(() => [...document.querySelectorAll('.groups button')].find(b => /سوخت/.test(b.textContent)).click()); await p.waitForTimeout(400); await shot('6_fuel');
      const before = await p.evaluate(() => station.ecu.value('fuel.max_3')), c = await p.evaluate(() => { const q = document.querySelector('.settings canvas'); q.scrollIntoView({ block: 'center' }); const r = q.getBoundingClientRect(), v = k => station.ecu.value(k); return { x: r.x + 46 + v('fuel.rpm_3') / (v('engine.max_rpm') * 1.05) * (r.width - 58), y: r.y + 10 + (1 - v('fuel.max_3')) * (r.height - 34) }; });
      await p.mouse.move(c.x, c.y); await p.mouse.down(); await p.mouse.move(c.x, c.y - 40, { steps: 4 }); await p.mouse.up(); await skip(0.4);
      if (!(await p.evaluate(() => station.ecu.value('fuel.max_3')) > before + 0.05)) errors.push('fuel point did not move');
      await open('protocols'); await p.evaluate(() => [...document.querySelectorAll('button')].find(b => /Swiwin \(/.test(b.textContent)).click()); await skip(1); await p.waitForTimeout(300); await p.evaluate(() => { const d = document.querySelectorAll('.message')[1]; d.open = true; d.scrollIntoView(); }); await p.waitForTimeout(300); await shot('7_own');
      if (await p.evaluate(() => document.querySelectorAll('.message').length < 5)) errors.push('protocol editor empty');
      await p.evaluate(() => [...document.querySelectorAll('button.main')].find(b => /فرستادن/.test(b.textContent)).click()); await skip(1);
      if (await p.evaluate(() => !station.ecu.state.own)) errors.push('own protocol not stored');
    }),
    visit(b, { width: 390, height: 844 }, 'phone', 'fa', async ({ p, shot, skip, open }) => {
      await p.evaluate(() => station.ecu.command(2)); await skip(32); await p.evaluate(() => { station.ecu.throttle = 0.6; }); await skip(10); await p.waitForTimeout(900); await shot('0');
      for (const n of ['charts', 'vibration', 'tuning', 'settings', 'protocols', 'events', 'station']) { await open(n); await shot('1_' + n); }
    }),
    visit(b, { width: 1100, height: 760 }, 'light', 'en', async ({ p, shot, skip, open }) => {
      await p.evaluate(() => { station.ecu.command(2); }); await skip(34); await p.evaluate(() => { station.ecu.throttle = 0.5; station.ecu.transport.change(0, 14); }); await skip(14); await p.waitForTimeout(700); await shot('0');
      for (const n of ['charts', 'settings', 'tuning', 'vibration']) { await open(n); await shot('1_' + n); }
    }),
    /* a page that is loaded again where it was */
    visit(b, { width: 900, height: 700 }, 'again', 'fa', async ({ p }) => {
      for (const n of ['charts', 'vibration', 'tuning', 'settings', 'protocols', 'events', 'station']) { await p.evaluate(n => { location.hash = n; }, n); await p.reload(); await p.waitForFunction(() => window.station?.ecu.online && station.ecu.signals.length > 40 && document.querySelector('main h2'), null, { timeout: 15000 }); }
    }),
  ]);
  await b.close();
  const errors = all.flat(); for (const e of errors) console.log(e);
  console.log(`station pages: ${errors.length} problems`); process.exit(errors.length ? 1 : 0);
})();
