// Draws the MSX screen with the picture settings of the Windows version, like its Direct3D 12 driver
// (Win32D3D12.cpp) without HDR. Without WebGL 2 the settings have no effect.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: GPL-2.0-or-later

class Screen {
  constructor(canvas) {
    this.canvas = canvas;
    this.values = {};
    this.picture = null;
    this.seed = 1;
    this.gl = canvas.getContext('webgl2', { alpha: false, antialias: false });
    if (this.gl) {
      this.build();
      canvas.addEventListener('webglcontextlost', e => {
        e.preventDefault();
        this.program = null;
      });
      canvas.addEventListener('webglcontextrestored', () => {
        this.build();
        this.show(this.picture);
      });
    } else {
      this.paint = canvas.getContext('2d', { alpha: false });
    }
  }

  build() {
    const gl = this.gl, program = gl.createProgram();
    for (const [type, text] of [[gl.VERTEX_SHADER, Screen.VERTEX], [gl.FRAGMENT_SHADER, Screen.FRAGMENT]]) {
      const shader = gl.createShader(type);
      gl.shaderSource(shader, text);
      gl.compileShader(shader);
      if (!gl.getShaderParameter(shader, gl.COMPILE_STATUS)) throw new Error(gl.getShaderInfoLog(shader));
      gl.attachShader(program, shader);
    }
    gl.linkProgram(program);
    gl.useProgram(program);
    this.at = {};               // locations of the uniforms by name
    for (let i = gl.getProgramParameter(program, gl.ACTIVE_UNIFORMS) - 1; i >= 0; i--) {
      const { name } = gl.getActiveUniform(program, i);
      this.at[name] = gl.getUniformLocation(program, name);
    }
    this.textures = [0, 1].map(() => {
      const texture = gl.createTexture();
      gl.bindTexture(gl.TEXTURE_2D, texture);
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE);
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
      return { texture, w: 0, h: 0 };
    });
    gl.uniform1i(this.at.texCur, 0);
    gl.uniform1i(this.at.texPrev, 1);
    this.program = program;
  }

  // next: { picture: RGBA buffer, w, h, wide: two texels per dot, interlaced, rate: 50 or 60 }.
  // Returns the previous picture buffer for reuse, or null.
  show(next) {
    if (!next) return null;
    const old = this.picture;
    this.picture = next;
    if (this.program) this.upload(next);
    this.draw();
    return old && old !== next ? old.picture : null;
  }

  // Shows black until the next picture, which is not blended with an earlier one.
  clear() {
    this.picture = null;
    if (!this.gl) {
      this.paint.fillRect(0, 0, this.canvas.width, this.canvas.height);
    } else if (this.program) {
      for (const texture of this.textures) texture.w = 0;
      this.gl.clear(this.gl.COLOR_BUFFER_BIT);
    }
  }

  // The first texture gets the new picture, and the second keeps the one before for blending.
  upload({ picture, w, h }) {
    const gl = this.gl, bytes = new Uint8Array(picture);
    this.textures.reverse();
    const now = this.textures[0];
    gl.activeTexture(gl.TEXTURE0);
    gl.bindTexture(gl.TEXTURE_2D, now.texture);
    if (now.w === w && now.h === h) {
      gl.texSubImage2D(gl.TEXTURE_2D, 0, 0, 0, w, h, gl.RGBA, gl.UNSIGNED_BYTE, bytes);
    } else {
      gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, w, h, 0, gl.RGBA, gl.UNSIGNED_BYTE, bytes);
      Object.assign(now, { w, h });
    }
    this.seed = (this.seed * 13) % 9973;
  }

  // True if the picture settings add noise, which moves even if the picture does not change.
  get noisy() {
    return this.values.filter === 3 || this.values.filter > 4;
  }

  // Setting the size clears the canvas, so it is set only when it changes.
  setSize(width, height) {
    const { canvas } = this;
    if (canvas.width === width && canvas.height === height) return;
    canvas.width = width;
    canvas.height = height;
  }

  draw() {
    const p = this.picture;
    if (!p) return;
    if (!this.gl) {
      this.setSize(p.w, p.h);
      this.paint.putImageData(new ImageData(new Uint8ClampedArray(p.picture), p.w, p.h), 0, 0);
      return;
    }
    if (!this.program) return;
    const toPixels = size => Math.max(1, Math.round(size * (window.devicePixelRatio || 1)));
    const width = toPixels(this.canvas.clientWidth), height = toPixels(this.canvas.clientHeight);
    this.setSize(width, height);
    const gl = this.gl, v = this.values;
    const filter = !v.filter && v.scaling === 3 ? gl.LINEAR : gl.NEAREST;
    this.textures.forEach(({ texture }, i) => {
      gl.activeTexture(gl.TEXTURE0 + i);
      gl.bindTexture(gl.TEXTURE_2D, texture);
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, filter);
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, filter);
    });
    this.setUniforms(width, height);
    gl.viewport(0, 0, width, height);
    gl.drawArrays(gl.TRIANGLE_STRIP, 0, 4);
  }

  setUniforms(width, height) {
    const p = this.picture, v = this.values, [cur, prev] = this.textures;
    const f = (name, ...values) => this.gl['uniform' + values.length + 'f'](this.at[name], ...values);
    const { u0, v0, u1, v1, cu0, cv0, cu1, cv1 } = this.measure(width, height);
    f('uvFrom', u0, v0);
    f('uvTo', u1, v1);
    f('srcUvMin', cu0, cv0);
    f('srcUvMax', cu1, cv1);
    f('texSize', p.w, p.h);
    f('wide', p.wide ? 1 : 0);
    // fine: there are enough pixels for each line of the picture to draw scanlines at the lines of the picture.
    const fine = height / ((v1 - v0) * p.h) >= 2.5;
    f('scanlines', v.scanlines && !p.interlaced ? 1 : 0);
    f('scanDepth', v.scanDepth / 100);
    f('scanBright', v.scanAuto ? 2 : v.scanBright / 100);
    f('scanShape', v.scanShape / 25);
    f('scanFine', fine ? 1 : 0);
    f('scanPeriod', fine ? 1 / p.h : (v1 - v0) / p.h);
    f('scanOffset', fine ? 0 : v0);
    f('blend', v.blend && prev.w === cur.w && prev.h === cur.h ? 1 : 0);
    f('gamma', 1 + (v.gamma - 100) / 500);
    f('brightness', (v.brightness - 100) / 100);
    f('contrast', v.contrast / 100);
    f('saturation', v.saturation / 100);
    f('ghost', v.ghost ? Math.max(1, v.ghostWidth) / p.w : 0);
    f('monitor', v.monitor);
    f('palMode', v.filter);
    f('scaling', v.scaling);
    f('seed', this.seed);
    const [red, green, blue] = new Uint8Array(p.picture, 0, 3);         // the border colour is in the first pixel
    f('border', ...v.border ? [red / 255, green / 255, blue / 255] : [0, 0, 0]);
  }

  // Equivalent of computeUvForRender() in Win32D3D12.cpp. Returns the texture range that the canvas shows (u0 to v1)
  // and the range that remains after cropping (cu0 to cv1).
  measure(width, height) {
    const p = this.picture, v = this.values, dots = p.w / (p.wide ? 2 : 1);
    const crops = [
      [0, 0, 0, 0], [8, 8, 24, 24], [0, 0, 16, 16], [8, 8, 14, 14], [0, 0, 6, 6],
      [v.cropLeft, v.cropRight, v.cropTop, v.cropBottom]
    ];
    const [left, right, top, bottom] = crops[v.crop] ?? crops[0];
    const w = 272 - left - right, h = 240 - top - bottom;       // size after cropping, in dots and lines

    // Width of a dot relative to the height of a line: automatic, stretched, PAL, NTSC and square.
    const ntsc = 1.151, pal = ntsc * 1.2;
    const ratios = [p.rate === 60 ? ntsc : pal, h * width / (w * height), pal, ntsc, 1];
    const ratio = ratios[v.aspect] ?? ntsc;
    let shownWidth = w, shownHeight = h;
    if (w * height * ratio > width * h) shownHeight = height * w * ratio / width;
    else shownWidth = width * h / (height * ratio);

    const span = dots === 288 ? 288 : 272, view = v.crop ? 272 : span;
    const du = 1 / span, dv = 1 / Math.min(240, p.h);           // size of a dot and a line in the texture
    const shiftU = (left - right) / 2 * du, shiftV = (top - bottom) / 2 * dv;
    const box = (columns, lines) => ({
      u0: 0.5 - columns * du / 2 + shiftU,
      u1: 0.5 + columns * du / 2 + shiftU,
      v0: 0.5 - lines * dv / 2 + shiftV,
      v1: 0.5 + lines * dv / 2 + shiftV
    });
    const crop = box(view - left - right, h);
    return {
      ...box(shownWidth, shownHeight),
      cu0: Math.max(0, crop.u0),
      cu1: Math.min(1, crop.u1),
      cv0: Math.max(0, crop.v0),
      cv1: Math.min(1, crop.v1)
    };
  }
}

