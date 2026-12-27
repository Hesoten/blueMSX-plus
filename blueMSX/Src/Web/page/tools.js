// Draws the frames of an ImGui tool window on a canvas with WebGL 2. The frame format is described in WebTool.cpp.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause

class ToolCanvas {
  constructor(canvas) {
    const gl = this.gl = canvas.getContext('webgl2', { alpha: false, antialias: false, depth: false });
    this.canvas = canvas;
    this.textures = new Map();
    if (!gl) return;
    canvas.addEventListener('webglcontextlost', e => {
      e.preventDefault();
      this.lost = true;
    });
    canvas.addEventListener('webglcontextrestored', () => {
      this.lost = false;
      this.textures.clear();
      this.prepare();
      this.onrestored?.();
    });
    this.prepare();
  }

  prepare() {
    const gl = this.gl;
    const program = this.program = gl.createProgram();
    const addShader = (type, text) => {
      const shader = gl.createShader(type);
      gl.shaderSource(shader, text);
      gl.compileShader(shader);
      gl.attachShader(program, shader);
    };
    addShader(gl.VERTEX_SHADER, `#version 300 es
      layout(location=0) in vec2 pos;
      layout(location=1) in vec2 uv;
      layout(location=2) in vec4 colour;
      uniform vec2 size;
      out vec2 at;
      out vec4 tint;
      void main() {
        at = uv;
        tint = colour;
        gl_Position = vec4(pos.x / size.x * 2.0 - 1.0, 1.0 - pos.y / size.y * 2.0, 0, 1);
      }`);
    addShader(gl.FRAGMENT_SHADER, `#version 300 es
      precision mediump float;
      uniform sampler2D image;
      in vec2 at;
      in vec4 tint;
      out vec4 result;
      void main() { result = tint * texture(image, at); }`);
    gl.linkProgram(program);
    gl.useProgram(program);
    this.size = gl.getUniformLocation(program, 'size');
    gl.bindVertexArray(gl.createVertexArray());
    gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer());
    gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, gl.createBuffer());
    // Position, texture coordinates and colour of a vertex, in 20 bytes.
    for (let i = 0; i < 3; i++) gl.enableVertexAttribArray(i);
    gl.vertexAttribPointer(0, 2, gl.FLOAT, false, 20, 0);
    gl.vertexAttribPointer(1, 2, gl.FLOAT, false, 20, 8);
    gl.vertexAttribPointer(2, 4, gl.UNSIGNED_BYTE, true, 20, 16);
    gl.enable(gl.BLEND);
    gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA);
  }

  forget() {
    for (const texture of this.textures.values()) this.gl.deleteTexture(texture);
    this.textures.clear();
    // Without this the last frame is visible when the machine is turned on again.
    this.gl?.disable(this.gl.SCISSOR_TEST);
    this.gl?.clearColor(32 / 255, 32 / 255, 32 / 255, 1);
    this.gl?.clear(this.gl.COLOR_BUFFER_BIT);
  }

  draw(buffer, width, height) {
    const gl = this.gl;
    if (!gl || this.lost) return;
    const words = new Uint32Array(buffer);
    const [textures, commands, vertexBytes, indices, background] = words;
    let at = 5;                 // position in words
    for (let i = 0; i < textures; i++) at = this.updateTexture(buffer, words, at);
    const list = at;
    at += commands * 7;
    // Resized just before drawing, because setting the size clears the canvas.
    if (this.canvas.width !== width || this.canvas.height !== height) {
      this.canvas.width = width;
      this.canvas.height = height;
    }
    gl.viewport(0, 0, width, height);
    gl.uniform2f(this.size, width, height);
    gl.disable(gl.SCISSOR_TEST);
    const [red, green, blue] = [0, 8, 16].map(shift => (background >> shift & 255) / 255);
    gl.clearColor(red, green, blue, 1);
    gl.clear(gl.COLOR_BUFFER_BIT);
    gl.bufferData(gl.ARRAY_BUFFER, new Uint8Array(buffer, at * 4, vertexBytes), gl.STREAM_DRAW);
    gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, new Uint32Array(buffer, at * 4 + vertexBytes, indices), gl.STREAM_DRAW);
    gl.enable(gl.SCISSOR_TEST);
    for (let i = list; i < list + commands * 7; i += 7) {
      const [left, top, right, bottom, texture, count, first] = words.subarray(i, i + 7);
      const x1 = Math.min(right, width), y1 = Math.min(bottom, height);
      if (x1 <= left || y1 <= top) continue;
      gl.scissor(left, height - y1, x1 - left, y1 - top);
      gl.bindTexture(gl.TEXTURE_2D, this.textures.get(texture) ?? null);
      gl.drawElements(gl.TRIANGLES, count, gl.UNSIGNED_INT, first * 4);
    }
  }

  // Creates, changes or deletes the texture described at a position of the frame. Returns the position after it.
  updateTexture(buffer, words, at) {
    const gl = this.gl;
    // The size of the texture, and the rectangle that changes. A width of 0 deletes the texture.
    const [id, fullWidth, fullHeight, x, y, width, height] = words.subarray(at, at + 7);
    at += 7;
    let texture = this.textures.get(id);
    if (!width) {
      gl.deleteTexture(texture);
      this.textures.delete(id);
      return at;
    }
    if (!texture) {
      texture = gl.createTexture();
      this.textures.set(id, texture);
      gl.bindTexture(gl.TEXTURE_2D, texture);
      gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, fullWidth, fullHeight, 0, gl.RGBA, gl.UNSIGNED_BYTE, null);
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR);
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE);
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
    }
    gl.bindTexture(gl.TEXTURE_2D, texture);
    const pixels = new Uint8Array(buffer, at * 4, width * height * 4);
    gl.texSubImage2D(gl.TEXTURE_2D, 0, x, y, width, height, gl.RGBA, gl.UNSIGNED_BYTE, pixels);
    return at + width * height;
  }
}
