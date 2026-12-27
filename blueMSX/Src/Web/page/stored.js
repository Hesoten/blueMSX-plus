// Keeps track of what the browser has stored: disk and tape changes, and the saves of the machine.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { say } from './common.js';
import { emu, send } from './emu.js';
import { ending } from './boot.js';
import { floppies, diskSets } from './floppies.js';
import { findMadeTapes, tape, tapeSet } from './tapes.js';
import { showMedia } from './media.js';
import { watchBack } from './back.js';

// Kinds of data that the browser currently fails to store: "disks" (floppies and tapes) and "saves".
export const unsaved = new Set();

// Ejected images whose changes are not yet stored in the database.
export const ejected = [];

// All loaded floppy and tape images. Both are stored in the "disks" store of the database.
export const images = () => [...floppies, ...diskSets.flat(), tape, ...tapeSet, ...ejected].filter(Boolean);
export const imageById = id => images().find(image => image.id === id);

export function forgetEjected(image) {
  const i = ejected.indexOf(image);
  if (i >= 0) ejected.splice(i, 1);
}

// Keeps an ejected image until its changes are stored.
export function keepEjected(image) {
  if (!image || ejected.includes(image)) return;
  ejected.push(image);
  stored().then(() => { if (!image.unsaved) forgetEjected(image); });
}

/* ---- reports of the worker ---- */
// Receives the new content of a floppy or tape image after the MSX has written to it.
export function imageWritten({ id, bytes }) {
  const image = imageById(id);
  if (!image) return;
  image.bytes = bytes;
  if (image.changed) return;
  image.changed = true;
  showMedia();
}

// what: "disks" or "saves". id: the image that could not be stored.
export function noteUnsaved(what, id) {
  const image = imageById(id);
  if (image) image.unsaved = true;      // makes the next worker store the image again
  if (unsaved.has(what)) return;
  unsaved.add(what);
  watchBack();
  const disksText = T('ブラウザに保存できません。ディスクとテープへの変更は、ページを閉じると失われます。「マシン」で書き出してください');
  const savesText = T('ブラウザに保存できません。SRAM への変更は、リセットや電源を切る操作でも失われます。「マシン」で書き出してください');
  say(what === 'disks' ? disksText : savesText, 10000);
  showMedia();
}

export function noteStored(what, id) {
  const image = imageById(id);
  if (image) image.unsaved = false;
  if (what === 'disks') {
    findMadeTapes();
    if (images().some(other => other.unsaved)) return;
  }
  if (!unsaved.delete(what)) return;
  watchBack();
  showMedia();
}

/* ---- requests to the worker ---- */
const waiting = new Map();      // functions waiting for an answer of the worker, by request number
let requests = 0;

// Resolves to the answer to a request, or to otherwise after ms.
function request(message, ms, otherwise) {
  const id = ++requests;
  return new Promise(resolve => {
    waiting.set(id, resolve);
    send({ do: message, id });
    setTimeout(resolve, ms, otherwise);
  }).finally(() => waiting.delete(id));
}

export const answered = (id, value) => waiting.get(id)?.(value);

// Resolves when everything the MSX has written so far is stored in the database, or after 3 seconds.
export function stored() {
  return emu.worker ? request('saves', 3000) : ending;
}

// Resolves to { saves, hd }, the changes that the worker has not stored in the database.
export const unstored = () => request('unkept', emu.worker ? 3000 : 0, { saves: [], hd: [] });