Screen.VERTEX = `#version 300 es
uniform vec2 uvFrom, uvTo;
out vec2 uv;
void main() {
  vec2 c = vec2(gl_VertexID & 1, gl_VertexID >> 1);
  uv = mix(uvFrom, uvTo, c);
  gl_Position = vec4(c.x * 2.0 - 1.0, 1.0 - c.y * 2.0, 0.0, 1.0);
}`;

Screen.FRAGMENT = `#version 300 es
precision highp float;
precision highp int;
uniform sampler2D texCur, texPrev;
uniform vec2 srcUvMin, srcUvMax, texSize;
uniform vec3 border;
uniform float wide, scanlines, scanDepth, scanBright, scanShape, scanFine, scanPeriod, scanOffset, blend, gamma,
  brightness, contrast, saturation, ghost, monitor, palMode, scaling, seed;
in vec2 uv;
out vec4 result;

vec3 at(int x, int y) { return texelFetch(texCur, ivec2(x, y), 0).rgb; }
vec3 cut(vec3 c, int mask) { return vec3(ivec3(clamp(c, 0.0, 1.0) * 255.0 + 0.5) & mask) / 255.0; }
float noise(int x, int y) {
  float random = fract(sin(dot(vec2(x, y), vec2(12.9898, 78.233)) + seed) * 43758.5453);
  return floor(random * 8.0) / 255.0;
}

// Monitor emulation of the DirectDraw driver. Returns one column of its picture, which has twice the size.
vec3 column(int p, int y, int odd) {
  int mask = palMode > 3.5 ? 0xf0 : 0xfc;
  p = clamp(p, 0, int(texSize.x) - 1);
  vec3 a0 = cut(at(p, y), mask), a1 = cut(at(max(0, p - 1), y), mask), a2 = cut(at(max(0, p - 2), y), mask), sum;
  if (wide > 0.5) {
    bool even = (p & 1) == 0;
    if (palMode < 1.5) sum = even ? a2 * 0.25 + a1 * 0.75 : a1 * 0.75 + a0 * 0.25;
    else if (palMode < 3.5) sum = (a2 + a1 * 2.0 + a0) * 0.25;
    else {
      vec3 a3 = cut(at(max(0, p - 3), y), mask), a4 = cut(at(max(0, p - 4), y), mask);
      sum = even
        ? (a4 + a3 * 4.0 + a2 * 8.0 + a1 * 2.0 + a0) / 16.0
        : (a4 + a3 * 2.0 + a2 * 8.0 + a1 * 4.0 + a0) / 16.0;
    }
  }
  else if (p == 0) return a0;
  else if (palMode < 1.5) sum = odd == 0 ? a1 * 0.75 + a0 * 0.25 : a0;
  else if (palMode < 3.5) sum = odd == 0 ? a1 * 0.75 + a0 * 0.25 : a1 * 0.25 + a0 * 0.75;
  else sum = odd == 0 ? a2 * 0.375 + a1 * 0.5 + a0 * 0.125 : a2 * 0.125 + a1 * 0.5 + a0 * 0.375;
  return cut(sum, mask);
}

void main() {
  bool outside = any(lessThan(uv, srcUvMin)) || any(greaterThanEqual(uv, srcUvMax));
  bool noisy = (palMode > 2.5 && palMode < 3.5) || palMode > 4.5;
  ivec2 last = ivec2(texSize) - 1;
  vec3 color;

  if (outside && palMode < 0.5) {
    color = border;
  } else if (palMode < 0.5) {
    if (scaling > 0.5 && scaling < 2.5) {
      vec2 t = uv * texSize - 0.5, base = floor(t);
      vec2 seam = scaling < 1.5 ? max(fwidth(t), 1e-5) : vec2(0.5);
      vec2 w = clamp((t - base - 0.5) / seam + 0.5, 0.0, 1.0);
      ivec2 a = clamp(ivec2(base), ivec2(0), last), b = clamp(ivec2(base) + 1, ivec2(0), last);
      color = mix(mix(at(a.x, a.y), at(b.x, a.y), w.x), mix(at(a.x, b.y), at(b.x, b.y), w.x), w.y);
    } else {
      color = texture(texCur, uv).rgb;
    }
  } else {
    int row = int(floor(uv.y * texSize.y * 2.0)), y = clamp(row / 2, 0, last.y), before = max(0, y - 1);
    int c2 = int(floor(uv.x * texSize.x * 2.0));
    int p = wide > 0.5 ? int(floor(uv.x * texSize.x)) : c2 / 2, odd = wide > 0.5 ? 0 : c2 & 1;
    int n = clamp(p, 0, last.x);
    if (outside) { n = (p % int(texSize.x) + int(texSize.x)) % int(texSize.x); }
    vec3 now = outside ? cut(border, palMode > 3.5 ? 0xf0 : 0xfc) : column(p, y, odd);
    if ((row & 1) == 1) {
      color = now + (noisy ? noise(n, y) : 0.0);
    } else {
      vec3 above = outside ? now : column(p, before, odd);
      color = mix(now, above + (noisy ? noise(n, before) : 0.0), palMode < 1.5 ? 0.25 : 0.5);
    }
  }
  if (!outside && blend > 0.5) color = (color + texture(texPrev, uv).rgb) * 0.5;
  if (!outside && ghost > 0.0) color = (texture(texCur, vec2(uv.x - ghost, uv.y)).rgb + 3.0 * color) * 0.25;

  if (scanlines > 0.5) {
    float row = (uv.y - scanOffset) / scanPeriod, beam = sin(fract(row) * 3.14159265);
    if (scanFine > 0.5) {
      // Mean beam intensity over the part of the row that the pixel covers.
      float d = abs(dFdy(uv.y)) / scanPeriod, a = row - 0.5 * d, b = row + 0.5 * d;
      if (d >= 1e-3) {
        float ga = floor(a) * 0.6366197724 + (1.0 - cos(3.14159265 * fract(a))) * 0.3183098862;
        float gb = floor(b) * 0.6366197724 + (1.0 - cos(3.14159265 * fract(b))) * 0.3183098862;
        beam = (gb - ga) / d;
      }
    }
    float shape = scanShape > 1e-4 ? pow(clamp(beam, 0.0, 1.0), scanShape) : 1.0;
    color *= pow(max(min(mix(scanDepth, 1.0, shape) * scanBright, 1.0), 0.0), 1.0 / 2.2);
  }
  color = pow(clamp(color, 0.0, 1.0), vec3(gamma));
  color = (color - 0.5) * contrast + 0.5 + brightness;
  color = mix(vec3(dot(color, vec3(0.299, 0.587, 0.114))), color, saturation);
  if (monitor > 0.5) {
    float l = dot(color, vec3(0.299, 0.587, 0.114));
    color = monitor < 1.5 ? vec3(l) : monitor < 2.5 ? vec3(0.0, l, 0.0) : vec3(l, l * 0.69, 0.0);
  }
  result = vec4(clamp(color, 0.0, 1.0), 1.0);
}`;
