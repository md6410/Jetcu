/* The way to the ECU through the ESP32: a WebSocket that carries the messages as they are. */
export class Socket {
  constructor() { this.control = false; this.locked = false; this.full = false; }
  open() {
    const ws = this.ws = new WebSocket(`ws://${location.host}/ws`); ws.binaryType = 'arraybuffer';
    ws.onopen = () => this.onstate(true);
    ws.onmessage = e => { if (typeof e.data === 'string') { const m = JSON.parse(e.data); this.full = !!m.full; this.control = !!m.control; this.locked = !!m.locked; this.oncontrol?.(); } else this.onbytes(new Uint8Array(e.data)); };
    ws.onclose = () => { if (this.ws !== ws) return; this.onstate(false); this.control = false; setTimeout(() => this.open(), this.full ? 3000 : 1000); };
  }
  send(bytes) { if (this.ws?.readyState === 1) this.ws.send(bytes); }
  takeControl() { if (this.ws?.readyState === 1) this.ws.send('take'); }
}
