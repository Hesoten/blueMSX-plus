// File pickers, permission requests, and the box that is shown while files are read or written.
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
let closing = false;            // the page is closing the box itself

function begin(text, delay, stop) {
  clearTimeout(hiding);
  clearTimeout(showing);
  current = { stop };
  $('waitText').textContent = text;
  $('waitStop').textContent = T('キャンセル');
  $('waitStop').disabled = false;
  box.classList.remove('done');
  if (!box.open) showing = setTimeout(() => box.showModal(), delay);
  return current;
}

// The box closes after a delay, because reading the files that arrived often starts immediately.
function end(job) {
  if (current !== job) return;
  current = null;
  clearTimeout(showing);
  hiding = setTimeout(() => {
    if (!box.open) return;
    closing = true;
    box.close();
  }, 50);
}

const stop = () => { if (!$('waitStop').disabled) current?.stop(); };
$('waitStop').onclick = stop;
box.addEventListener('cancel', e => {
  e.preventDefault();
  stop();
});
// Android's back button can close the box without a cancel event, even while the work cannot be canceled.
box.addEventListener('close', () => {
  if (!closing && current && $('waitStop').disabled) box.showModal();
  else if (!closing) stop();
  closing = false;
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

// Shows a result in the box until the user closes it.
export function showResult(text) {
  const job = begin(text, 0, () => end(job));
  job.done = true;
  $('waitStop').textContent = T('閉じる');
  box.classList.add('done');
}

/* ---- waiting for a file input ---- */
// A tablet closes the file picker before the files are copied, for example from iCloud, and the page gets no event
// until then. The box is therefore opened behind the picker.
let picking = null;             // { input, job } of the file input whose picker is open
const canceledInputs = new Set();       // inputs whose files may still arrive after the wait was canceled
const isPicker = e => e.target.type === 'file';

document.addEventListener('click', e => {
  if (!isPicker(e)) return;
  pickedAt = performance.now();
  // Browsers open the picker only during a user action.
  if (!navigator.maxTouchPoints || !navigator.userActivation?.isActive) return;
  if (picking) end(picking.job);
  canceledInputs.delete(e.target);
  const mine = picking = { input: e.target };
  mine.job = begin(T('選択したファイルを読み込みます。しばらくお待ちください…'), 300, () => {
    canceledInputs.add(mine.input);
    picking = null;
    end(mine.job);
  });
}, true);

for (const kind of ['change', 'cancel']) {
  document.addEventListener(kind, e => {
    if (!isPicker(e)) return;
    if (picking?.input === e.target) {
      end(picking.job);
      picking = null;
    }
    if (canceledInputs.delete(e.target) && kind === 'change') {
      e.stopImmediatePropagation();
      e.target.value = '';
    }
  }, true);
}

// Whether waitFor() is running. Not true while the box shows a result or only the picker of a file input is open.
export const waiting = () => !!current && !current.done && current !== picking?.job;
