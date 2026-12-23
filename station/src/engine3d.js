/* The engine in 3D, cut open. All shapes are computed here; there are no model files. */
import {
  ACESFilmicToneMapping, AdditiveBlending, BufferAttribute, BufferGeometry, Clock, Color, CylinderGeometry, DirectionalLight, DoubleSide, Group,
  LatheGeometry, LineSegments, Mesh, MeshBasicMaterial, MeshStandardMaterial, PMREMGenerator, PerspectiveCamera, PointLight, Points, RingGeometry,
  Scene, ShaderMaterial, Shape, ShapeGeometry, SphereGeometry, TorusGeometry, TubeGeometry, CatmullRomCurve3, Vector2, Vector3, WebGLRenderer,
} from 'three';
import { OrbitControls } from 'three/examples/jsm/controls/OrbitControls.js';
import { RoomEnvironment } from 'three/examples/jsm/environments/RoomEnvironment.js';
import { EffectComposer } from 'three/examples/jsm/postprocessing/EffectComposer.js';
import { RenderPass } from 'three/examples/jsm/postprocessing/RenderPass.js';
import { UnrealBloomPass } from 'three/examples/jsm/postprocessing/UnrealBloomPass.js';
import { OutputPass } from 'three/examples/jsm/postprocessing/OutputPass.js';

const D = Math.PI / 180, TAU = 2 * Math.PI;
const mix = (a, b, t) => a + (b - a) * t, clamp = (v, a = 0, b = 1) => Math.min(b, Math.max(a, v));
const smooth = (v, a, b) => { const t = clamp((v - a) / (b - a)); return t * t * (3 - 2 * t); };

/* Colour of glowing metal; dark below about 500 C */
export function glow(c, out = new Color()) {
  const t = clamp((c - 500) / 700);
  return out.setRGB(1, mix(0.05, 0.42, t * t), mix(0.005, 0.12, t * t * t)).multiplyScalar(1.7 * t ** 1.5);
}
/* Scale of the temperature view */
export const HEAT = [[0, 0x1b2a49], [150, 0x4b2a6b], [350, 0x9b2f5f], [550, 0xdb5137], [750, 0xf7a035], [950, 0xfdf3b4]];
export function heatColor(c, out = new Color()) {
  let i = 1;
  while (i < HEAT.length - 1 && c > HEAT[i][0]) i++;
  const [a, ca] = HEAT[i - 1], [b, cb] = HEAT[i];
  return out.setHex(ca).lerp(new Color(cb), clamp((c - a) / (b - a)));
}

/* A turned part from a closed outline [[x along the axis, radius], ...]; the axis is local y. */
function turned(outline, from, length, steps = 72) {
  const pts = [...outline, outline[0]].map(([x, r]) => new Vector2(Math.max(r, 0.0001), x));
  const geometries = [new LatheGeometry(pts, Math.max(8, Math.round(steps * length / TAU)), from, length)];
  if (length < TAU - 0.01)
    for (const phi of [from, from + length]) {
      const g = new ShapeGeometry(new Shape(outline.map(([x, r]) => new Vector2(r, x)))), p = g.attributes.position;
      for (let i = 0; i < p.count; i++) { const r = p.getX(i), y = p.getY(i); p.setXYZ(i, r * Math.sin(phi), y, r * Math.cos(phi)); }
      g.computeVertexNormals();
      geometries.push(g);
    }
  return geometries;
}

/* A surface from f(u, v) -> [x, r, angle] */
function surface(nu, nv, f) {
  const pos = [], idx = [];
  for (let i = 0; i <= nu; i++) for (let j = 0; j <= nv; j++) { const [x, r, a] = f(i / nu, j / nv); pos.push(r * Math.sin(a), x, r * Math.cos(a)); }
  for (let i = 0; i < nu; i++) for (let j = 0; j < nv; j++) { const a = i * (nv + 1) + j, b = a + nv + 1; idx.push(a, b, a + 1, b, b + 1, a + 1); }
  const g = new BufferGeometry();
  g.setAttribute('position', new BufferAttribute(new Float32Array(pos), 3));
  g.setIndex(idx); g.computeVertexNormals();
  return g;
}
const bez = (p, t) => { const s = 1 - t; return [0, 1].map(k => s * s * p[0][k] + 2 * s * t * p[1][k] + t * t * p[2][k]); };

/* Blades with a curved wing section between two radii */
function vane({ x0, x1, r0, r1, bend, stagger, thick, twist = 0 }) {
  return surface(20, 5, (u, v) => {
    const w = u * TAU, s = (1 - Math.cos(w)) / 2, side = Math.sin(w) > 0 ? 1 : -1, r = mix(r0, r1, v);
    const t = thick * side * 2.4 * Math.sqrt(s) * (1 - s) * 1.2, st = stagger + twist * v;
    const c = s - 0.5, y = bend * (1 - 4 * c * c) + t;
    const len = x1 - x0;
    return [(x0 + x1) / 2 + c * len, r, (c * Math.tan(st) * len + y) / Math.max(r, 0.3)];
  });
}

