/* All tests of the station, side by side. Needs a build first. node test/run.mjs [folder for pictures] */
import { spawn } from 'node:child_process';
import path from 'node:path';
const here = import.meta.dirname, more = process.argv.slice(2);
const run = (f, ...a) => new Promise(r => spawn(process.execPath, [path.join(here, f), ...a, ...more], { stdio: 'inherit' }).on('close', r));
const codes = await Promise.all([run('link.mjs', path.join(here, '../dist/demo.wasm')), run('pages.cjs'), run('socket.mjs')]);
process.exit(codes.some(c => c) ? 1 : 0);
