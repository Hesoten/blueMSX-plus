// Status lamps of the machine below the picture.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause

class Leds {
  // In display order. bit: bit in webLamps(). fitted: whether the machine has the lamp. access: the lamp shows drive
  // access and stays for HOLD_ACCESS ms after a change, where the others stay for HOLD ms.
  static ROWS = [
    { label: 'CAPS', bit: 1, fitted: () => true },
    { label: 'KANA', bit: 2, fitted: () => true },
    { label: 'PAUSE', bit: 16, fitted: machine => machine.turboR },
    { label: 'TURBO', bit: 32, fitted: machine => machine.turboR },
    { label: 'FDD', bit: 4, fitted: machine => machine.floppy, access: true },
    { label: 'HDD/SD', bit: 8, fitted: machine => machine.hard, access: true },
    { label: 'CAS', bit: 64, fitted: machine => machine.tape, access: true }
  ];
  static HOLD = 5000;
  static HOLD_ACCESS = 2000;
  static FADE = 1070;           // time in ms for fading out
  static STEPS = 16;            // steps of the opacity

  // canvas and picture are inside stage. controls() returns the other elements that may be over stage.
  constructor(canvas, stage, picture, controls) {
    Object.assign(this, { canvas, stage, picture, controls, mode: 'fade', lit: 0, rows: [], drawn: '' });
    canvas.hidden = true;
  }

  start(machine) {
    this.rows = Leds.ROWS.filter(row => row.fitted(machine)).map(row => ({ ...row, changed: -Infinity }));
    this.lit = 0;
  }

  stop() {
    this.rows = [];
  }

  // Also shows the lamps once, so that the effect of the new mode is visible.
  setMode(mode) {
    this.mode = mode;
    for (const row of this.rows) row.changed = performance.now();
  }

  show(bits) {
    const now = performance.now();
    for (const row of this.rows) if ((bits ^ this.lit) & row.bit) row.changed = now;
    this.lit = bits;
  }

  // Returns the opacity of a lamp from 0 to STEPS.
  strength(row, now) {
    if (this.mode !== 'fade') return this.mode === 'on' ? Leds.STEPS : 0;
    if (row.access && this.lit & row.bit) return Leds.STEPS;
    const fadeAt = row.changed + (row.access ? Leds.HOLD_ACCESS : Leds.HOLD);
    const left = 1 - (now - fadeAt) / Leds.FADE;
    return Math.ceil(Math.min(1, Math.max(0, left)) * Leds.STEPS);
  }

  draw() {
    this.keepRoom();
    const now = performance.now(), strengths = this.rows.map(row => this.strength(row, now));
    const any = strengths.some(Boolean);
    this.canvas.hidden = !any;
    if (!any) {
      this.drawn = '';
      return;
    }

    const room = this.room(), state = JSON.stringify([strengths, this.lit, room, devicePixelRatio]);
    if (state === this.drawn) return;
    this.drawn = state;
    const place = this.place(room), { left, top, width, height } = place;
    this.canvas.width = width;
    this.canvas.height = height;
    for (const [name, pixels] of Object.entries({ left, top, width, height })) {
      this.canvas.style[name] = pixels / devicePixelRatio + 'px';
    }
    // Lamps over the picture get a dark background, because the picture may be bright.
    this.paint(place, strengths, Leds.overlap(room.picture, [left, top, left + width, top + height]));
  }

  // Whether two rectangles [left, top, right, bottom] overlap.
  static overlap(a, b) {
    return a[0] < b[2] && b[0] < a[2] && a[1] < b[3] && b[1] < a[3];
  }

  paint({ unit, size, dot, pad, text, at, wide, high, line }, strengths, plate) {
    const g = this.canvas.getContext('2d');
    g.font = this.font(size);
    this.rows.forEach(({ label, bit }, i) => {
      const x = at[i], y = Math.floor(i / line) * high, middle = y + unit / 2, on = this.lit & bit;
      g.globalAlpha = strengths[i] / Leds.STEPS;
      if (plate) {
        g.fillStyle = 'rgb(27 29 33/.72)';
        g.beginPath();
        g.roundRect(x, y, wide[i], unit, unit / 2);
        g.fill();
      }
      const offColor = plate ? '#6d727b' : '#565a62';
      g.fillStyle = on ? '#b5302a' : offColor;
      g.beginPath();
      g.arc(x + pad + dot / 2, middle, dot / 2, 0, 2 * Math.PI);
      g.fill();
      g.fillStyle = on ? '#f3f1ec' : '#a3a9b3';
      g.fillText(label, x + text, middle + size * 0.36);          // the cap height is 0.72 of the font size
    });
  }