/* Way of the air: x, inner and outer radius */
const WAY = [[-3.3, 0.05, 1.15], [-2.7, 0.1, 0.95], [-2.15, 0.27, 0.68], [-1.55, 0.26, 0.55], [-1.2, 0.42, 0.62], [-0.92, 0.85, 0.98], [-0.78, 1.12, 1.24],
  [-0.45, 1.19, 1.27], [0.0, 0.7, 1.2], [0.5, 0.66, 1.08], [0.92, 0.66, 0.96], [1.3, 0.64, 0.95], [1.7, 0.5, 0.92], [2.5, 0.08, 0.72], [3.4, 0.04, 0.8], [4.6, 0.02, 1.0]];

const NOISE = `float h(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
float n(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h(i),h(i+vec2(1,0)),f.x),mix(h(i+vec2(0,1)),h(i+vec2(1,1)),f.x),f.y);}`;

export class Engine3D {
  constructor(box, { quality = 'auto', still = false } = {}) {
    this.box = box;
    const r = this.renderer = new WebGLRenderer({ antialias: true, powerPreference: 'high-performance' });
    r.toneMapping = ACESFilmicToneMapping; r.toneMappingExposure = 0.95;
    box.append(r.domElement);
    this.scene = new Scene();
    const pm = new PMREMGenerator(r);
    this.scene.environment = pm.fromScene(new RoomEnvironment(), 0.03).texture;
    this.scene.environmentIntensity = 0.42;
    this.scene.background = new Color(0x12181b);
    const key = new DirectionalLight(0xe8f2ff, 0.9); key.position.set(-3, 5, 4); this.scene.add(key);
    const rim = new DirectionalLight(0x7fb4c8, 0.8); rim.position.set(2, 2, -5); this.scene.add(rim);
    this.camera = new PerspectiveCamera(30, 1, 0.1, 60);
    this.orbit = new OrbitControls(this.camera, r.domElement);
    Object.assign(this.orbit, { enableDamping: true, enablePan: false, minDistance: 4, maxDistance: 34, maxPolarAngle: 2.6, zoomSpeed: 0.6 });
    this.orbit.target.set(0.25, -0.22, 0);
    this.parts = {}; this.spin = 0; this.flow = 0; this.time = 0; this.explode = 0; this.explodeTo = 0;
    this.temp = { cold: 15, compressor: 15, liner: 15, turbine: 15, nozzle: 15 };
    this.view = 'real'; this.exaggerate = 1; this.still = still; this.fps = 60; this.quality = quality; this.bloomOn = quality !== 'low';
    this.data = { rpm: 0, max: 150000, egt: 15, fuel: 0, air: 15, vib: 0, phase: 0, igniter: false, valve: false, starter: 0, pump: 0, fault: '', idle: 45000 };
    this.build();
    this.composer = new EffectComposer(r);
    this.composer.addPass(new RenderPass(this.scene, this.camera));
    this.bloom = new UnrealBloomPass(new Vector2(256, 256), 0.5, 0.45, 1.0);
    this.composer.addPass(this.bloom); this.composer.addPass(new OutputPass());
    this.clock = new Clock();
    this.sizer = new ResizeObserver(() => this.resize()); this.sizer.observe(box);
    this.resize(true);
  }

  metal(color, rough, heat, extra = {}) {
    const m = new MeshStandardMaterial({ color, metalness: 0.92, roughness: rough, side: DoubleSide, ...extra });
    m.userData = { color: new Color(color), heat, rough, metalness: m.metalness };
    (this.metals ||= []).push(m);
    return m;
  }
  part(name, x, parent = this.body) {
    const g = new Group(); g.userData = { explode: x };
    parent.add(g); (this.groups ||= []).push(g); (this.parts[name] ||= []).push(g);
    return g;
  }

