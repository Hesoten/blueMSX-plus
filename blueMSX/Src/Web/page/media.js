// The "media" section of the panel, and what floppy and tape images have in common.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, say } from './common.js';
import { emu } from './emu.js';
import { errorText, exportFile, inMachine, newId, refreshImage, writeBack } from './files.js';
import { diskSets, floppies, floppyCards } from './floppies.js';
import { replaceTape, tape, tapeCard, tapeSet } from './tapes.js';
import { hardDiskCards } from './harddisks.js';
import { stored } from './stored.js';
import { exclusive } from './lock.js';
import { boot, endWorker } from './boot.js';
import { keepInserted, removeWrittenBack } from './inserted.js';

export function showMedia() {
  $('drives').replaceChildren(...floppyCards());
  $('tapes').replaceChildren(tapeCard());
  $('hards').replaceChildren(...hardDiskCards());
  keepInserted();
}

/* ---- floppy and tape images ---- */
// Text of a card about the changes that the MSX has made to an image.
export function changesText(image) {
  if (!image?.changed) return '';
  return image.unsaved ? T('変更をブラウザに保存できません') : T('変更はブラウザに自動保存されます');
}

export async function exportImage(image) {
  await stored();
  try {
    await refreshImage(image);
  } catch (err) {
    say(T('書き出せませんでした: ') + errorText(err));
    return;
  }
  exportFile(image.name, new Blob([image.bytes], { type: 'application/octet-stream' }));
}

// Writes an image with its changes to the picked file.
export async function writeImageBack(image) {
  let ended = false, bytes;
  const written = await writeBack(image.handle, () => exclusive(async () => {
    const now = await (await image.handle.getFile()).arrayBuffer();
    if (await digest(now) !== image.key.split('|').pop()) throw new Error(T('ファイルが別のアプリで変更されています'));
    const stream = await image.handle.createWritable();
    try {
      // The machine is off while the file is written, so that it cannot change the image.
      if (inMachine(image)) {
        ended = true;
        endWorker();
      }
      await stored();
      await refreshImage(image);        // another tab may have changed the image
      bytes = image.bytes;
      await stream.write(bytes);
    } catch (err) {
      await stream.abort().catch(() => {});
      throw err;
    }
    await stream.close();
    await removeWrittenBack(image);
  }));
  if (!written) {
    if (ended && !emu.worker) boot();
    return;
  }

  // The file now has different content and therefore a new key, so the machine restarts with a new entry.
  const drive = floppies.indexOf(image), inDeck = tape === image;
  const key = image.name + '|' + await digest(bytes);
  const next = { ...image, bytes, first: bytes, id: newId(), key, changed: false, from: new File([bytes], image.name) };
  for (const set of [...diskSets, tapeSet]) {
    const i = set.indexOf(image);
    if (i >= 0) set[i] = next;
  }
  if (drive >= 0) floppies[drive] = next;
  else if (inDeck) replaceTape(next);
  showMedia();
  if (drive >= 0 || inDeck || ended && !emu.worker) boot();
}
