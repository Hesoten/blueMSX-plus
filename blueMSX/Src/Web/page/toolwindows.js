// The Audio Viewer and the Detailed Mixer beside the MSX picture. The worker draws them, tools.js shows the frames,
// and layout.js arranges the panes.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, say, store } from './common.js';
import { RATE, emu, send } from './emu.js';
import { nextZoom } from './rail.js';
import { ctx } from './sound.js';

const DRAG_AFTER = 500;         // time in ms to hold the pointer still before the window is dragged
const OUTSIDE = -1e6;           // position of a pointer that is not on the window

// index: number of the window in the worker. busy: a frame has been requested and has not arrived. held: which kind of
// control the pointer holds. drag: the drag of the window in progress.
const makeTool = (id, index, button) => ({
  id, index, button: $(button), box: $(id), canvas: $(id).querySelector('canvas'),
  on: false, busy: false, askedAt: 0, events: [], held: 0, drag: null, view: null,
  zoom: +store.get(id + 'Zoom', 1) || 1
});
const viewer = makeTool('viewer', 0, 'showViewer');
export const mixer = makeTool('mixer', 1, 'showMixer');
export const tools = [viewer, mixer];

const panes = { screen: $('screenPane'), viewer: viewer.box, mixer: mixer.box };
export const layout = new Layout($('main'), panes, store);
// Choosing a layout opens both windows if neither is open.
layout.fill(document.querySelector('[data-thumbs]'), () => {
  if (tools.some(tool => tool.on)) return;
  for (const tool of tools) showTool(tool, true);
});

export function showTool(tool, on) {
  tool.on = on;
  tool.box.hidden = !on;
  tool.events = [];
  tool.button.setAttribute('aria-pressed', on);
  store.set(tool.id, on ? '1' : '');
  layout.place();
  if (on && !tool.view) {
    tool.view = new ToolCanvas(tool.canvas);
    // A restored WebGL context has lost its textures, so the window is reopened to send them again.
    tool.view.onrestored = () => {
      sendShow(tool, false);
      if (tool.on) sendShow(tool, true);
    };
    if (!tool.view.gl) say(T('このブラウザは WebGL 2 に対応していないため、表示できません'));
  }
  if (!on) tool.view?.forget();
  sendShow(tool, on);
}
const sendShow = (tool, on) => send({ do: 'show', tool: tool.index, on });

// Numbers of the open windows, for a new worker.
export const openTools = () => tools.filter(tool => tool.on).map(tool => tool.index);

// Clears the windows when the worker has ended.
export function forgetTools() {
  for (const tool of tools) {
    tool.view?.forget();
    tool.busy = false;
    tool.events = [];
  }
}

/* ---- frames ---- */
// Requests the next frame of each open window, together with the input since the last one.
export function askTools() {
  const now = performance.now();
  for (const tool of tools) {
    if (!tool.on || tool.busy || !emu.worker || !tool.view.gl) continue;
    if (document.hidden || now - tool.askedAt < 15) continue;
    const box = tool.canvas.getBoundingClientRect(), dpr = devicePixelRatio || 1;
    const w = Math.round(box.width * dpr), h = Math.round(box.height * dpr);
    if (w < 1 || h < 1) continue;
    tool.busy = true;
    tool.askedAt = now;
    // Safari keeps reporting the latency of AirPlay, about 2 seconds, after it is turned off.
    const output = ctx?.outputLatency || 0;
    const latency = (ctx?.baseLatency || 0) + (output > 1 ? 0 : output);
    send({
      do: 'tool', tool: tool.index, w, h, scale: dpr * tool.zoom, events: tool.events,
      late: Math.round(latency * RATE)
    });
    tool.events = [];
  }
}

export function gotTool(d) {
  const tool = tools[d.tool];
  tool.busy = false;
  tool.held = d.held;
  if (d.buffer && tool.on && emu.power) tool.view.draw(d.buffer, d.w, d.h);
}

