/* Both tests of the station. Needs a build first. */
import { spawnSync } from 'node:child_process';
import path from 'node:path';
const here = import.meta.dirname;
const bad = [['link.mjs', path.join(here, '../dist/demo.wasm')], ['pages.cjs']].filter(([f, ...a]) => spawnSync(process.execPath, [path.join(here, f), ...a, ...process.argv.slice(2)], { stdio: 'inherit' }).status);
process.exit(bad.length ? 1 : 0);