  build() {
    this.shake = new Group(); this.scene.add(this.shake);
    this.body = new Group(); this.body.rotation.z = -Math.PI / 2; this.shake.add(this.body);     /* local y becomes the axis x */
    const cut = [28 * D, 214 * D], full = [0, TAU];
    const alu = this.metal(0xc3c9cc, 0.32, 'cold'), dark = this.metal(0x3b4246, 0.45, 'cold'), steel = this.metal(0x9a9fa3, 0.28, 'liner');
    const hot = this.metal(0x8d8781, 0.42, 'turbine'), nozzle = this.metal(0x9b948c, 0.36, 'nozzle'), liner = this.metal(0x9a917f, 0.5, 'liner');
    const chrome = this.metal(0x9a9fa3, 0.28, 'cold');
    const wheel = this.metal(0xd4d9dc, 0.2, 'compressor'), face = this.metal(0x5d6a70, 0.7, 'cold', { metalness: 0.2 });
    const add = (g, geometry, material) => { const m = new Mesh(geometry, material); g.add(m); return m; };
    const lathe = (g, outline, material, [from, len], faces = face) => { const [a, ...caps] = turned(outline, from, len); add(g, a, material); for (const c of caps) add(g, c, faces); };

    /* inlet with rounded lip */
    const inlet = this.part('inlet', -1.5);
    lathe(inlet, new CatmullRomCurve3([[-2.1, 0.86], [-2.2, 0.79], [-2.16, 0.7], [-1.95, 0.625], [-1.6, 0.575], [-1.35, 0.585], [-1.15, 0.72], [-1.03, 1.02], [-0.98, 1.3], [-1.05, 1.36], [-1.18, 1.2], [-1.32, 0.9], [-1.55, 0.7], [-1.9, 0.72], [-2.02, 0.8]].map(([x, y]) => new Vector3(x, y, 0)), true).getPoints(70).slice(0, -1).map(v => [v.x, v.y]), alu, cut);
    /* starter in front of the shaft, on three struts */
    const starter = this.part('starter', -2.3);
    lathe(starter, [[-2.55, 0], [-2.53, 0.1], [-2.45, 0.19], [-2.32, 0.235], [-1.72, 0.235], [-1.68, 0.2], [-1.68, 0]], dark, full);
    for (let i = 0; i < 5; i++) { const t = new TorusGeometry(0.238, 0.008, 6, 40); t.rotateX(Math.PI / 2); add(starter, t, chrome).position.y = -2.2 + i * 0.1; }
    for (let i = 0; i < 3; i++) add(starter, vane({ x0: -2.0, x1: -1.8, r0: 0.23, r1: 0.67, bend: 0, stagger: 0, thick: 0.025 }), alu).rotation.y = 60 * D + i * TAU / 3;
    this.starterGlow = new MeshBasicMaterial({ color: 0x57c7e8, transparent: true, opacity: 0 });
    const sr = new TorusGeometry(0.236, 0.014, 8, 60); sr.rotateX(Math.PI / 2);
    add(starter, sr, this.starterGlow).position.y = -2.38;

    /* turning parts */
    this.rotor = new Group(); this.body.add(this.rotor);
    const comp = this.part('compressor', -0.75, this.rotor), shaft = this.part('shaft', 0, this.rotor), turb = this.part('turbine', 1.0, this.rotor);
    const hub = [[-1.62, 0.2], [-1.3, 0.22], [-0.86, 1.0]], tip = [[-1.52, 0.55], [-1.18, 0.56], [-0.97, 1.0]];
    const back = [];
    for (let i = 0; i <= 14; i++) back.push(bez(hub, i / 14));
    lathe(comp, [[-1.62, 0], ...back, [-0.82, 1.0], [-0.78, 0.5], [-0.72, 0.18], [-0.72, 0]], wheel, full);
    lathe(comp, [[-1.67, 0], [-1.67, 0.1], [-1.6, 0.13], [-1.6, 0]], chrome, full);
    const N = 9;
    for (let i = 0; i < 2 * N; i++) {
      const start = i % 2 ? 0.38 : 0;
      for (const side of [-1, 1])
        add(comp, surface(18, 6, (u, v) => {
          const t = mix(start, 1, u), h = bez(hub, t), s = bez(tip, t), r = mix(h[1], s[1], v);
          const wrap = -1.0 * (1 - t) ** 2 * mix(0.55, 1, v) - 0.45 * t * t;
          return [mix(h[0], s[0], v), r, wrap + side * 0.011 * (1.4 - v) / Math.max(r, 0.35)];
        }), wheel).rotation.y = i * Math.PI / N;
    }
    lathe(shaft, [[-0.75, 0], [-0.75, 0.13], [-0.6, 0.13], [-0.58, 0.16], [0.85, 0.16], [0.87, 0.13], [1.55, 0.13], [1.55, 0]], this.metal(0xaeb4b8, 0.18, 'cold'), full);
    lathe(turb, [[1.16, 0], [1.16, 0.2], [1.22, 0.3], [1.2, 0.55], [1.19, 0.63], [1.41, 0.63], [1.4, 0.55], [1.36, 0.3], [1.44, 0.2], [1.55, 0.17], [1.6, 0.08], [1.6, 0]], hot, full);
    const NT = 25;
    for (let i = 0; i < NT; i++) add(turb, vane({ x0: 1.2, x1: 1.4, r0: 0.62, r1: 0.965, bend: -0.055, stagger: -0.35, twist: -0.4, thick: 0.03 }), hot).rotation.y = i * TAU / NT;
    /* discs that stand for blades too quick to be seen */
    this.blur = [[-1.5, 0.22, 0.54, 'compressor', comp, 0xcfd8dc], [1.42, 0.64, 0.96, 'turbine', turb, 0xcabfae]].map(([x, a, b, , g, c]) => {
      const m = new MeshBasicMaterial({ color: c, transparent: true, opacity: 0, side: DoubleSide, depthWrite: false }), geo = new RingGeometry(a, b, 64);
      geo.rotateX(Math.PI / 2); add(g, geo, m).position.y = x; return m;
    });

    /* fixed inner parts */
    const inner = this.part('bearings', 0);
    lathe(inner, [[-0.62, 0.3], [-0.55, 0.42], [-0.4, 0.4], [-0.3, 0.33], [0.75, 0.33], [0.9, 0.4], [0.95, 0.4], [0.95, 0.27], [-0.62, 0.27]], dark, cut);
    this.bearing = this.metal(0xc9b26a, 0.25, 'cold');
    for (const x of [-0.5, 0.78]) {
      const t = new TorusGeometry(0.215, 0.05, 12, 48); t.rotateX(Math.PI / 2); add(inner, t, this.bearing).position.y = x;
      for (let i = 0; i < 9; i++) { const b = add(inner, new SphereGeometry(0.042, 12, 8), chrome); b.position.set(0.215 * Math.sin(i * TAU / 9), x + 0.05, 0.215 * Math.cos(i * TAU / 9)); }
    }
    const diff = this.part('diffuser', -0.35);
    lathe(diff, [[-0.8, 0.5], [-0.8, 1.02], [-0.8, 1.31], [-0.72, 1.31], [-0.72, 0.42], [-0.62, 0.42], [-0.62, 0.3], [-0.8, 0.3]], alu, cut);
    for (let i = 0; i < 17; i++) {
      const a = (28 + 214 * (i + 0.5) / 17) * D;
      add(diff, surface(8, 1, (u, v) => [mix(-0.98, -0.8, v), mix(1.03, 1.27, u), a + 0.24 * u + (u > 0.02 && u < 0.98 ? 0 : 0)]), alu);
    }
    for (let i = 0; i < 17; i++) add(diff, vane({ x0: -0.72, x1: -0.5, r0: 1.17, r1: 1.3, bend: 0.01, stagger: 0.5, thick: 0.012 }), alu).rotation.y = (28 + 214 * (i + 0.5) / 17) * D;

    /* combustion chamber */
    const can = this.part('combustor', 0.3);
    lathe(can, [[-0.45, 0.7], [-0.52, 0.8], [-0.5, 1.0], [-0.42, 1.1], [0.75, 1.1], [0.92, 0.98], [0.92, 0.96], [0.73, 1.075], [-0.4, 1.075], [-0.47, 0.98], [-0.48, 0.8], [-0.42, 0.72]], liner, cut);
    lathe(can, [[-0.45, 0.55], [0.7, 0.55], [0.92, 0.63], [0.92, 0.615], [0.7, 0.53], [-0.45, 0.53]], liner, cut);
    const holes = new MeshBasicMaterial({ color: 0x0b0a09, side: DoubleSide });
    this.holes = holes;
    for (let row = 0; row < 4; row++) for (let i = 0; i < 14; i++) {
      const a = (32 + 206 * (i + (row % 2) / 2 + 0.25) / 14) * D, c = new CylinderGeometry(0.028 + 0.006 * row, 0.028 + 0.006 * row, 0.03, 14), m = add(can, c, holes);
      m.position.set(1.09 * Math.sin(a), -0.25 + row * 0.27, 1.09 * Math.cos(a)); m.rotation.set(Math.PI / 2, 0, 0); m.rotation.order = 'YXZ'; m.rotation.y = a;
    }
    /* vaporiser sticks and the fuel ring */
    this.fuelRing = new MeshStandardMaterial({ color: 0xb87333, metalness: 0.9, roughness: 0.3, emissive: 0xff8a1e, emissiveIntensity: 0 });
    const ring = new TorusGeometry(0.84, 0.022, 10, 90, 214 * D); ring.rotateX(Math.PI / 2); ring.rotateY(152 * D);
    add(can, ring, this.fuelRing).position.y = 0.82;
    for (let i = 0; i < 9; i++) {
      const a = (36 + 198 * i / 8) * D, c = new CylinderGeometry(0.035, 0.035, 0.75, 12), m = add(can, c, liner);
      m.position.set(0.84 * Math.sin(a), 0.36, 0.84 * Math.cos(a));
    }
    const plug = this.part('igniter', 0.3);
    const pc = add(plug, new CylinderGeometry(0.045, 0.045, 0.55, 14), steel); pc.rotation.z = Math.PI / 2; pc.position.set(1.25, -0.1, 0);
    const pd = add(plug, new CylinderGeometry(0.07, 0.07, 0.14, 6), dark); pd.rotation.z = Math.PI / 2; pd.position.set(1.42, -0.1, 0);

    const casing = this.part('casing', 0.3);
    lathe(casing, [[-0.98, 1.34], [-0.98, 1.42], [-0.9, 1.42], [-0.88, 1.35], [0.88, 1.35], [0.98, 1.29], [1.05, 1.05], [1.05, 1.0], [1.0, 1.0], [0.96, 1.25], [0.86, 1.315], [-0.98, 1.315]], alu, cut);
    for (let i = 0; i < 9; i++) { const a = (36 + 198 * i / 8) * D, b = add(casing, new CylinderGeometry(0.035, 0.035, 0.05, 6), dark); b.position.set(1.385 * Math.sin(a), -1.0, 1.385 * Math.cos(a)); }

    /* guide vanes, turbine ring, exhaust */
    const ngv = this.part('nozzle', 0.65);
    lathe(ngv, [[0.95, 0.98], [1.45, 0.98], [1.45, 1.03], [0.95, 1.03]], hot, cut);
    lathe(ngv, [[0.95, 0.4], [0.95, 0.63], [1.15, 0.63], [1.15, 0.6], [1.0, 0.58], [1.0, 0.4]], hot, cut);
    for (let i = 0; i < 13; i++) add(ngv, vane({ x0: 0.94, x1: 1.14, r0: 0.62, r1: 0.985, bend: 0.05, stagger: 0.6, thick: 0.035 }), hot).rotation.y = (30 + 212 * (i + 0.5) / 13) * D;
    const ex = this.part('exhaust', 1.8);
    lathe(ex, [[1.45, 0.98], [1.8, 0.95], [2.5, 0.72], [2.52, 0.73], [2.5, 0.745], [1.8, 0.975], [1.46, 1.02]], nozzle, cut);
    lathe(ex, [[1.62, 0], [1.62, 0.56], [1.75, 0.55], [2.1, 0.33], [2.42, 0.06], [2.44, 0]], nozzle, full);
    for (let i = 0; i < 3; i++) add(ex, vane({ x0: 1.68, x1: 1.88, r0: 0.5, r1: 0.95, bend: 0, stagger: 0, thick: 0.02 }), nozzle).rotation.y = 75 * D + i * TAU / 3;

    /* fuel pump below, with its pipe */
    const pump = this.part('pump', 0, this.shake);
    const p1 = add(pump, new CylinderGeometry(0.17, 0.17, 0.6, 32), dark); p1.rotation.z = Math.PI / 2; p1.position.set(-0.75, -1.95, 0.2);
    const p2 = add(pump, new CylinderGeometry(0.21, 0.21, 0.24, 32), alu); p2.rotation.z = Math.PI / 2; p2.position.set(-0.33, -1.95, 0.2);
    this.pumpRotor = add(pump, new CylinderGeometry(0.1, 0.1, 0.06, 6), chrome); this.pumpRotor.rotation.z = Math.PI / 2; this.pumpRotor.position.set(-1.07, -1.95, 0.2);
    const way = new CatmullRomCurve3([[-0.2, -1.95, 0.2], [0.35, -1.95, 0.2], [0.75, -1.7, 0.1], [0.82, -1.35, 0], [0.82, -0.84, 0]].map(p => new Vector3(...p)));
    this.pipe = new ShaderMaterial({
      transparent: true, uniforms: { flow: { value: 0 }, on: { value: 0 } },
      vertexShader: 'varying vec2 u;varying vec3 nn;void main(){u=uv;nn=normalize(normalMatrix*normal);gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}',
      fragmentShader: 'uniform float flow,on;varying vec2 u;varying vec3 nn;void main(){float d=smoothstep(.35,.5,abs(fract(u.x*9.-flow)-.5));vec3 c=mix(vec3(.16,.17,.18),mix(vec3(.55,.3,.06),vec3(1.,.66,.2),d),on);gl_FragColor=vec4(c*(.45+.6*abs(nn.z)),.92);}',
    });
    add(pump, new TubeGeometry(way, 60, 0.045, 12), this.pipe);

    this.air(); this.fire(); this.exhaustFlame();
    this.sparkLight = new PointLight(0xbfe0ff, 0, 3); this.sparkLight.position.set(-0.1, -0.95, 0); this.shake.add(this.sparkLight);
    this.fireLight = new PointLight(0xff7a26, 0, 5, 1.6); this.fireLight.position.set(0.3, 0.55, 0.65); this.shake.add(this.fireLight);
  }

