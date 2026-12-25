// Building blocks of the panel: cards with buttons, a list to choose from, and buttons that need a second press.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, say } from './common.js';

const AGAIN_WITHIN = 4000;      // time in ms for the second press

// Returns a card element. buttons: [label, act] pairs, falsy entries are skipped.
export function card(title, name, more, buttons) {
  const box = document.createElement('div');
  box.className = 'card';
  const text = document.createElement('div');
  for (const [tag, content] of [['small', title], ['b', name], ['small', more]]) {
    if (!content) continue;
    const element = document.createElement(tag);
    element.textContent = content;
    text.append(element);
  }
  const row = document.createElement('div');
  row.className = 'line';
  for (const [label, act] of buttons.filter(Boolean)) {
    const button = document.createElement('button');
    button.textContent = label;
    button.onclick = act;
    row.append(button);
  }
  box.append(text, row);
  return box;
}

/* ---- cards that wait for an answer ---- */
const asked = {};               // functions that build the cards, by element id

export function ask(id, cards) {
  asked[id] = cards;
  $(id).replaceChildren(...cards());
}

// Builds the cards again after the language has changed.
export function relabelAsked() {
  for (const [id, cards] of Object.entries(asked)) {
    if ($(id).children.length) $(id).replaceChildren(...cards());
  }
}

/* ---- actions that cannot be undone ---- */
let pressedOnce = '', forgetTimer;      // pressedOnce: id of the button that waits for its second press

// Returns a [label, act] pair for card() that needs a second press. show() builds the card again.
export function twice(label, id, act, show) {
  const waiting = pressedOnce === id;
  const again = label === T('削除') ? T('もう一度押すと削除') : T('もう一度押すと実行');
  return [waiting ? again : label, () => {
    clearTimeout(forgetTimer);
    const sure = pressedOnce === id;
    pressedOnce = sure ? '' : id;
    if (!sure) {
      forgetTimer = setTimeout(() => {
        pressedOnce = '';
        show();
      }, AGAIN_WITHIN);
    }
    show();
    if (sure) act();
  }];
}

// Makes a delete button of index.html need a second press. warning: source text of a message after the first press.
export function deleteTwice(button, act, warning) {
  let pressedAt = -Infinity;
  const show = text => { button.firstChild.data = text; };       // keeps the text node, because lang.js refers to it
  addEventListener('language', () => {
    pressedAt = -Infinity;
    show(T('削除'));
  });
  button.onclick = () => {
    if (performance.now() - pressedAt > AGAIN_WITHIN) {
      pressedAt = performance.now();
      show(T('もう一度押すと削除'));
      if (warning) say(T(warning));
      setTimeout(() => show(T('削除')), AGAIN_WITHIN);
      return;
    }
    pressedAt = -Infinity;
    show(T('削除'));
    act();
  };
}

/* ---- choosing from a list ---- */
// describe(item) returns { label, now, off, act, stays } for an entry of the list. The promise resolves when the dialog
// is closed and the chosen act has finished. stays: the dialog stays open until act closes it.
export function choose(title, list, describe) {
  const box = $('chooseBox');
  let done;
  $('chooseTitle').textContent = title;
  $('chooseList').replaceChildren(...list.map(item => {
    const button = document.createElement('button'), { label, now, off, act, stays } = describe(item);
    button.textContent = label;
    button.disabled = !!off;
    button.setAttribute('aria-pressed', now);
    button.onclick = () => {
      if (!stays) box.close();
      done = act();
    };
    return button;
  }));
  box.showModal();
  return new Promise(resolve => {
    box.onclose = async () => {
      await done;
      resolve();
    };
  });
}
$('chooseCancel').onclick = () => $('chooseBox').close();
