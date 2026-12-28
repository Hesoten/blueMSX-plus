// Files from the user: sorting them, loading images and writing files.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { say } from './common.js';
import { emu } from './emu.js';
import { prompting } from './wait.js';
import { stored } from './stored.js';
import { floppies } from './floppies.js';
import { tape } from './tapes.js';

export const DISKS = /\.(dsk|di1|di2|360|720)$/i;
export const ROMS = /\.(rom|mx1|mx2|ri)$/i;
export const TAPES = /\.(cas|wav|tsx)$/i;
const OTHER_ARCHIVES = /\.(lzh|lha|7z|rar|gz|cab)$/i;
const LARGEST_FILE = 32 << 20;          // for a ROM or floppy image, and for files in a zip
const LARGEST_TAPE = 64 << 20;          // higher, because a WAV file can contain minutes of sound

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
// Saves a file with the save picker, the share sheet on touch devices, or a download.
export async function saveFile(name, blob) {
  if (Vault.canFolder && window.showSaveFilePicker) {
    // The picker throws a SecurityError if preparing a large file took too long after the user gesture.
    const picked = showSaveFilePicker({ suggestedName: name, id: 'bluemsx-out' });
    const handle = await prompting(picked).catch(err => { if (err.name !== 'SecurityError') throw err; });
    if (handle) {
      await blob.stream().pipeTo(await handle.createWritable());
      return;
    }
  }
  const file = new File([blob], name, { type: blob.type });
  if (matchMedia('(pointer:coarse)').matches && navigator.canShare?.({ files: [file] })) {
    try {
      await navigator.share({ files: [file] });
      return;
    } catch (err) {
      if (err.name === 'AbortError') throw err;
    }
  }
  const link = document.createElement('a');
  link.href = URL.createObjectURL(blob);
  link.download = name;
  link.click();
  setTimeout(() => URL.revokeObjectURL(link.href), 60000);
}

// Saves a file and shows the result.
export async function exportFile(name, blob) {
  try {
    await saveFile(name, blob);
    say(T('{0} を書き出しました', name));
  } catch (err) {
    say(err.name === 'AbortError' ? T('書き出しをキャンセルしました') : T('書き出せませんでした: ') + errorText(err));
  }
}

// Asks for write permission to the picked file and calls write to write it. Returns true on success.
export async function writeBack(handle, write) {
  try {
    if (await prompting(handle.requestPermission({ mode: 'readwrite' })) !== 'granted') {
      say(T('書き込みが許可されていません'));
      return false;
    }
    await write();
    say(T('{0} に書き込みました', handle.name));
    return true;
  } catch (err) {
    say(T('書き込めませんでした: ') + errorText(err));
    return false;
  }
}