  /* Short lines that follow the way of the air */
  air() {
    const n = 520, end = [], seed = [];
    for (let i = 0; i < n; i++) { const s = [Math.random(), Math.random() * TAU, Math.sqrt(Math.random()), Math.random()]; for (const e of [0, 1]) { end.push(e); seed.push(...s); } }
    const g = new BufferGeometry();
    g.setAttribute('position', new BufferAttribute(new Float32Array(n * 6), 3));
    g.setAttribute('end', new BufferAttribute(new Float32Array(end), 1));
    g.setAttribute('seed', new BufferAttribute(new Float32Array(seed), 4));
    this.airMat = new ShaderMaterial({
      transparent: true, depthWrite: false, blending: AdditiveBlending,
      uniforms: { way: { value: WAY.map(w => new Vector3(...w)) }, flow: { value: 0 }, speed: { value: 0 }, heat: { value: 0 }, amount: { value: 0 } },
      vertexShader: `uniform vec3 way[${WAY.length}];uniform float flow,speed,heat;attribute float end;attribute vec4 seed;varying vec4 c;
        void main(){float s=fract(seed.x+flow*(.8+.4*seed.w));float q=clamp(s-end*(.006+.03*speed),0.,1.)*${(WAY.length - 1).toFixed(1)};
        int i=int(min(floor(q),${(WAY.length - 2).toFixed(1)}));vec3 w=mix(way[i],way[i+1],smoothstep(0.,1.,q-float(i)));
        float r=mix(w.y,w.z,seed.z),a=seed.y+3.*smoothstep(.24,.42,s)*(.4+speed)+1.2*smoothstep(.66,.8,s);
        float hot=smoothstep(.5,.6,s)*heat,warm=smoothstep(.27,.42,s)*speed;
        vec3 col=mix(mix(vec3(.35,.75,1.),vec3(.75,.85,.95),warm),vec3(1.,.5,.16),hot);
        c=vec4(col,(1.-end)*smoothstep(0.,.08,s)*(1.-smoothstep(.85,1.,s)));
        gl_Position=projectionMatrix*modelViewMatrix*vec4(w.x,r*cos(a),r*sin(a),1.);}`,
      fragmentShader: 'uniform float amount;varying vec4 c;void main(){gl_FragColor=vec4(c.rgb,c.a*amount);}',
    });
    this.airLines = new LineSegments(g, this.airMat); this.airLines.frustumCulled = false;
    this.shake.add(this.airLines);
  }

