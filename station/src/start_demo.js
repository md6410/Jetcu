import { run } from './main.js'; import { Engine3D } from './engine3d.js'; import { Demo } from './demo.js'; import wasm from 'demo.wasm';
window.station = run(new Demo(wasm), Engine3D);
