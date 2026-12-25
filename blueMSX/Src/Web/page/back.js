// Android's back button. It closes the menu or the panel. Otherwise the state for resuming is stored, and a second press
// closes the app.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, dialogOpen, onAndroid, say } from './common.js';
import { emu } from './emu.js';
import { Panel } from './rail.js';
import { leaving, prepareToLeave, stay, storing } from './resume.js';
import { unsaved } from './stored.js';

const TIME = 3000;              // time in which the second press closes the app, in milliseconds
const CLOSING = 1000;           // longest time that Android takes to close the app after the press
const available = onAndroid && !!window.CloseWatcher;
let watcher = null;             // receives the next press, null if the browser handles it
let mayExit = false;            // the next press closes the app

// Must be called after anything that this condition depends on has changed. The browser closes dialogs itself, and a
// watcher beside an open dialog would keep the dialog from refusing to close.
export function watchBack() {
  if (!available) return;
  const wanted = !dialogOpen() && (Menu.isOpen || !!Panel.now || (emu.power || unsaved.size > 0) && !mayExit);
  if (wanted === !!watcher) return;
  if (!wanted) {
    watcher.destroy();
    watcher = null;
    return;
  }
  watcher = new CloseWatcher();
  watcher.onclose = () => {
    watcher = null;
    goBack();
    watchBack();
  };
}

function goBack() {
  if (Menu.isOpen) {
    Menu.close();
  } else if (Panel.now) {
    Panel.open('');
  } else if (!storing && !leaving) {
    askToExit();
  }
}

const after = ms => new Promise(resolve => setTimeout(resolve, ms));
const allowExit = on => {
  mayExit = on;
  watchBack();
};

async function askToExit() {
  const complete = await prepareToLeave() && !unsaved.size;
  say(complete ? T('もう一度戻ると終了します') : T('保存できていないデータがあります。もう一度戻ると終了します'), TIME);
  allowExit(true);
  await after(TIME);
  allowExit(false);
  await after(CLOSING);
  stay();
}

if (available) {
  // Escape on a keyboard closes a watcher too, but it must not start leaving the app.
  addEventListener('keydown', e => {
    if (e.key === 'Escape' && !Menu.isOpen && !Panel.now && !dialogOpen()) e.preventDefault();
  });
  const observer = new MutationObserver(watchBack);
  observer.observe($('app'), { attributeFilter: ['class'] });
  for (const id of ['panel', 'menu']) observer.observe($(id), { attributeFilter: ['hidden'] });
  for (const dialog of document.querySelectorAll('dialog')) observer.observe(dialog, { attributeFilter: ['open'] });
}