  /* Burning gas in the chamber: soft points */
  fire() {
    const n = 620, seed = [];
    for (let i = 0; i < n; i++) seed.push(Math.random(), Math.random() * TAU, Math.random(), Math.random());
    const g = new BufferGeometry();
    g.setAttribute('position', new BufferAttribute(new Float32Array(n * 3), 3));
    g.setAttribute('seed', new BufferAttribute(new Float32Array(seed), 4));
    this.fireMat = new ShaderMaterial({
      transparent: true, depthWrite: false, blending: AdditiveBlending,
      uniforms: { time: { value: 0 }, power: { value: 0 }, size: { value: 300 }, wild: { value: 0 }, dim: { value: 1 } },
      vertexShader: `uniform float time,power,size,wild;attribute vec4 seed;varying float life,keep;
        void main(){life=fract(seed.x+time*(.5+1.6*power)*(.7+.6*seed.w));float stick=floor(seed.y/6.2832*12.)/12.*6.2832+.26;
        float a=mix(stick,seed.y,smoothstep(.0,.7,life))+.35*life;float r=mix(.84,.6+.42*seed.z,smoothstep(.0,.55,life));r=mix(r,.68+.24*seed.z,smoothstep(.7,1.,life));
        float x=-.38+life*(.75+.55*power+wild*.2)+.05*sin(time*9.+seed.w*20.);
        keep=step(seed.w,.25+.85*power);
        vec4 p=modelViewMatrix*vec4(x,r*cos(a),r*sin(a),1.);gl_Position=projectionMatrix*p;gl_PointSize=size*(.09+.19*life)*(.65+.6*power)/-p.z;}`,
      fragmentShader: `uniform float power,dim;varying float life,keep;void main(){float d=length(gl_PointCoord-.5)*2.;float a=pow(max(0.,1.-d),1.7);
        vec3 c=mix(vec3(.45,.6,1.),vec3(1.,.72,.3),smoothstep(0.,.16,life));c=mix(c,vec3(1.,.3,.06),smoothstep(.3,.95,life));
        gl_FragColor=vec4(c,a*keep*dim*.2*smoothstep(0.,.06,life)*(1.-smoothstep(.8,1.,life))*min(1.,power*4.));}`,
    });
    this.firePoints = new Points(g, this.fireMat); this.firePoints.frustumCulled = false; this.shake.add(this.firePoints);
  }

