// The keys of the MSX, with the EC_* codes of InputEvent.h, and the keyboard of the computer.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, dialogOpen } from './common.js';
import { CAPS, KANA, PAUSE, emu, send } from './emu.js';
import { Panel, peek } from './rail.js';
import { settings } from './controls.js';
import { unsaved } from './stored.js';
import { leaving } from './resume.js';

// Codes by the names that the browser gives to the keys.
const CODES = {
  F1: 1, F2: 2, F3: 3, F4: 4, F5: 5, F6: 8, F7: 6,
  Home: 7, Insert: 9, Delete: 10, Escape: 11,
  Digit1: 12, Digit2: 13, Digit3: 14, Digit4: 15, Digit5: 16,
  Digit6: 17, Digit7: 18, Digit8: 19, Digit9: 20, Digit0: 21,
  Minus: 22, Equal: 23, IntlYen: 24, Backspace: 25, Tab: 26,
  KeyQ: 27, KeyW: 28, KeyE: 29, KeyR: 30, KeyT: 31, KeyY: 32, KeyU: 33, KeyI: 34, KeyO: 35, KeyP: 36,
  BracketLeft: 37, BracketRight: 38, Enter: 39, ControlLeft: 40, ControlRight: 40,
  KeyA: 41, KeyS: 42, KeyD: 43, KeyF: 44, KeyG: 45, KeyH: 46, KeyJ: 47, KeyK: 48, KeyL: 49,
  Semicolon: 50, Quote: 51, Backslash: 52, ShiftLeft: 53,
  KeyZ: 54, KeyX: 55, KeyC: 56, KeyV: 57, KeyB: 58, KeyN: 59, KeyM: 60,
  Comma: 61, Period: 62, Slash: 63, IntlRo: 64, ShiftRight: 65,
  CapsLock: CAPS, AltLeft: 67, NonConvert: 68, Space: 69, Convert: 70, AltRight: KANA, KanaMode: KANA, Pause: PAUSE,
  ArrowLeft: 73, ArrowUp: 74, ArrowDown: 75, ArrowRight: 76,
  Numpad7: 77, Numpad8: 78, Numpad9: 79, NumpadDivide: 80,
  Numpad4: 81, Numpad5: 82, Numpad6: 83, NumpadMultiply: 84,
  Numpad1: 85, Numpad2: 86, Numpad3: 87, NumpadSubtract: 88,
  Numpad0: 89, NumpadDecimal: 90, NumpadComma: 91, NumpadAdd: 92, NumpadEnter: 39
};

/* ---- pressed keys ---- */
// Several sources can hold the same key, so each code has the set of sources that hold it.
const held = new Map();

// Modifiers of the keyboard on the page that stay pressed, with their buttons.
export const latched = new Map();

// by: name of the source, such as "keyboard" or "pad".
export function press(code, by, down) {
  if (!code) return;
  // The PAUSE key of the turbo R changes a switch each time it is pressed. cassette is false only on a turbo R.
  if (code === PAUSE) {
    if (down && emu.ready && emu.cassette === false) {
      settings.set({ name: 'pauseSwitch' }, +!settings.values.pauseSwitch);
    }
    return;
  }
  let sources = held.get(code);
  if (!sources) held.set(code, sources = new Set());
  const was = sources.size > 0;
  if (down) sources.add(by);
  else sources.delete(by);
  if (was !== sources.size > 0) send({ do: 'key', code, down });
}

export function allUp() {
  held.clear();
  send({ do: 'keysUp' });
  for (const button of document.querySelectorAll('#keys .on,#pad .on,#shots .on,.quick .on')) {
    button.classList.remove('on');
  }
  latched.clear();
}

// Presses the keys that are held when a machine starts.
export function sendHeldKeys() {
  for (const [code, sources] of held) if (sources.size) send({ do: 'key', code, down: true });
}

// Calls down() and up() when a button on the page is pressed and released.
export function hold(button, down, up) {
  button.addEventListener('pointerdown', e => {
    button.setPointerCapture(e.pointerId);
    button.classList.add('on');
    down();
  });
  const end = () => {
    if (!button.classList.contains('on')) return;
    button.classList.remove('on');
    up();
  };
  button.addEventListener('pointerup', end);
  button.addEventListener('pointercancel', end);
}

/* ---- keyboard of the computer ---- */
// Whether the page uses the key itself.
function forPage(e) {
  if (dialogOpen() || Menu.isOpen || e.target.closest?.('select,textarea,input')) return true;
  return ['Tab', 'Enter', 'Space'].includes(e.code)
    && e.target.closest?.('#panel,#rail,.tool,#deck,#meter,#cover,#paused');
}

// Tab is an MSX key while the machine is on, so F10 moves the focus to the rail and back.
function moveFocus() {
  Menu.close();
  if (document.activeElement.closest('#rail,#panel')) {
    document.activeElement.blur();
    if (!Panel.now) peek(false);
  } else {
    peek(true);
    $('power').focus();
  }
}

function closePanel() {
  const opener = document.querySelector(`[data-open="${Panel.now}"]`);
  Panel.open('');
  peek(true);
  opener.focus();
}

addEventListener('keydown', e => {
  if (e.code === 'F10' && !e.altKey && !e.ctrlKey && !e.metaKey && !dialogOpen()) {
    e.preventDefault();
    if (!e.repeat) moveFocus();
    return;
  }
  const inPanel = !emu.power || e.target.closest?.('#panel');
  if (e.code === 'Escape' && Panel.now && !dialogOpen() && !Menu.isOpen && inPanel) {
    e.preventDefault();
    closePanel();
    return;
  }
  const code = CODES[e.code];
  if (!emu.power || !code || e.metaKey || forPage(e)) return;
  e.preventDefault();
  if (e.repeat) return;
  press(code, 'keyboard', true);
  // Windows may not report keyup for CapsLock on a Japanese keyboard, so the key is released at once.
  if (code === CAPS) press(code, 'keyboard', false);
});

const onApple = /^(Mac|iP)/.test(navigator.platform);
addEventListener('keyup', e => {
  if (e.key === 'Meta') {
    allUp();
    return;
  }
  // On Apple keyboards CapsLock sends keydown when it is turned on and keyup when it is turned off.
  if (e.code === 'CapsLock' && onApple) {
    press(CAPS, 'keyboard', true);
    press(CAPS, 'keyboard', false);
    return;
  }
  press(CODES[e.code], 'keyboard', false);
});

addEventListener('blur', allUp);

// Asks before the page is left, because a key used in a game or an edge swipe can trigger it by accident.
addEventListener('beforeunload', e => {
  if ((emu.power || unsaved.size) && !leaving) e.preventDefault();
});

// Prevents Safari from selecting, zooming and scrolling when the controls are touched.
for (const id of ['pad', 'shots', 'quickL', 'quickR', 'keys', 'view']) {
  $(id).addEventListener('touchstart', e => e.preventDefault(), { passive: false });
  $(id).addEventListener('contextmenu', e => e.preventDefault());
}
