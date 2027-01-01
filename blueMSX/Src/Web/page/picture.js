// The MSX picture, the lamps below it and the screenshot. screen.js draws the picture and leds.js the lamps.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, say } from './common.js';
import { emu } from './emu.js';
import { askTools } from './toolwindows.js';
import { pollPads } from './pads.js';

export const view = $('view');
export const screen = new Screen(view);
export const leds = new Leds($('leds'), $('stage'), $('frame'), () =>
  document.querySelectorAll('#pad,#shots,.quick'));

let latest = null;              // picture from the worker that is not shown yet
let shownAt = 0;                // time of the last new picture
let settled = true;             // the last picture has been shown twice
let redraw = false, shooting = false;

let frameQueued = false; // to control draw after come back from VR to avoid duplicated draws
export function scheduleDraw() {
  if (!frameQueued && !window.msxInVrMode) {
    frameQueued = true;
    requestAnimationFrame(draw);
  }
}

export const drawAgain = () => { redraw = true; };

// Must be called whenever the screen without a machine is shown, so that the old picture is not seen after it.
export function forgetPicture() {
  latest = null;
  screen.clear();
}

export function takeScreenshot() {
  shooting = true;
}

new ResizeObserver(drawAgain).observe(view);

// Receives a picture from a worker. Its buffer is returned to the worker when it is no longer shown.
export function takePicture(picture, worker) {
  window.msxLastRaw = picture;
  window.msxFrameCount = (window.msxFrameCount || 0) + 1;
  if (latest) giveBack(latest.picture, latest.from);
  latest = { ...picture, from: worker };
}

const giveBack = (buffer, worker) => worker.postMessage({ do: 'given', buffer }, [buffer]);

// Runs once for each frame of the display.
export function draw() {
  if (latest) {
    const old = screen.picture, free = screen.show(latest);
    latest = null;
    shownAt = performance.now();
    if (free) giveBack(free, old.from);
    settled = false;
  } else if (redraw || shooting) {
    screen.draw();
  } else if (standsStill()) {
    // The worker sends nothing while the picture stays the same. Showing it again ends the blending with the last one.
    screen.show(screen.picture);
    settled = true;
  }
  redraw = false;
  frameQueued = false;
  if (shooting) {
    shooting = false;
    view.toBlob(showShot);      // must run in the frame that drew the canvas, because WebGL clears it afterwards
  }
  leds.draw();
  askTools();
  pollPads();
  scheduleDraw();
}

function standsStill() {
  if (!emu.ready || emu.state || !screen.picture) return false;
  return (screen.noisy || !settled) && performance.now() - shownAt > 30;
}

function showShot(blob) {
  if (!blob) {
    say(T('画像を作成できませんでした'));
    return;
  }
  const image = $('shotImage');
  if (image.src) URL.revokeObjectURL(image.src);
  image.src = URL.createObjectURL(blob);
  $('shotBox').showModal();
}

$('shoot').onclick = takeScreenshot;
$('shotDone').onclick = () => $('shotBox').close();
window.msxDrawFrame = draw;
window.msxScheduleDraw = scheduleDraw;
