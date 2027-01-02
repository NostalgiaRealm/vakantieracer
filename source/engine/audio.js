// The sound of the game. The engine mixes it (a2_mix in port/web/platform/platform.c); this asks for
// a little more than is playing, at the rate of the speakers, and hands it to the audio thread.
const AHEAD_S = 0.06; // of sound that waits; longer makes the engine sound lag behind the pedal

export class Audio {
  /** moduleUrl: the address of speaker.js. mix(frames): stereo floats, or null without a mixer; rate(): its rate, 0 without. */
  constructor(moduleUrl, { mix, rate }) {
    this.mix = mix;
    this.rate = rate;
    this.ready = 0;
    this.phase = 0;
    this.tail = [0, 0, 0, 0];
    this.paused = false;
    this.volume = 1;
    this.muted = false;
    this.ahead = AHEAD_S;
    const Context = globalThis.AudioContext || globalThis.webkitAudioContext;
    try {
      this.context = Context ? new Context({ latencyHint: 'interactive' }) : null;
    } catch {
      this.context = null;
    }
    if (!this.context) return;
    this.gain = this.context.createGain();
    this.gain.connect(this.context.destination);
    this.starting = this.context.audioWorklet.addModule(moduleUrl).then(() => {
      this.node = new AudioWorkletNode(this.context, 'speaker', { numberOfInputs: 0, outputChannelCount: [2] });
      this.node.port.onmessage = ({ data }) => { this.ready = data + this.sentSince; this.sentSince = 0; this.fill(); };
      this.sentSince = 0;
      this.node.connect(this.gain);
      this.setMaster(this.volume, this.muted);
    }).catch((e) => console.warn(`no sound: ${e}`));
  }

  /** Browsers start the sound only after the player did something. */
  unlock() {
    if (this.context && !this.paused && this.context.state !== 'running') this.context.resume().catch(() => {});
  }

  setMaster(volume, muted) {
    this.volume = volume;
    this.muted = muted;
    if (this.gain) this.gain.gain.value = muted ? 0 : volume;
  }

  pause(on) {
    this.paused = on;
    if (this.context) (on ? this.context.suspend() : this.context.resume()).catch(() => {});
  }

  /** Called for every block that was played and for every picture. */
  fill() {
    if (!this.node || this.paused || this.context.state !== 'running') return;
    const rate = this.rate();
    const target = Math.round(this.context.sampleRate * this.ahead);
    while (rate && this.ready < target) {
      const step = rate / this.context.sampleRate;
      const n = 256;
      const need = Math.ceil(this.phase + n * step);
      const fresh = need > 0 ? this.mix(need) : new Float32Array(0);
      if (!fresh) return;
      const out = new Float32Array(n * 2);
      // Between the samples, in a line; tail has the last two frames of before.
      const at = (i, c) => (i < 0 ? this.tail[(i + 2) * 2 + c] : fresh[i * 2 + c]);
      for (let i = 0; i < n; i++) {
        const p = this.phase + i * step - 1;
        const a = Math.floor(p);
        const t = p - a;
        for (let c = 0; c < 2; c++) out[i * 2 + c] = at(a, c) * (1 - t) + (t ? at(a + 1, c) * t : 0);
      }
      this.phase += n * step - need;
      const kept = [at(need - 2, 0), at(need - 2, 1), at(need - 1, 0), at(need - 1, 1)];
      this.tail = kept;
      this.onblock?.(out);
      this.node.port.postMessage(out, [out.buffer]);
      this.ready += n;
      this.sentSince += n;
    }
  }
}
