// Files from the user: sorting them, loading images and writing files.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { inHomeApp, onAndroid, say, twoDigits } from './common.js';
import { emu } from './emu.js';
import { Stopped, prompting, showResult, waitFor } from './wait.js';
import { stored } from './stored.js';
import { floppies } from './floppies.js';
import { tape } from './tapes.js';
import { leaveFor } from './resume.js';

export const DISKS = /\.(dsk|di1|di2|360|720)$/i;
export const ROMS = /\.(rom|mx1|mx2|ri)$/i;
export const TAPES = /\.(cas|wav|tsx)$/i;
const OTHER_ARCHIVES = /\.(lzh|lha|7z|rar|gz|cab)$/i;
const LARGEST_FILE = 32 << 20;          // for a ROM or floppy image, and for files in a zip
const LARGEST_TAPE = 64 << 20;          // higher, because a WAV file can contain minutes of sound
const LARGEST_SHARE = 256 << 20;        // the share sheet of iOS cannot read a file of 4 GB
const WRITE_STEP = 4 << 20;             // bytes between two updates of the progress
const LINK_LASTS = 10 * 60000;          // time in ms in which the browser can read the file of a link

export const isZip = file => /\.zip$/i.test(file.name);
export const sameName = (a, b) => a.toLowerCase() === b.toLowerCase();
export const byName = new Intl.Collator('ja', { numeric: true, sensitivity: 'base' }).compare;

// Number for a new image. The worker keeps the content of an image by its number, so an image gets a new one when its
// content changes here.
let lastId = 0;
export const newId = () => ++lastId;

// The error that a failed action shows, without the name of its type.
export const errorText = err => err.message || err;
export function storeErrorText(err) {
  return err.name === 'QuotaExceededError' ? T('ブラウザの保存領域が不足しています') : errorText(err);
}

/* ---- sorting ---- */
// Returns the picked files as { disks, roms, tapes, all }, with each zip file replaced by the files in it. Each entry
// is { name, size, read, handle, from }. from: the picked file that contains it.
export async function sortFiles(list) {
  const all = [];
  for (const file of list) {
    if (isZip(file)) {
      all.push(...await filesInZip(file));
    } else if (OTHER_ARCHIVES.test(file.name)) {
      throw new Error(T('この形式の圧縮ファイルには対応していません。展開するか、zip に変換してから選択してください'));
    } else {
      all.push({ name: file.name, handle: file.handle, size: file.size, read: () => file.arrayBuffer(), from: file });
    }
  }
  // Files with the same name are sorted by their zip, so that a set that is opened again has the same order.
  const compare = (a, b) => byName(a.name, b.name) || byName(a.from.name, b.from.name);
  const matching = pattern => all.filter(f => pattern.test(f.name)).sort(compare);
  return { disks: matching(DISKS), roms: matching(ROMS), tapes: matching(TAPES), all };
}

async function filesInZip(file) {
  const isMetadata = path => /(^|\/)(__MACOSX\/|\.)/.test(path);
  const files = (await unzip(file, LARGEST_FILE)).filter(([path]) => !isMetadata(path));
  return files.map(([path, read, size]) => ({ name: path.split('/').pop(), read, size, from: file }));
}

/* ---- loading ---- */
// Reads a file and adds bytes, id and key, which is a hash of the content.
export async function loadFile(file) {
  if (file.bytes) return file;
  if (!file.size) throw new Error(T('ファイルが空です'));
  const largest = TAPES.test(file.name) ? LARGEST_TAPE : LARGEST_FILE;
  if (file.size > largest) throw new Error(T('ファイルのサイズが大きすぎます'));
  file.bytes = await file.read();
  file.id = newId();
  file.key = await digest(file.bytes);
  return file;
}

// Loads a floppy or tape image with the changes stored in the database. Adds first, the content as it was picked.
export async function loadImage(image) {
  if (!image.first) {
    await loadFile(image);
    image.first = image.bytes;
    image.key = image.name + '|' + image.key;
  }
  await stored();
  await refreshImage(image);
  return image;
}

// Whether the running machine uses an image.
export const inMachine = image => !!emu.worker && (floppies.includes(image) || tape === image);

