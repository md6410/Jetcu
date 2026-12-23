import { run } from './main.js'; import { Engine3D } from './engine3d.js'; import { Socket } from './socket.js';
window.station = run(new Socket(), Engine3D);
