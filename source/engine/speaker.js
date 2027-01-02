// Runs in the audio thread and plays what the page sends. Loaded as an AudioWorklet module.
class Speaker extends AudioWorkletProcessor {
  constructor() {
    super();
    this.queue = [];
    this.at = 0;
    this.ready = 0; // frames
    this.last = [0, 0];
    this.port.onmessage = ({ data }) => {
      if (data === 'clear') {
        this.queue = [];
        this.at = 0;
        this.ready = 0;
        return;
      }
      this.queue.push(data);
      this.ready += data.length / 2;
    };
  }

  process(inputs, [out]) {
    const [left, right = left] = out;
    for (let i = 0; i < left.length; i++) {
      const block = this.queue[0];
      if (!block) {
        // Nothing left: fade, a sudden silence would click.
        this.last[0] *= 0.99;
        this.last[1] *= 0.99;
      } else {
        this.last[0] = block[this.at++];
        this.last[1] = block[this.at++];
        this.ready--;
        if (this.at >= block.length) {
          this.queue.shift();
          this.at = 0;
        }
      }
      left[i] = this.last[0];
      right[i] = this.last[1];
    }
    this.port.postMessage(this.ready);
    return true;
  }
}
registerProcessor('speaker', Speaker);