// Updates the image from the database. Another tab, or the same disk in the other drive, may have changed it. Fails if
// the database cannot be read, because a machine with the older content would overwrite the changes.
export async function refreshImage(image) {
  if (image.unsaved || inMachine(image)) return;        // the image here is the newest one
  const entry = await transact('disks', 'readonly', store => answer(store.get(image.key)));
  if (!entry && !image.changed) return;
  const bytes = entry ? entry.bytes : image.first;
  image.changed = !!entry;
  if (sameBytes(image.bytes, bytes)) return;
  image.bytes = bytes;
  image.id = newId();
}

function sameBytes(a, b) {
  const left = new Uint8Array(a), right = new Uint8Array(b);
  return left.length === right.length && left.every((byte, i) => byte === right[i]);
}

export const imageForWorker = image => image && {
  id: image.id,
  name: image.name,
  key: image.key,
  bytes: image.bytes,
  unsaved: image.unsaved
};

/* ---- writing ---- */
// The error for a file outside the browser that could not be written. Android writes a second copy of it first.
export function writeErrorText(err) {
  if (err.name !== 'QuotaExceededError') return errorText(err);
  return T('保存先の空き容量が不足しています') + (onAndroid ? T('。ファイルの約 2 倍の空き容量が必要です') : '');
}

// Keeps the screen on, because the export may pause when the device sleeps. Returns the function that ends it.
function keepScreenOn() {
  const lock = navigator.wakeLock?.request('screen').catch(() => null);
  return async () => { (await lock)?.release(); };
}

const LONG = 5000;              // time in ms after which the user may have looked away

// Shows the box while work(job) writes a file. If it is canceled, this returns only after the work has ended.
// Returns whether the user may have looked away.
async function showWriting(work) {
  const release = keepScreenOn(), start = performance.now();
  let ended;
  try {
    await waitFor(job => ended = work(job));
  } finally {
    await ended.catch(() => {});
    release();
  }
  return document.hidden || performance.now() - start >= LONG;
}

// Shows that a file was saved, in the box if the user may have looked away.
const tellSaved = (text, lookedAway) => lookedAway ? showResult(text) : say(text);

// Shows the text for the elapsed time, updated each second, until the promise is settled.
async function showElapsed(job, textFor, promise) {
  const start = performance.now();
  const show = () => {
    const seconds = Math.round((performance.now() - start) / 1000);
    job.tell(textFor(`${Math.floor(seconds / 60)}:${twoDigits(seconds % 60)}`));
  };
  show();
  const timer = setInterval(show, 1000);
  try {
    await promise;
  } finally {
    clearInterval(timer);
  }
}

async function writeTo(handle, blob, job) {
  let shown = 0, writable;
  job.tell(T('書き出し中（{0}%）', shown));
  try {
    writable = await handle.createWritable();
    for (let at = 0; at < blob.size; at += WRITE_STEP) {
      job.check();
      await writable.write(blob.slice(at, at + WRITE_STEP));
      const percent = Math.floor(Math.min(at + WRITE_STEP, blob.size) / blob.size * 100);
      if (percent !== shown) job.tell(T('書き出し中（{0}%）', shown = percent));
    }
    // Android copies the whole file to its destination on close().
    job.keep(true);
    await showElapsed(job, time => T('ファイルを保存しています…（{0}）', time), writable.close());
  } catch (err) {
    await writable?.abort().catch(() => {});
    // Chromium also uses this name for errors that are not a cancellation.
    throw err.name === 'AbortError' ? new Error(err.message) : err;
  }
}

// Adds the date and time to a file name, so that an export does not replace the original or an earlier export.
export function stampedName(name) {
  const [, base, type = ''] = name.match(/^(.+?)(?:-\d{8}-\d{6})?(\.[a-z]\w*)?$/is);
  const now = new Date(), digits = (...numbers) => numbers.map(twoDigits).join('');
  const date = digits(now.getFullYear(), now.getMonth() + 1, now.getDate());
  return `${base}-${date}-${digits(now.getHours(), now.getMinutes(), now.getSeconds())}${type}`;
}

