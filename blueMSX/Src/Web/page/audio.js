// Plays the samples from the emulator worker and reports how many were played, which paces the emulation.
// Loaded as an AudioWorklet module, and as a plain script for the ScriptProcessor fallback.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause

const FADE = 1024;              // output frames of a fade, because a sudden stop or start is heard as a click

class Feed {
  constructor(port, step) {
    this.port = port;
    this.step = step;              // source frames per output frame
    this.size = 1 << 16;
    this.left = new Float32Array(this.size);
    this.right = new Float32Array(this.size);
    this.got = 0;                  // frames received
    this.pos = 0;                  // frames played, may be fractional
    this.wait = 1;                 // frames to buffer before playback starts
    this.dry = true;
    this.held = false;             // stops the playback until it is false again
    this.over = false;             // stops the playback permanently
    this.volume = 0;
    this.lastLeft = 0;
    this.lastRight = 0;
    this.quietFrom = 0;            // the machine is paused or rewinds in the frames from quietFrom to quietTo
    this.quietTo = 0;              // Infinity while the end is unknown
    this.gaps = 0;
    this.calls = 0;
    port.onmessage = e => this.receive(e.data);
  }

  receive(d) {
    if (d.wait) this.wait = d.wait;
    if (!d.pcm) return;
    const pcm = d.pcm, mask = this.size - 1;
    if (d.quiet !== (this.quietTo === Infinity)) {
      if (d.quiet) this.quietFrom = this.got;
      this.quietTo = d.quiet ? Infinity : this.got;
    }
    for (let i = 0; i < pcm.length; i += 2) {
      const at = this.got++ & mask;
      this.left[at] = pcm[i] / 32768;
      this.right[at] = pcm[i + 1] / 32768;
    }
  }

  fill(left, right) {
    const mask = this.size - 1;
    if (this.dry && this.got - this.pos >= this.wait) this.dry = false;
    for (let i = 0; i < left.length; i++) {
      const at = Math.floor(this.pos), empty = at + 1 >= this.got, stopped = this.held || this.over;
      if (empty && !stopped && !this.dry) {
        this.dry = true;
        this.gaps++;
      }
      // Output frames until the machine is quiet. The volume has to be 0 by then.
      const end = this.pos < this.quietTo ? (this.quietFrom - this.pos) / this.step : Infinity;
      if (stopped || this.dry || end < FADE) {
        this.volume = Math.max(0, this.volume - Math.max(1 / FADE, this.volume / Math.max(1, end)));
      } else {
        this.volume = Math.min(1, this.volume + 1 / FADE);
      }
      // The samples continue during a fade. If there are none, the last one is repeated.
      if (!empty && !this.dry && !(stopped && !this.volume)) {
        const part = this.pos - at, a = at & mask, b = at + 1 & mask;
        this.lastLeft = this.left[a] + (this.left[b] - this.left[a]) * part;
        this.lastRight = this.right[a] + (this.right[b] - this.right[a]) * part;
        this.pos += this.step;
      }
      left[i] = this.lastLeft * this.volume;
      right[i] = this.lastRight * this.volume;
    }
    if (left.length > 256 || ++this.calls & 1) {
      this.port.postMessage({ played: Math.floor(this.pos), gaps: this.gaps });
    }
  }
}

if (globalThis.registerProcessor) {
  registerProcessor('feed', class extends AudioWorkletProcessor {
    constructor(options) {
      super();
      // The first message has the port of the worker, the others have new values for held or over.
      this.port.onmessage = e => {
        if (e.data.port) this.feed = new Feed(e.data.port, options.processorOptions.step);
        else Object.assign(this.feed, e.data);
      };
    }

    process(inputs, outputs) {
      const out = outputs[0];
      if (this.feed) this.feed.fill(out[0], out[1] || out[0]);
      return !this.feed?.over || this.feed.volume > 0;
    }
  });
}
