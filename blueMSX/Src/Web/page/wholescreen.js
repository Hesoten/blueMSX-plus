// The full screen button. The default filters of uBlock Origin block a file named fullscreen.js on pages.dev.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, dialogOpen, say } from './common.js';
import { forgetPicker, prompted } from './wait.js';

const page = document.documentElement;          // the menus are outside #app
const request = page.requestFullscreen || page.webkitRequestFullscreen;
const allowed = document.fullscreenEnabled || document.webkitFullscreenEnabled;

const isFull = () => document.fullscreenElement || document.webkitFullscreenElement;
const enter = async () => request.call(page);
const leave = () => (document.exitFullscreen || document.webkitExitFullscreen).call(document);

if (!request || !allowed) $('full').hidden = true;
$('full').onclick = () => {
  forgetPicker();
  if (isFull()) leave();
  else enter().catch(() => say(T('この環境ではフルスクリーン表示を使用できません')));
};

// Returns to full screen at the next touch after a picker or a permission request has ended it. The rail, panel and
// menu are left out, because their buttons may need the touch to open a picker.
let enterAgain = false;
for (const kind of ['fullscreenchange', 'webkitfullscreenchange']) {
  document.addEventListener(kind, () => { enterAgain = !isFull() && prompted(); });
}
addEventListener('pointerup', e => {
  if (!enterAgain || dialogOpen() || e.target.closest?.('#rail,#panel,#menu')) return;
  enterAgain = false;
  enter().catch(() => {});
}, true);