const isShareable = blob => matchMedia('(pointer:coarse)').matches && blob.size <= LARGEST_SHARE;

// Whether a file is saved with a link that opens the screen for saving of iOS.
export const needsSavingScreen = blob => inHomeApp && !isShareable(blob);

// Saves a file with the save picker, the share sheet on touch devices ('saved') or a link, whose result is not known:
// 'started', or 'left' if it opened a screen from which the user has returned. Returns { how, name, lookedAway }.
// source: handle of the file that blob reads. If chosen, the picker has emptied it: 'emptied'. asked: as in leaveFor().
export async function saveFile(name, blob, source, asked) {
  if (Vault.canFolder && window.showSaveFilePicker) {
    // The picker throws a SecurityError if preparing a large file took too long after the user gesture.
    const picked = showSaveFilePicker({ suggestedName: name, id: 'bluemsx-out' });
    const handle = await prompting(picked).catch(err => { if (err.name !== 'SecurityError') throw err; });
    if (handle) {
      if (source && await handle.isSameEntry(source).catch(() => false)) return { how: 'emptied' };
      const lookedAway = await showWriting(job => writeTo(handle, blob, job));
      return { how: 'saved', name: handle.name, lookedAway };
    }
  }
  const file = new File([blob], name, { type: blob.type });
  if (isShareable(blob) && navigator.canShare?.({ files: [file] })) {
    try {
      await navigator.share({ files: [file] });
      return { how: 'saved', name };
    } catch (err) {
      // iOS reports an AbortError also when it could not read the file.
      if (err.name === 'AbortError' && !/reading files/.test(err.message)) throw err;
    }
  }
  const link = document.createElement('a');
  link.href = URL.createObjectURL(blob);
  link.download = name;
  try {
    if (inHomeApp) await leaveFor(link, name, asked);
    else link.click();
  } finally {
    setTimeout(() => URL.revokeObjectURL(link.href), LINK_LASTS);
  }
  return { how: inHomeApp ? 'left' : 'started' };
}

// Whether the user has returned from the screen for saving of iOS since the last export started.
let returned = false;
addEventListener('pageshow', e => { if (e.persisted) returned = true; });

// Resolves when the page is visible.
const visible = () => new Promise(resolve => {
  const check = () => {
    if (document.hidden) return;
    document.removeEventListener('visibilitychange', check);
    resolve();
  };
  document.addEventListener('visibilitychange', check);
  check();
});

// Saves a file and shows the result. Returns true if source was chosen as the destination, and shows nothing then.
export async function exportFile(name, blob, source, asked) {
  returned = false;
  try {
    const result = await saveFile(name, blob, source, asked);
    if (result.how === 'emptied') return true;
    if (result.how === 'saved') tellSaved(T('{0} を書き出しました', result.name), result.lookedAway);
    if (result.how === 'left') {
      await visible();
      const text = T('イメージを保存した場合は、「ファイル」アプリなどの保存先で確認できます');
      if (returned && await window.pageRenew(text)) return false;
      say(text, 10000);
    }
    if (result.how !== 'started') return false;
    const started = T('{0} の書き出しを開始しました', name);
    say(blob.size > LARGEST_SHARE ? started + T('。終わるまでページを閉じないでください') : started);
  } catch (err) {
    const canceled = err instanceof Stopped || err.name === 'AbortError';
    if (canceled) say(T('書き出しをキャンセルしました'));
    else showResult(T('書き出せませんでした: ') + writeErrorText(err));
  }
  return false;
}

// Asks for write permission to the picked file and calls write to write it. Returns true on success.
export async function writeBack(handle, write) {
  try {
    if (await prompting(handle.requestPermission({ mode: 'readwrite' })) !== 'granted') {
      say(T('書き込みが許可されていません'));
      return false;
    }
    const lookedAway = await showWriting(job => {
      job.keep(true);
      return showElapsed(job, time => T('元のファイルに上書き中…（{0}）', time), write());
    });
    tellSaved(T('{0} に書き込みました', handle.name), lookedAway);
    return true;
  } catch (err) {
    showResult(T('書き込めませんでした: ') + writeErrorText(err));
    return false;
  }
}
