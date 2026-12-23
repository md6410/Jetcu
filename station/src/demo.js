/* A transport to the ECU program that runs in this page, with a simulated engine. */
export class Demo {
  constructor(wasm) { this.wasm = wasm; this.demo = true; this.speed = 1; this.control = true; }
  async open() {
    const { instance } = await WebAssembly.instantiate(this.wasm, {});
    this.x = instance.exports;
    this.x.boot(1);
    this.last = performance.now(); this.debt = 0;
    this.onstate(true);
    this.timer = setInterval(() => this.step(), 50);
  }
  step() {
    const now = performance.now();
    this.debt = Math.min(this.debt + (now - this.last) * this.speed / 10, 100 * this.speed);
    this.last = now;
    const n = Math.floor(this.debt);
    this.debt -= n;
    this.steps(n);
  }
  steps(n) {
    for (; n > 0; n -= 10) {
      this.x.run(Math.min(n, 10)); this.collect();
      if ((this.count = (this.count || 0) + 1) % 2 === 0) this.onbeat?.();
    }
  }
  collect() {
    const n = this.x.taken();
    if (n) this.onbytes(new Uint8Array(this.x.memory.buffer, this.x.output(), n).slice());
  }
  send(bytes) {
    if (!this.x) return;
    new Uint8Array(this.x.memory.buffer, this.x.input(), 1024).set(bytes);
    this.x.feed(bytes.length);
    this.collect();
  }
  change(what, value) { this.x?.change(what, value); }
}
