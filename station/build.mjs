/* node build.mjs: dist/station.html(.gz) for the ESP32 and dist/demo.html with the simulated engine. One file each. */
import * as esbuild from 'esbuild';
import fs from 'node:fs';
import { execFileSync } from 'node:child_process';
import { gzipSync } from 'node:zlib';
import path from 'node:path';

const here = import.meta.dirname, dist = path.join(here, 'dist');
fs.mkdirSync(dist, { recursive: true });
execFileSync('sh', [path.join(here, 'demo/build.sh'), path.join(dist, 'demo.wasm')], { stdio: 'inherit' });
const read = f => fs.readFileSync(path.join(here, f), 'utf8');
const font = fs.readFileSync(path.join(here, 'node_modules/vazirmatn/fonts/webfonts/Vazirmatn[wght].woff2')).toString('base64');
const css = `@font-face{font-family:Vazirmatn;font-weight:100 900;font-display:swap;src:url(data:font/woff2;base64,${font}) format("woff2")}` + (await esbuild.transform(read('src/style.css'), { loader: 'css', minify: true, target: 'chrome123' })).code;
async function make(entry, title, head, name) {
  const r = await esbuild.build({ entryPoints: [path.join(here, 'src', entry)], bundle: true, minify: true, format: 'esm', target: 'es2022', write: false, loader: { '.wasm': 'binary' }, alias: { 'demo.wasm': path.join(dist, 'demo.wasm') }, legalComments: 'none', logLevel: 'warning' });
  const js = '/* three.js (MIT), Vazirmatn (OFL 1.1) */\n' + r.outputFiles[0].text.replace(/<\/script/g, '<\\/script');
  const html = read('src/index.html').replace('TITLE', () => title).replace('HEAD', () => head).replace('STYLE', () => css).replace('SCRIPT', () => js);
  fs.writeFileSync(path.join(dist, name), html);
  const gz = gzipSync(html, { level: 9 }); fs.writeFileSync(path.join(dist, name + '.gz'), gz);
  console.log(`${name}: ${(html.length / 1024).toFixed(0)} KB, ${(gz.length / 1024).toFixed(0)} KB packed`);
}
await make('start_station.js', 'Jetcu', '', 'station.html');
await make('start_demo.js', 'ایستگاه موتور جت Jetcu', '<meta name="claude:search" content="Interactive demo of the Jetcu web station for small jet engines: a 3D cutaway turbojet with turning blades, flame, air flow and temperatures, start and stop, throttle, charts, vibration map, automatic tuning, settings and CAN or serial protocol editor. The engine is simulated in the page. Persian and English, dark picture with light or dark panels.">', 'demo.html');