  // Returns [left, top, right, bottom] of the stage, the picture and each visible control, in device pixels relative
  // to the stage.
  room() {
    const origin = this.stage.getBoundingClientRect();
    const box = element => {
      const { left, top, right, bottom } = element.getBoundingClientRect();
      return [left - origin.left, top - origin.top, right - origin.left, bottom - origin.top]
        .map(pixels => Math.round(pixels * devicePixelRatio));
    };
    const isVisible = element =>
      element.offsetWidth && element.offsetHeight && getComputedStyle(element).visibility !== 'hidden';
    const controls = [...this.controls()].filter(isVisible).map(box);
    return { stage: box(this.stage), picture: box(this.picture), controls };
  }

  font(size) {
    this.family ??= getComputedStyle(this.canvas).fontFamily;
    return `500 ${size}px ${this.family}`;
  }

  // Returns the sizes for drawing with a number of lamps side by side (line), and the total width and height. The
  // font is at least 11 CSS pixels so that it is readable on a phone.
  sizes(unit, line) {
    const size = Math.round(Math.max(unit * 0.62, 11 * devicePixelRatio));
    const dot = Math.round(size * 0.62), pad = Math.round(unit * 0.4);
    const g = this.canvas.getContext('2d');
    g.font = this.font(size);
    const text = pad + dot + Math.round(size * 0.45), next = Math.round(unit * 0.2), high = Math.round(unit * 1.15);
    const wide = this.rows.map(row => text + Math.ceil(g.measureText(row.label).width) + pad);
    const widest = Math.max(...wide);
    // The lamps are aligned in columns when there is more than one row.
    const lines = Math.ceil(this.rows.length / line), at = [];
    for (let i = 0; i < wide.length; i++) {
      const besideLast = i ? at[i - 1] + wide[i - 1] + next : 0;
      at.push(lines > 1 ? i % line * (widest + next) : besideLast);
    }
    const width = Math.max(...at.map((x, i) => x + wide[i])), height = unit + (lines - 1) * high;
    return { unit, size, dot, pad, text, at, wide, line, high, width, height };
  }

  // Height of a lamp in device pixels.
  unit() {
    return Math.round(Math.max(Math.min(innerWidth, innerHeight) * 683 / 32768, 16) * devicePixelRatio);
  }

  // Sets --lamp to the height of one row of lamps with a small gap on both sides, or to 0 when the lamps are off.
  keepRoom() {
    const unit = this.unit(), high = this.mode === 'off' || !this.rows.length ? 0 : unit + 2 * (unit >> 2);
    const now = Math.ceil(high / devicePixelRatio) + 'px';
    if (this.kept === now) return;
    this.kept = now;
    this.stage.style.setProperty('--lamp', now);
  }

  // Returns the first position with enough room: at the bottom of the left margin, below the picture, above the
  // controls in the left margin, on the picture, or in a column below it. If all controls are below the picture, the
  // place below it is tried first. Smaller gaps to the edge are tried before the next position.
  place({ stage: [, , stageWidth, stageHeight], picture, controls }) {
    const unit = this.unit(), gaps = [unit, unit >> 1, unit >> 2];
    const all = this.rows.length, half = Math.ceil(all / 2);
    const isFree = (left, top, { width, height }, end = stageWidth) => {
      const right = left + width, bottom = top + height;
      return left >= 0 && top >= 0 && right <= end && bottom <= stageHeight
        && !controls.some(control => Leds.overlap(control, [left, top, right, bottom]));
    };

    // tops(gap, height) returns the positions to try, in this order.
    const inMargin = tops => {
      for (const line of [all, half, 1]) {
        for (const gap of gaps) {
          const size = this.sizes(unit, line);
          const top = tops(gap, size.height).find(y => isFree(gap, y, size, picture[0]));
          if (top !== undefined) return { ...size, left: gap, top };
        }
      }
      return null;
    };

    const start = Math.max(0, picture[0]), bottom = Math.min(stageHeight, picture[3]);
    const controlEnds = controls.map(control => control[2]).sort((a, b) => a - b);
    // Below the picture, or on it at its bottom.
    const alongPicture = (line, onPicture) => {
      for (const ends of [[0], controlEnds]) {
        for (const gap of gaps) {
          const size = this.sizes(unit, line);
          const top = onPicture ? bottom - gap - size.height : bottom + (unit >> 2);
          const left = ends.map(x => Math.max(start, x) + gap).find(x => isFree(x, top, size));
          if (left !== undefined) return { ...size, left, top };
        }
      }
      return null;
    };

    const aboveControls = (gap, height) => controls.map(control => control[1] - gap - height).sort((a, b) => b - a);
    const belowPicture = () => alongPicture(all, false) ?? alongPicture(half, false);
    const controlsBelow = controls.length > 0 && controls.every(control => control[1] >= bottom);
    const found = (controlsBelow ? belowPicture() : null)
      ?? inMargin((gap, height) => [stageHeight - gap - height])
      ?? belowPicture()
      ?? inMargin(aboveControls)
      ?? alongPicture(all, true) ?? alongPicture(1, false);
    if (found) return found;
    const size = this.sizes(unit, 1);
    return { ...size, left: start + unit, top: bottom - unit - size.height };
  }
}