/* ---- input ---- */
// Sends the pointer to the controls of the window. button: 1 for press, 0 for release and -1 for move.
function pointAt(tool) {
  const { canvas } = tool;
  let finger = null;
  const add = (e, button) => {
    if (tool.drag) return;
    const box = canvas.getBoundingClientRect(), dpr = devicePixelRatio || 1;
    const x = (e.clientX - box.left) * dpr, y = (e.clientY - box.top) * dpr;
    const last = tool.events.at(-1);
    if (last && last.button === -1 && button === -1) tool.events.pop();
    tool.events.push({ x, y, button, touch: e.pointerType === 'touch' ? 1 : 0 });
  };
  canvas.addEventListener('touchstart', e => e.preventDefault(), { passive: false });
  canvas.addEventListener('contextmenu', e => e.preventDefault());
  canvas.onpointerdown = e => {
    if (finger !== null || e.button) return;
    finger = e.pointerId;
    canvas.setPointerCapture(finger);
    add(e, 1);
  };
  canvas.onpointermove = e => { if (finger === null || e.pointerId === finger) add(e, -1); };
  canvas.onpointerup = canvas.onpointercancel = e => {
    if (e.pointerId !== finger) return;
    finger = null;
    add(e, 0);
  };
  canvas.onpointerleave = () => {
    if (finger === null) tool.events.push({ x: OUTSIDE, y: OUTSIDE, button: -1, touch: 0 });
  };
  canvas.addEventListener('wheel', e => {
    e.preventDefault();
    const unit = e.deltaMode ? 1 / 3 : 1 / 100;
    tool.events.push({ wheel: true, x: -e.deltaX * unit, y: -e.deltaY * unit });
  }, { passive: false });
}

// Holding the pointer still starts dragging the window to another place on the page.
function dragWindow(tool) {
  const area = tool.box.querySelector('.area');
  let press = null;
  // A held scroll bar (held 2) prevents dragging in both windows. Any other held control (held 1) prevents it in the
  // mixer.
  const controlHeld = () => emu.power && tool.held > (tool === mixer ? 0 : 1);
  const start = () => {
    if (!tool.on || controlHeld()) {
      press = null;
      return;
    }
    // Releases the pointer outside the window, so that no control is clicked.
    tool.events = [{ x: OUTSIDE, y: OUTSIDE, button: 0, touch: 1 }];
    tool.drag = layout.grab(tool.id, press.x, press.y);
  };
  const end = good => {
    clearTimeout(press?.timer);
    press = null;
    tool.drag?.end(good);
    tool.drag = null;
  };
  area.addEventListener('touchstart', e => e.preventDefault(), { passive: false });
  area.addEventListener('pointerdown', e => {
    if (press || tool.drag || e.button) return;
    if (e.target !== tool.canvas) area.setPointerCapture(e.pointerId);
    press = { id: e.pointerId, x: e.clientX, y: e.clientY, timer: setTimeout(start, DRAG_AFTER) };
  });
  area.addEventListener('pointermove', e => {
    if (e.pointerId !== press?.id) return;
    if (tool.drag) tool.drag.to(e.clientX, e.clientY);
    else if (Math.hypot(e.clientX - press.x, e.clientY - press.y) > 8) end(false);
  });
  area.addEventListener('pointerup', e => { if (e.pointerId === press?.id) end(true); });
  area.addEventListener('pointercancel', e => { if (e.pointerId === press?.id) end(false); });
}

for (const tool of tools) {
  pointAt(tool);
  dragWindow(tool);
  const showZoom = () => tool.box.style.setProperty('--zoom', tool.zoom);
  for (const button of document.querySelectorAll(`[data-of=${tool.id}]`)) {
    button.onclick = () => {
      tool.zoom = nextZoom(tool.zoom, +button.dataset.zoom);
      store.set(tool.id + 'Zoom', tool.zoom);
      showZoom();
    };
  }
  showZoom();
  tool.button.onclick = () => showTool(tool, !tool.on);
}
