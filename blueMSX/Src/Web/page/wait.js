// File pickers, permission requests, and the box that is shown while files are read.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, say } from './common.js';

export class Stopped extends Error {
  constructor() { super(T('キャンセルしました')); }
}

// Shows why files could not be read.
export function unreadable(err) {
  say(err instanceof Stopped ? err.message : T('読み込めませんでした: ') + (err.message || err));
}

/* ---- pickers and permission requests ---- */
let prompts = 0;                // number of open pickers and permission requests
let pickedAt = -Infinity;       // time of the last click on a file input, which has no promise

// Counts a picker or a permission request as open until its promise is settled.
export function prompting(promise) {
  const settled = () => { prompts--; };
  prompts++;
  promise.then(settled, settled);
  return promise;
}

// Browsers leave full screen for a picker or a permission request. Returns true if one may have been the reason.
export const prompted = () => prompts > 0 || performance.now() - pickedAt < 2000;
export const forgetPicker = () => { pickedAt = -Infinity; };

// The picker of desktop browsers returns handles, which allow writing to the files later.
export async function pickFiles(input, take, multiple) {
  if (!Vault.canFolder || !window.showOpenFilePicker) {
    input.click();
    return;
  }
  let handles;
  try {
    handles = await prompting(showOpenFilePicker({ multiple, id: 'bluemsx-in' }));
  } catch (err) {
    if (err.name !== 'AbortError') input.click();
    return;
  }
  take(await Promise.all(handles.map(async handle => Object.assign(await handle.getFile(), { handle }))));
}

// Calls take(files) when files were picked with a file input. The input is cleared, so that the same files can be
// picked again.
export function onPicked(input, take) {
  input.onchange = () => {
    const files = [...input.files];
    input.value = '';
    if (files.length) take(files);
  };
}

/* ---- the box ---- */
const box = $('waitBox');
let current = null;             // the job that the box belongs to
let showing, hiding;            // timers

function begin(text, delay, stop) {
  clearTimeout(hiding);
  clearTimeout(showing);
  current = { stop };
  $('waitText').textContent = text;
  $('waitStop').disabled = false;
  if (!box.open) showing = setTimeout(() => box.showModal(), delay);
  return current;
}

// The box closes after a delay, because reading the files that arrived often starts immediately.
function end(job) {
  if (current !== job) return;
  current = null;
  clearTimeout(showing);
  hiding = setTimeout(() => box.close(), 50);
}

const stop = () => { if (!$('waitStop').disabled) current?.stop(); };
$('waitStop').onclick = stop;
box.addEventListener('cancel', e => {
  e.preventDefault();
  stop();
});

// Shows the box while work(job) runs. Canceling rejects with Stopped at once, and the work stops at its next
// job.check(). It cannot be canceled between job.keep(true) and job.keep(false).
export async function waitFor(work) {
  let canceled = false, job;
  const stopped = new Promise((_, reject) => {
    job = begin(T('読み込み中…'), 250, () => {
      canceled = true;
      end(job);
      reject(new Stopped());
    });
  });
  stopped.catch(() => {});
  const check = () => { if (canceled) throw new Stopped(); };
  const done = work({
    tell(text) { if (current === job) $('waitText').textContent = text; },
    check,
    keep(on) {
      check();
      if (current === job) $('waitStop').disabled = on;
    }
  });
  done.catch(() => {});
  try {
    return await Promise.race([done, stopped]);
  } finally {
    end(job);
  }
}

/* ---- waiting for a file input ---- */
// A tablet closes the file picker before the files are downloaded, for example from iCloud, and the page gets no event
// until then. The picker counts as closed when the page becomes active or is touched, because the page cannot be
// touched behind the picker. That touch is ignored.
let picking = null;             // { input, since, job, touched } of the file input whose picker is open
let closed;                     // timer
const canceledInputs = new Set();       // inputs whose files may still arrive after the wait was canceled
const isPicker = e => e.target.type === 'file';

function showBoxAfter(delay) {
  clearTimeout(closed);
  if (!picking || picking.job) return;
  closed = setTimeout(() => {
    const mine = picking;
    mine.job = begin(T('読み込み中…'), 0, () => {
      canceledInputs.add(mine.input);
      picking = null;
      end(mine.job);
    });
  }, delay);
}

document.addEventListener('click', e => {
  if (!isPicker(e)) return;
  pickedAt = performance.now();
  if (!navigator.maxTouchPoints) return;
  if (picking?.job) end(picking.job);
  canceledInputs.delete(e.target);
  picking = { input: e.target, since: performance.now() };
}, true);

// The page can become active for a moment between two pages of the picker.
addEventListener('blur', () => clearTimeout(closed));
addEventListener('focus', () => showBoxAfter(700));
document.addEventListener('visibilitychange', () => {
  if (document.hidden) clearTimeout(closed);
  else showBoxAfter(700);
});

for (const kind of ['pointerdown', 'touchstart', 'touchend', 'pointerup', 'click']) {
  addEventListener(kind, e => {
    if (!picking || !e.isTrusted || isPicker(e) || box.contains(e.target)) return;
    if (kind === 'pointerdown' && performance.now() - picking.since > 500) {
      picking.touched = true;
      showBoxAfter(150);
    }
    if (!picking.touched) return;
    e.stopImmediatePropagation();
    if (e.cancelable) e.preventDefault();
  }, { capture: true, passive: false });
}

for (const kind of ['change', 'cancel']) {
  document.addEventListener(kind, e => {
    if (!isPicker(e)) return;
    if (picking?.input === e.target) {
      clearTimeout(closed);
      if (picking.job) end(picking.job);
      picking = null;
    }
    if (canceledInputs.delete(e.target) && kind === 'change') {
      e.stopImmediatePropagation();
      e.target.value = '';
    }
  }, true);
}
