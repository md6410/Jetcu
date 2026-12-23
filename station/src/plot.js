/* One plot with lines, speed ranges and a cross-hair; canvas, one axis. */
/* canvas needs a plain colour, not light-dark(...) */
function css(el, name) {
  const p = el.probe ||= el.appendChild(document.createElement('i'));
  p.hidden = true; p.style.color = `var(${name})`;
  return getComputedStyle(p).color;
}

export function ticks(lo, hi, n) {
  const raw = (hi - lo) / Math.max(n, 1), p = 10 ** Math.floor(Math.log10(raw || 1)), f = raw / p, step = (f > 5 ? 10 : f > 2 ? 5 : f > 1 ? 2 : 1) * p, out = [];
  for (let v = Math.ceil(lo / step - 1e-9) * step; v <= hi + step * 1e-6; v += step) out.push(Math.abs(v) < step * 1e-6 ? 0 : v);
  return out;
}
export const short = v => { const a = Math.abs(v); return a >= 10000 ? +(v / 1000).toFixed(a >= 100000 ? 0 : 1) + 'k' : a >= 100 ? v.toFixed(0) : a >= 1 || a === 0 ? String(+v.toFixed(1)) : String(+v.toFixed(3)); };

export class Plot {
  /* o: { height, x: {min,max,unit,format}, y: {min,max,unit}, onHover, onDrag, label } */
  constructor(o) {
    this.o = o; this.series = []; this.bands = []; this.lines = [];
    this.el = document.createElement('div'); this.el.className = 'plot'; this.el.style.height = (o.height || 180) + 'px';
    this.c = document.createElement('canvas'); this.c.setAttribute('role', 'img'); this.c.setAttribute('aria-label', o.label || '');
    this.tip = document.createElement('div'); this.tip.className = 'tip'; this.tip.hidden = true;
    this.el.append(this.c, this.tip);
    this.ro = new ResizeObserver(() => this.draw()); this.ro.observe(this.el);
    this.c.addEventListener('pointermove', e => this.move(e));
    this.c.addEventListener('pointerleave', () => { if (!this.drag) this.hover(null); });
    this.c.addEventListener('pointerdown', e => {
      const p = this.near(e); if (!o.onDrag || !p) return;
      this.drag = p; this.c.setPointerCapture(e.pointerId); e.preventDefault();
    });
    this.c.addEventListener('pointerup', e => { if (this.drag) { const d = this.drag; this.drag = null; o.onDrag(d.series, d.index, null, true); this.hover(null); } });
    if (o.onDrag) this.c.style.touchAction = 'none';
  }
  set(d) { Object.assign(this, d); this.draw(); }
  range() {
    const { x = {}, y = {} } = this.o;
    let x0 = x.min ?? Infinity, x1 = x.max ?? -Infinity, y0 = y.min ?? Infinity, y1 = y.max ?? -Infinity;
    for (const s of this.series) for (const [a, b] of s.points) {
      if (b === null || !Number.isFinite(b)) continue;
      if (x.min === undefined) x0 = Math.min(x0, a);
      if (x.max === undefined) x1 = Math.max(x1, a);
      y0 = Math.min(y0, b); if (y.fixed !== true) y1 = Math.max(y1, b);
    }
    if (!(x1 > x0)) { x0 = x.min ?? 0; x1 = x0 + 1; }
    if (!(y1 > y0)) { y0 = Number.isFinite(y0) ? y0 : 0; y1 = y0 + (y.span || 1); }
    if (y.min === undefined) { const p = Math.max((y1 - y0) * 0.1, (y.span || 0) / 2); y0 -= p; y1 += p; } else if (y.fixed !== true) y1 += (y1 - y0) * 0.08;
    return [x0, x1, y0, y1];
  }
  sx(v) { const [a, b] = this.r; return this.l + (v - a) / (b - a) * this.w; }
  sy(v) { const [, , a, b] = this.r; return this.t + (1 - (v - a) / (b - a)) * this.hh; }
  draw() {
    const W = this.el.clientWidth, H = this.el.clientHeight;
    if (!W || !H) return;
    const k = devicePixelRatio || 1, c = this.c, g = c.getContext('2d');
    if (c.width !== Math.round(W * k) || c.height !== Math.round(H * k)) { c.width = Math.round(W * k); c.height = Math.round(H * k); }
    g.setTransform(k, 0, 0, k, 0, 0); g.clearRect(0, 0, W, H);
    this.r = this.range(); this.l = 46; this.t = 10; this.w = W - this.l - 12; this.hh = H - this.t - 24;
    const ink = css(this.el, '--dim'), grid = css(this.el, '--line'), [x0, x1, y0, y1] = this.r, fx = this.o.x?.format || short;
    g.font = '12px Vazirmatn, sans-serif'; g.direction = 'ltr'; g.lineWidth = 1;
    g.fillStyle = ink; g.strokeStyle = grid;
    g.textAlign = 'right'; g.textBaseline = 'middle';
    for (const v of ticks(y0, y1, this.hh / 40)) { const y = Math.round(this.sy(v)) + 0.5; g.beginPath(); g.moveTo(this.l, y); g.lineTo(W - 12, y); g.stroke(); g.fillText(short(v), this.l - 7, y); }
    g.textAlign = 'center'; g.textBaseline = 'top';
    const tx = ticks(x0, x1, this.w / 90);
    tx.forEach((v, i) => { const s = fx(v) + (i === tx.length - 1 && this.o.x?.unit ? ' ' + this.o.x.unit : ''), m = g.measureText(s).width / 2; g.fillText(s, Math.min(Math.max(this.sx(v), this.l + m), W - m - 2), H - 17); });
    g.save(); g.beginPath(); g.rect(this.l, this.t - 2, this.w, this.hh + 4); g.clip();
    for (const b of this.bands) {
      const a = this.sx(b.low), z = this.sx(b.high);
      g.globalAlpha = 0.16; g.fillStyle = css(this.el, b.color || '--serious'); g.fillRect(a, this.t, Math.max(z - a, 2), this.hh); g.globalAlpha = 1;
      if (b.name && z - a > 20) { g.fillStyle = ink; g.textAlign = 'center'; g.fillText(b.name, (a + z) / 2, this.t + 2); }
    }
    for (const l of this.lines) {
      g.strokeStyle = css(this.el, l.color || '--critical'); g.setLineDash([5, 4]); g.lineWidth = 1.5; g.beginPath();
      if (l.y !== undefined) { const y = this.sy(l.y); g.moveTo(this.l, y); g.lineTo(W, y); } else { const x = this.sx(l.x); g.moveTo(x, this.t); g.lineTo(x, this.t + this.hh); }
      g.stroke(); g.setLineDash([]);
      if (l.name) { g.fillStyle = ink; g.textAlign = l.y !== undefined ? 'right' : 'left'; g.textBaseline = 'bottom'; g.fillText(l.name, l.y !== undefined ? W - 16 : this.sx(l.x) + 5, l.y !== undefined ? this.sy(l.y) - 2 : this.t + 28); g.textBaseline = 'top'; }
    }
    for (const s of this.series) {
      const col = css(this.el, s.color || '--s1'); g.strokeStyle = g.fillStyle = col; g.lineWidth = 2; g.lineJoin = 'round';
      if (s.dash) g.setLineDash([2, 4]);
      if (s.bars) { const zero = this.sy(Math.max(y0, 0)); for (const [x, y] of s.points) if (y) { const X = this.sx(x), Y = this.sy(y), w = Math.max(this.w / s.points.length - 2, 1); g.fillRect(X - w / 2, Y, w, zero - Y); } }
      else {
        g.beginPath(); let on = false;
        for (const [x, y] of s.points) { if (y === null || !Number.isFinite(y)) { on = false; continue; } const X = this.sx(x), Y = this.sy(y); if (on) g.lineTo(X, Y); else g.moveTo(X, Y); on = true; }
        g.stroke();
      }
      g.setLineDash([]);
      if (s.dots) for (const [x, y] of s.points) if (y !== null) { g.beginPath(); g.arc(this.sx(x), this.sy(y), 6, 0, 7); g.fillStyle = css(this.el, '--panel'); g.fill(); g.beginPath(); g.arc(this.sx(x), this.sy(y), s.drag ? 5 : 4, 0, 7); g.fillStyle = col; g.fill(); }
    }
    if (this.cursor !== undefined && this.cursor !== null) { const x = this.sx(this.cursor); g.strokeStyle = ink; g.lineWidth = 1; g.beginPath(); g.moveTo(x, this.t); g.lineTo(x, this.t + this.hh); g.stroke(); }
    g.restore();
  }
  at(e) { const b = this.c.getBoundingClientRect(), [x0, x1, y0, y1] = this.r || [0, 1, 0, 1]; return [x0 + (e.clientX - b.left - this.l) / this.w * (x1 - x0), y1 - (e.clientY - b.top - this.t) / this.hh * (y1 - y0), e.clientX - b.left, e.clientY - b.top]; }
  near(e) {
    const [, , px, py] = this.at(e); let best = null, d = 24;
    this.series.forEach((s, series) => { if (s.drag) s.points.forEach(([x, y], index) => { const q = Math.hypot(this.sx(x) - px, this.sy(y) - py); if (q < d) { d = q; best = { series, index }; } }); });
    return best;
  }
  move(e) {
    const [x, y] = this.at(e);
    if (this.drag) { this.o.onDrag(this.drag.series, this.drag.index, [x, y], false); return; }
    if (this.o.onDrag) this.c.style.cursor = this.near(e) ? 'grab' : '';
    this.hover(x); this.o.onHover?.(x);
  }
  hover(x) {
    this.cursor = x;
    if (x === null || !this.r || x < this.r[0] || x > this.r[1]) { this.cursor = null; this.tip.hidden = true; this.draw(); if (x === null) this.o.onHover?.(null, true); return; }
    this.show(x);
  }
  show(x) {
    const rows = []; let snap = x;
    for (const s of this.series) {
      let b = null; for (const p of s.points) if (p[1] !== null && (!b || Math.abs(p[0] - x) < Math.abs(b[0] - x))) b = p;
      if (b && Math.abs(b[0] - x) < (this.r[1] - this.r[0]) / 12) { rows.push([s, b[1]]); snap = b[0]; }
    }
    this.cursor = snap; this.draw();
    this.tip.replaceChildren(...[[null, (this.o.x?.format || short)(snap) + ' ' + (this.o.x?.unit || '')], ...rows].map(([s, v]) => {
      const d = document.createElement('div');
      if (s) { const i = document.createElement('i'); i.style.background = `var(${s.color || '--s1'})`; d.append(i, `${s.name || ''} `); const b = document.createElement('b'); b.dir = 'ltr'; b.textContent = `${short(v)} ${s.unit ?? this.o.y?.unit ?? ''}`; d.append(b); } else { d.dir = 'ltr'; d.textContent = v; }
      return d;
    }));
    this.tip.hidden = false;
    const X = this.sx(snap), w = this.tip.offsetWidth; this.tip.style.left = Math.max(0, X + 12 + w > this.el.clientWidth ? X - w - 12 : X + 12) + 'px';
  }
}
