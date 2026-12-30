// The rail with the main buttons and the panel that it opens.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, dialogOpen, onAndroid, store } from './common.js';

const ZOOMS = [0.6, 0.7, 0.8, 0.9, 1, 1.15, 1.3, 1.5, 1.75, 2];

// Returns the zoom step before (-1) or after (1) a zoom.
export function nextZoom(zoom, way) {
  const i = ZOOMS.findIndex(z => z >= zoom - 0.01) + way;
  return ZOOMS[Math.max(0, Math.min(ZOOMS.length - 1, i))];
}

/* ---- size of the rail ---- */
let railZoom = +store.get('barZoom', 1) || 1;
const showRailZoom = () => $('app').style.setProperty('--bar', railZoom);
for (const button of document.querySelectorAll('[data-bar]')) {
  button.onclick = () => {
    railZoom = nextZoom(railZoom, +button.dataset.bar);
    store.set('barZoom', railZoom);
    showRailZoom();
  };
}
showRailZoom();

/* ---- auto-hidden rail ---- */
// Shows or hides the rail, if it is set to be hidden while the machine is on.
export const peek = on => $('app').classList.toggle('peek', on);

$('app').classList.toggle('android', onAndroid);
$('handle').onclick = () => peek(true);
addEventListener('pointerdown', e => {
  if (Panel.now || dialogOpen()) return;
  if (!e.target.closest?.('#rail,#panel,#menu,#handle')) peek(false);
}, true);

$('tuck').checked = store.get('tuck', '') === '1';
$('tuck').onchange = () => {
  store.set('tuck', $('tuck').checked ? '1' : '');
  $('app').classList.toggle('tuck', $('tuck').checked);
};
$('tuck').onchange();

/* ---- panel ---- */
export const Panel = {
  now: '',              // name of the open section, '' when the panel is closed
  onopen: () => {},     // called with the name before a section is shown

  open(name) {
    const opened = name !== this.now;
    this.now = name;
    peek(!!name);
    this.onopen(name);
    $('panel').hidden = !name;
    for (const section of document.querySelectorAll('#panel section')) {
      section.hidden = section.dataset.panel !== name;
      if (section.hidden) continue;
      $('panelTitle').textContent = section.dataset.title;
      if (opened) section.scrollTop = 0;
    }
    for (const button of document.querySelectorAll('[data-open]')) {
      button.setAttribute('aria-expanded', button.dataset.open === name);
    }
  }
};

for (const button of document.querySelectorAll('[data-open]')) {
  button.onclick = e => {
    Panel.open(Panel.now === button.dataset.open ? '' : button.dataset.open);
    // detail is 0 when the button was pressed with the keyboard. The focus then moves into the panel.
    if (!e.detail && Panel.now) $('panelClose').focus();
  };
}
// A tap or click removes the focus from the rail, so that the keys go to the MSX.
$('rail').addEventListener('click', e => { if (e.detail) document.activeElement?.blur(); });
$('panelClose').onclick = () => Panel.open('');
$('view').addEventListener('pointerdown', () => Panel.open(''));

/* ---- buttons that show a part of the page ---- */
// shown() is called after the user has pressed the button.
export function toggle(button, part, shown) {
  const set = on => {
    $(part).hidden = !on;
    $(button).setAttribute('aria-pressed', on);
  };
  $(button).onclick = () => {
    set($(part).hidden);
    store.set(part, $(part).hidden ? '' : '1');
    shown?.();
  };
  set(!!store.get(part, ''));
}
