// The pads on the page with the MSX keys beside them, and gamepads.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, store } from './common.js';
import { hold, press } from './keys.js';

const JOYSTICK = { up: 100, down: 101, left: 102, right: 103, a: 104, b: 105 };
const KEYS = { up: 74, down: 75, left: 73, right: 76, a: 69, b: 60 };         // cursor keys, space and M
const padCodes = () => $('padMode').value === 'joy' ? JOYSTICK : KEYS;

/* ---- direction pad ---- */
// A finger can slide from one direction to another.
{
  const pad = $('pad');
  const ARMS = ['up', 'right', 'down', 'left'];         // the children of the pad
  let finger = null, pressed = [], codes = JOYSTICK;

  const directions = e => {
    const box = pad.getBoundingClientRect();
    const x = (e.clientX - box.left) / box.width * 2 - 1;
    const y = (e.clientY - box.top) / box.height * 2 - 1;
    const far = Math.hypot(x, y), limit = far * 0.38;
    if (far <= 0.18) return [];
    return [y < -limit && 'up', y > limit && 'down', x < -limit && 'left', x > limit && 'right'].filter(Boolean);
  };
  const set = next => {
    for (const name of pressed) if (!next.includes(name)) press(codes[name], 'pad', false);
    if (!pressed.length) codes = padCodes();
    for (const name of next) if (!pressed.includes(name)) press(codes[name], 'pad', true);
    pressed = next;
    ARMS.forEach((name, i) => pad.children[i].classList.toggle('on', pressed.includes(name)));
  };

  pad.onpointerdown = e => {
    if (finger !== null) return;
    finger = e.pointerId;
    pad.setPointerCapture(finger);
    set(directions(e));
  };
  pad.onpointermove = e => { if (e.pointerId === finger) set(directions(e)); };
  pad.onpointerup = pad.onpointercancel = e => {
    if (e.pointerId !== finger) return;
    finger = null;
    set([]);
  };
}

/* ---- trigger buttons ---- */
for (const button of $('shots').children) {
  const name = button.dataset.b === '0' ? 'a' : 'b';
  let code;
  const down = () => {
    code = padCodes()[name];
    press(code, 'shot' + name, true);
  };
  hold(button, down, () => press(code, 'shot' + name, false));
}

/* ---- MSX keys shown with the pads ---- */
{
  const LEFT = 0, RIGHT = 1;
  // [name, code, side]
  const CHOICES = [
    ['Z', 54, LEFT], ['X', 55, LEFT], ['C', 56, LEFT], ['V', 57, LEFT],
    ['B', 58, RIGHT], ['N', 59, RIGHT], ['M', 60, RIGHT],
    ['ESC', 11, LEFT], ['F1', 1, LEFT], ['F2', 2, LEFT], ['F3', 3, LEFT], ['F4', 4, LEFT], ['F5', 5, LEFT],
    ['TAB', 26, LEFT], ['CTRL', 40, LEFT], ['SHIFT', 53, LEFT], ['GRAPH', 67, LEFT],
    ['STOP', 6, RIGHT], ['HOME', 7, RIGHT], ['SELECT', 8, RIGHT], ['INS', 9, RIGHT], ['DEL', 10, RIGHT],
    ['BS', 25, RIGHT], ['SPACE', 69, RIGHT], ['RETURN', 39, RIGHT]
  ];
  // Rows of the buttons in the panel that turn the keys on and off.
  const PICKER = ['Z X C V B N M', 'ESC F1 F2 F3 F4 F5', 'TAB CTRL SHIFT GRAPH', 'STOP HOME SELECT INS DEL',
    'BS SPACE RETURN'].map(row => row.split(' '));
  let chosen = store.get('padKeys', '').split(',').filter(Boolean);

  // Splits keys into rows of two or three.
  const inRows = keys => {
    const width = keys.length === 4 || keys.length < 3 ? 2 : 3;
    return Array.from({ length: Math.ceil(keys.length / width) }, (_, i) => keys.slice(i * width, (i + 1) * width));
  };
  const makeKey = ([name, code]) => {
    const button = document.createElement('button');
    button.textContent = name;
    hold(button, () => press(code, 'quick', true), () => press(code, 'quick', false));
    return button;
  };
  const makeRow = (buttons, className = '') => {
    const row = document.createElement('div');
    if (className) row.className = className;
    row.append(...buttons);
    return row;
  };
  const showSide = (id, side) => {
    const keys = CHOICES.filter(([name, , keySide]) => keySide === side && chosen.includes(name));
    const letters = keys.filter(([name]) => name.length === 1), others = keys.filter(([name]) => name.length > 1);
    const rows = inRows(others).map(row => makeRow(row.map(makeKey)));
    if (letters.length) rows.unshift(makeRow(letters.map(makeKey), 'letters'));
    $(id).replaceChildren(...rows);
  };
  const makeChoice = name => {
    const button = document.createElement('button');
    button.textContent = name;
    button.setAttribute('aria-pressed', chosen.includes(name));
    button.onclick = () => {
      chosen = chosen.includes(name) ? chosen.filter(other => other !== name) : [...chosen, name];
      store.set('padKeys', chosen.join(','));
      show();
    };
    return button;
  };
  const show = () => {
    showSide('quickL', LEFT);
    showSide('quickR', RIGHT);
    $('keyPick').replaceChildren(...PICKER.map(names => makeRow(names.map(makeChoice))));
  };
  show();

  // The style sheet places the pads above these keys, so it needs their height.
  const observer = new ResizeObserver(() => {
    const height = Math.max($('quickL').offsetHeight, $('quickR').offsetHeight);
    $('stage').style.setProperty('--qh', height + 'px');
  });
  observer.observe($('quickL'));
  observer.observe($('quickR'));
}