  exhaustFlame() {
    this.plume = new ShaderMaterial({
      transparent: true, depthWrite: false, side: DoubleSide, blending: AdditiveBlending,
      uniforms: { time: { value: 0 }, power: { value: 0 }, wild: { value: 0 } },
      vertexShader: `uniform float time,power,wild;varying vec2 u;varying float f;${NOISE}
        void main(){u=uv;float l=uv.y;vec3 p=position;float w=n(vec2(uv.x*8.,l*3.-time*(5.+4.*power)))-.5;
        p.xz*=1.+w*(.25+.9*wild)*l;p.y=2.2+l*(.6+2.*power+1.4*wild*(.75+.5*n(vec2(time*6.,3.))));
        vec4 q=modelViewMatrix*vec4(p,1.);f=abs(dot(normalize(normalMatrix*vec3(normal.x,0.,normal.z)),normalize(-q.xyz)));gl_Position=projectionMatrix*q;}`,
      fragmentShader: `uniform float time,power,wild;varying vec2 u;varying float f;${NOISE}
        void main(){float l=u.y;float k=n(vec2(u.x*12.,l*4.-time*9.))*.6+n(vec2(u.x*26.,l*9.-time*16.))*.4;
        float a=pow(1.-l,1.6)*smoothstep(0.,.08,l)*pow(f,1.5)*mix(.75,k*1.5,.35+.6*wild);
        vec3 c=mix(vec3(1.,.62,.25),vec3(1.,.22,.05),l);c=mix(c,vec3(.45,.55,1.),.25*(1.-wild)*(1.-l));
        gl_FragColor=vec4(c,a*(power*.55+wild));}`,
    });
    for (const s of [1, 0.62]) {
      const pts = Array.from({ length: 25 }, (_, i) => new Vector2(s * mix(0.7, 0.3, (i / 24) ** 1.3), i / 24));
      const m = new Mesh(new LatheGeometry(pts, 48), this.plume); m.frustumCulled = false; this.body.add(m);
    }
  }

