// The MSX keyboard on the page: the keys of the turbo R FS-A1GT, with the dimensions of the keyboard editor of the
// Windows version.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, store } from './common.js';
import { CAPS, KANA, PAUSE } from './emu.js';
import { toggle } from './rail.js';
import { leds } from './picture.js';
import { hold, latched, press } from './keys.js';

const CTRL = 40, SHIFT = 53, SHIFT_RIGHT = 65, GRAPH = 67;
const KEY_WIDTH = 295 / 15;
const COMMA = '\u201a';         // stands for a comma in a legend, because commas separate its parts

// Keys with consecutive codes. A legend has the parts main, shifted, kana and shifted kana.
const letters = (from, legends) => legends.split(' ').map((legend, i) => [from + i, legend]);

// [row, x, keys], where a key is [code, legend, width, height].
const KEY_ROWS = [       // T later
  [0, 10, [[1, 'F1,F6', 26], [2, 'F2,F7', 26], [3, 'F3,F8', 26], [4, 'F4,F9', 26], [5, 'F5,F10', 26]]],
  [0, 148, [[6, 'STOP', 26], [7, 'CLS,HOME', 26]]],
  [0, 207, [[8, 'SELECT', 28], [9, 'INS', 26], [10, 'DEL', 26]]],
  [1, 0, [
    [11, 'ESC'],
    ...letters(12, '1,!,ぬ 2,",ふ 3,#,あ,ぁ 4,$,う,ぅ 5,%,え,ぇ 6,&,お,ぉ 7,\',や,ゃ'),    // not for T
    ...letters(19, '8,(,ゆ,ゅ 9,),よ,ょ 0,,わ,を -,=,ほ ^,~,へ ¥,|,ー'),    // not for T
    [25, 'BS']]],
  [2, 0, [
    [26, 'TAB', 29.5],
    ...letters(27, 'Q,,た W,,て E,,い,ぃ R,,す T,,か Y,,ん U,,な I,,に O,,ら P,,せ @,`,゛ [,{,゜,「')]],    // not for T
  [2, 271, [[39, 'RETURN', 24, 2]]],
  [3, 0, [
    [CTRL, 'CTRL', 35],
    ...letters(41, 'A,,ち S,,と D,,し F,,は G,,き H,,く J,,ま K,,の L,,り ;,+,れ :,*,け ],},む,」')]],    // not for T
  [4, 0, [
    [SHIFT, 'SHIFT', 45],
    ...letters(54, 'Z,,つ,っ X,,さ C,,そ V,,ひ B,,こ N,,み M,,も \u201a,<,ね,、 .,>,る,。 /,?,め,・ _,,ろ'),    // not for T
    [SHIFT_RIGHT, 'SHIFT', 33.6]]],
  [5, 45, [[66, 'CAPS', 20], [67, 'GRAPH', 20], [68, '取消|key', 20], [69, '', 97], [70, '実行|key', 39],
    [71, 'かな|key', 20], [72, 'PAUSE', 34]]]
];
const NUMBERS = [
  [77, '7'], [78, '8'], [79, '9'], [80, '/'],
  [81, '4'], [82, '5'], [83, '6'], [84, '*'],
  [85, '1'], [86, '2'], [87, '3'], [88, '-'],
  [89, '0'], [90, '.'], [91, COMMA], [92, '+']];
const CURSOR_KEYS = [[73, '◀', 301, 4.5], [74, '▲', 327, 4], [75, '▼', 327, 5], [76, '▶', 353, 4.5]];
const CURSOR_NAMES = { 73: '左', 74: '上|key', 75: '下|key', 76: '右' };      // T later

// Layout without the numeric keypad: the cursor keys are at the right end of the last two rows and the other keys
// of the last row are narrower. code: [x, row, width]
const NARROW = {
  66: [0, 5, 33], 67: [33, 5, 33], 68: [66, 5, 33], 70: [99, 5, 33], 71: [132, 5, 33], 72: [165, 5, 37],
  69: [10, 6, 192],
  73: [211, 5.5, 28.5], 74: [239.5, 5, 28.5], 75: [239.5, 6, 28.5], 76: [268, 5.5, 28]
};

// Releases the modifiers, which stay pressed until the next key is released.
function releaseModifiers() {
  for (const [code, button] of latched) {
    press(code, 'screen', false);
    button.classList.remove('on');
  }
  latched.clear();
}

function toggleModifier(code, button) {
  const on = !latched.has(code);
  if (on) latched.set(code, button);
  else latched.delete(code);
  button.classList.toggle('on', on);
  press(code, 'screen', on);
}

// place: { x, y, w, h }, which the style sheet reads as --x and so on.
function addKey(code, legend, className, place) {
  const button = document.createElement('button'), parts = legend.split(',');
  button.className = className;
  button.dataset.code = code;
  if (code === PAUSE) button.classList.add('guard');
  if (NARROW[code]) {
    button.classList.add('moves');
    [place.nx, place.ny, place.nw] = NARROW[code];
  }
  for (const name in place) button.style.setProperty('--' + name, place[name]);
  parts.forEach((text, i) => {
    if (!text) return;
    const span = document.createElement('span');
    span.className = 'l' + i;
    span.textContent = text === COMMA ? ',' : text.replace('|key', '');
    button.append(span);
  });

  const setLabel = () => {
    const name = CURSOR_NAMES[code] ?? (parts[0] || 'SPACE');
    button.setAttribute('aria-label', T(name).replace(COMMA, ','));
  };
  addEventListener('language', setLabel);
  setLabel();

  if ([CTRL, SHIFT, SHIFT_RIGHT, GRAPH].includes(code)) {
    button.addEventListener('pointerdown', () => toggleModifier(code, button));
  } else {
    hold(button, () => press(code, 'screen', true), () => {
      press(code, 'screen', false);
      releaseModifiers();
    });
  }
  $('board').append(button);
}

// Class of a key: c for a character, with two if it has a shifted one, and m for the others.
function keyClass(code, legend) {
  const isCharacter = code >= 12 && code <= 24 || code >= 27 && code <= 64 && ![39, CTRL, SHIFT].includes(code);
  if (!isCharacter) return 'm';
  return legend.split(',')[1] ? 'c two' : 'c';
}

for (const [row, from, keys] of KEY_ROWS) {
  let x = from;
  for (const [code, legend, w = KEY_WIDTH, h = 1] of keys) {
    addKey(code, legend, keyClass(code, legend), { x, y: row, w, h });
    x += w;
  }
}
NUMBERS.forEach(([code, legend], i) => {
  addKey(code, legend, 'm num', { x: 301 + i % 4 * 19.5, y: i >> 2, w: 19.5, h: 1 });
});
for (const [code, legend, x, y] of CURSOR_KEYS) addKey(code, legend, 'm cur', { x, y, w: 26, h: 1 });

// Shows the lamps of the machine, also on the CAPS and kana keys. bits: see Leds.ROWS.
export function showLamps(bits) {
  leds.show(bits);
  for (const [code, bit] of [[CAPS, 1], [KANA, 2]]) {
    document.querySelector(`#keys [data-code="${code}"]`)?.classList.toggle('lit', !!(bits & bit));
  }
}

toggle('showKeys', 'keys');
{
  const look = $('keyLook');
  const showLook = () => { $('keys').dataset.look = look.value; };
  look.value = store.get('keyLook', 'real');
  if (!look.value) look.value = 'real';
  look.onchange = () => {
    showLook();
    store.set('keyLook', look.value);
  };
  showLook();
}