/* ---- display of the pads ---- */
{
  // A phone has room for either the keyboard or the pads. The button shows whether the pads are visible.
  const main = $('main');
  const small = matchMedia('(max-width:600px),(max-height:480px)');
  const behindKeys = () => small.matches && !$('keys').hidden;
  const showButton = () => {
    $('showPads').setAttribute('aria-pressed', !main.classList.contains('nopads') && !behindKeys());
  };
  const showPads = on => {
    main.classList.toggle('nopads', !on);
    showButton();
  };
  $('showPads').onclick = () => {
    const behind = behindKeys(), on = behind || main.classList.contains('nopads');
    if (behind) $('showKeys').click();
    showPads(on);
    store.set('pads', on ? '1' : '');
  };
  small.addEventListener('change', showButton);
  new MutationObserver(showButton).observe($('keys'), { attributeFilter: ['hidden'] });
  showPads(!!store.get('pads', matchMedia('(any-pointer:coarse)').matches ? '1' : ''));

  const size = $('padSize');
  const showSize = () => {
    $('padSizeText').textContent = size.value + '%';
    $('stage').style.setProperty('--padSize', size.value / 100);
  };
  size.value = store.get('padSize', 100);
  size.oninput = () => {
    showSize();
    store.set('padSize', size.value);
  };
  showSize();

  const look = $('padLook');
  const showLook = () => { $('stage').dataset.pads = look.value; };
  look.value = store.get('padLook', 'line');
  if (!look.value) look.value = 'line';
  look.onchange = () => {
    showLook();
    store.set('padLook', look.value);
  };
  showLook();

  const over = $('padOver');            // the pads may be over the picture
  const showOver = () => main.classList.toggle('over', over.checked);
  over.checked = store.get('padOver', '1') === '1';
  over.onchange = () => {
    showOver();
    store.set('padOver', over.checked ? '1' : '0');
  };
  showOver();

  // The pads have another style where they cover the picture or the theme around it. Their places also depend on
  // properties of the stage, and a ResizeObserver does not report an element that only moves.
  const showCover = () => {
    const pad = $('pad').getBoundingClientRect(), picture = $('frame').getBoundingClientRect();
    $('stage').classList.toggle('covers', pad.width > 0 && pad.top < picture.bottom - 1
      && pad.bottom > picture.top + 1 && pad.left < picture.right - 1 && pad.right > picture.left + 1);
  };
  const observer = new ResizeObserver(showCover);
  for (const id of ['stage', 'frame', 'pad']) observer.observe($(id));
  new MutationObserver(showCover).observe($('stage'), { attributeFilter: ['style'] });
  new MutationObserver(showCover).observe(main, { attributeFilter: ['class'] });
}

/* ---- gamepads ---- */
const padState = {};            // whether each direction or trigger is pressed

// Reads the first gamepad. The buttons and axes are those of the "standard" mapping.
export function pollPads() {
  const gamepad = [...navigator.getGamepads?.() ?? []].find(Boolean);
  const button = i => gamepad?.buttons[i]?.pressed ?? false;
  const axis = i => gamepad?.axes[i] ?? 0;
  const now = {
    up: button(12) || axis(1) < -0.5,
    down: button(13) || axis(1) > 0.5,
    left: button(14) || axis(0) < -0.5,
    right: button(15) || axis(0) > 0.5,
    a: button(0) || button(3),
    b: button(1) || button(2)
  };
  for (const name in now) {
    if (now[name] === !!padState[name]) continue;
    padState[name] = now[name];
    press(JOYSTICK[name], 'gamepad', now[name]);
  }
}