  setView(v) { this.view = v; }
  setExplode(on) { this.explodeTo = on ? 1 : 0; }
  reset() { this.resize(true); }

  resize(home = false) {
    const w = this.box.clientWidth, h = this.box.clientHeight;
    if (!w || !h) return;
    const pr = Math.min(devicePixelRatio || 1, this.quality === 'low' ? 1 : 2);
    this.renderer.setPixelRatio(pr); this.renderer.setSize(w, h); this.composer.setPixelRatio(pr); this.composer.setSize(w, h);
    this.fireMat.uniforms.size.value = h * pr * 1.9;
    this.camera.aspect = w / h; this.camera.updateProjectionMatrix();
    if (home || !this.placed) {
      /* the engine is 5 long and 3 high */
      const t = Math.tan(this.camera.fov * D / 2), dist = Math.max(3.1 / t / this.camera.aspect, 2.3 / t);
      this.camera.position.set(-0.42, 0.36, 0.83).normalize().multiplyScalar(dist).add(this.orbit.target); this.placed = true; this.camera.position.sub(this.orbit.target).multiplyScalar(this.reach || 1).add(this.orbit.target);
    }
  }

  /* Where a part is on the screen, for the labels */
  place(x, y, z) {
    const v = new Vector3(x, y, z); v.x += this.explode * 0; this.shake.localToWorld(v); v.project(this.camera);
    return [(v.x + 1) / 2 * this.box.clientWidth, (1 - v.y) / 2 * this.box.clientHeight];
  }

  set(data) { Object.assign(this.data, data); }

  frame() {
    const dt = Math.min(this.clock.getDelta(), 0.1), d = this.data;
    this.time += dt;
    this.fps += (1 / Math.max(dt, 0.001) - this.fps) * 0.03;
    if (this.quality === 'auto' && this.bloomOn && this.time > 4 && this.fps < 22) { this.bloomOn = false; this.renderer.setPixelRatio(1); }
    const n = clamp(d.rpm / d.max, 0, 1.1), lit = d.valve && d.egt > d.air + 60 ? 1 : 0;

    /* temperatures: only EGT and air are measured, the rest is estimated for the picture */
    const t = this.temp, follow = (k, to, tau) => { t[k] += (to - t[k]) * (1 - Math.exp(-dt / tau)); };
    follow('compressor', d.air + 170 * n * n, 2); follow('turbine', d.egt + (lit ? 90 : 0), 1.2); follow('nozzle', d.egt * 0.93, 1.8);
    follow('liner', d.egt * (lit ? 1.12 : 0.95), 2); follow('cold', d.air + 60 * n, 8);
    const fault = d.fault, pulse = 0.5 + 0.5 * Math.sin(this.time * 6);
    for (const m of this.metals) {
      const u = m.userData, T = t[u.heat];
      if (this.view === 'heat') { m.color.copy(heatColor(T)); m.emissive.copy(m.color); m.emissiveIntensity = 0.12; m.metalness = 0.1; m.roughness = 0.8; }
      else { m.color.copy(u.color); m.emissiveIntensity = 1; glow(T, m.emissive); m.metalness = u.metalness; m.roughness = u.rough; }
    }
    /* a faulty part blinks */
    if (this.marked !== fault) {
      for (const [mesh, mat] of this.saved || []) mesh.material = mat;
      this.saved = []; this.marked = fault;
      if (fault && this.parts[fault]) {
        this.mark ||= new MeshStandardMaterial({ color: 0xff2a3a, emissive: 0xff1428, roughness: 0.5, side: DoubleSide });
        for (const g of this.parts[fault]) g.traverse(o => { if (o.isMesh && o.material.isMeshStandardMaterial) { this.saved.push([o, o.material]); o.material = this.mark; } });
      }
    }
    if (this.mark) this.mark.emissiveIntensity = 0.25 + 1.1 * pulse;

    /* Turning: true up to 90 turns per minute, then compressed, because a screen cannot show more */
    const shown = d.rpm < 90 ? d.rpm / 60 : 1.5 + 2.2 * Math.log10(d.rpm / 90);
    this.spin = (this.spin + shown * dt * TAU) % TAU;
    this.rotor.rotation.y = this.spin;
    const fast = smooth(n, 0.1, 0.6);
    this.blur[0].opacity = 0.34 * fast; this.blur[1].opacity = 0.4 * fast;
    if (this.view !== 'heat') this.blur[1].color.setHex(0xcabfae).lerp(new Color(1, 0.35, 0.1), smooth(t.turbine, 550, 850));
    this.pumpRotor.rotateY(Math.min(d.pump / 600, 12) * dt);
    this.starterGlow.opacity = d.starter > 1 ? 0.55 + 0.4 * pulse : 0;

    this.airMat.uniforms.speed.value = n; this.airMat.uniforms.heat.value = lit * smooth(d.egt, 100, 500);
    this.airMat.uniforms.amount.value = clamp(n * 6) * 0.75;
    this.flow = (this.flow + dt * (0.05 + 0.42 * n) * (n > 0.005 ? 1 : 0)) % 1000; this.airMat.uniforms.flow.value = this.flow;
    this.airLines.visible = n > 0.003;

    this.power = (this.power || 0) + ((lit ? clamp(0.25 + d.fuel) : 0) - (this.power || 0)) * (1 - Math.exp(-dt / 0.25));
    const wild = lit && d.phase >= 2 && d.phase <= 5 ? 1 - smooth(n, 0.06, 0.26) : 0;
    this.wild = (this.wild || 0) + (wild - (this.wild || 0)) * (1 - Math.exp(-dt / 0.3));
    Object.assign(this.fireMat.uniforms.time, { value: this.time }); this.fireMat.uniforms.power.value = this.power; this.fireMat.uniforms.wild.value = this.wild;
    this.fireMat.uniforms.dim.value = this.view === 'heat' ? 0.25 : 1;
    this.firePoints.visible = this.power > 0.01;
    this.plume.uniforms.time.value = this.time; this.plume.uniforms.power.value = this.power * smooth(d.egt, 250, 800); this.plume.uniforms.wild.value = this.wild;
    this.fireLight.intensity = this.power * 14 * (0.85 + 0.15 * Math.sin(this.time * 31) * Math.sin(this.time * 17));
    this.sparkLight.intensity = d.igniter && Math.random() > 0.55 ? 22 : 0;
    this.holes.color.setRGB(1, 0.42, 0.1).multiplyScalar(0.03 + 1.3 * this.power);
    this.fuelRing.emissiveIntensity = d.valve ? 0.5 : 0;
    this.pipe.uniforms.on.value += ((d.valve ? 1 : 0) - this.pipe.uniforms.on.value) * 0.1;
    this.pipe.uniforms.flow.value += d.valve ? dt * (0.4 + 3 * d.fuel) : 0;

    /* the shake is drawn much larger than it is */
    const a = clamp(d.vib * 0.0009 * this.exaggerate, 0, 0.06) * smooth(n, 0.02, 0.1);
    this.shake.position.set(a * 0.25 * Math.sin(this.time * 47), a * Math.sin(this.time * 61), a * Math.cos(this.time * 61));
    this.explode += (this.explodeTo - this.explode) * (1 - Math.exp(-dt * 5));
    for (const g of this.groups) if (g.parent !== this.shake) g.position.y = g.userData.explode * this.explode * 0.85;

    const reach = 1 + 0.42 * this.explode;
    if (Math.abs(reach - (this.reach || 1)) > 0.0005) {
      const o = this.orbit.target; this.camera.position.sub(o).multiplyScalar(reach / (this.reach || 1)).add(o); this.reach = reach;
    }
    this.orbit.update();
    this.bloom.strength = this.view === 'heat' ? 0 : 0.5;
    if (this.bloomOn) this.composer.render(); else this.renderer.render(this.scene, this.camera);
  }
}
