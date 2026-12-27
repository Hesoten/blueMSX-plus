// The floppy disks in the drives.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, say } from './common.js';
import { emu, send } from './emu.js';
import { Panel } from './rail.js';
import { onPicked, pickFiles, unreadable, waitFor } from './wait.js';
import { card, choose, twice } from './cards.js';
import { imageForWorker, isZip, loadImage, newId, sortFiles } from './files.js';
import { forgetEjected, keepEjected, stored } from './stored.js';
import { changesText, exportImage, showMedia, writeImageBack } from './media.js';
import { exclusive } from './lock.js';
import { takeMachines } from './imports.js';
import { keepSets } from './sets.js';

export const floppies = [null, null];
export const diskSets = [[], []];       // images picked together for each drive, for swapping disks

const DRIVES = 'AB';

export function changeDisk(drive, disk) {
  const old = floppies[drive];
  floppies[drive] = disk;
  showMedia();
  if (disk && emu.drives !== null && emu.drives <= drive) {
    say(emu.drives ? T('この機種にはドライブ B がありません') : T('この機種にはディスクドライブがありません'));
    return;
  }
  send({ do: 'disk', drive, disk: imageForWorker(disk) });
  if (old !== disk) keepEjected(old);
  sayChanged(drive, disk);
}

function sayChanged(drive, disk) {
  const set = diskSets[drive], number = set.indexOf(disk) + 1, name = DRIVES[drive];
  if (!disk) {
    say(T('ドライブ {0} のディスクを取り出しました', name));
  } else if (set.length > 1 && number) {
    say(T('{0} をドライブ {1} に挿入しました（{2} / {3} 枚目）。「メディア」で入れ替えられます', disk.name, name, number, set.length));
  } else {
    say(T('{0} をドライブ {1} に挿入しました', disk.name, name));
  }
}

/* ---- inserting ---- */
export async function insertDisks(drive, list) {
  if (!list.length) say(T('ディスクイメージが見つかりません'));
  else if (list.length > 1) await chooseDisk(drive, list);
  else await putDisk(drive, list, list[0]);
}

async function putDisk(drive, list, disk) {
  try {
    await waitFor(() => loadImage(disk));
    diskSets[drive] = list;
    // An empty second drive offers the same disks for swapping.
    if (!floppies[1 - drive]) diskSets[1 - drive] = list;
    changeDisk(drive, disk);
    keepSets();
  } catch (err) {
    unreadable(err);
  }
}

const chooseDisk = (drive, list) => choose(T('ドライブ {0} に挿入するディスク', DRIVES[drive]), list, disk => {
  const inOther = floppies[1 - drive] === disk;
  return {
    label: inOther ? T('{0}（ドライブ {1} に挿入中）', disk.name, DRIVES[1 - drive]) : disk.name,
    now: floppies[drive] === disk,
    off: inOther,
    act() {
      if (emu.power) Panel.open('');
      return putDisk(drive, list, disk);
    }
  };
});

export function pickDisk(drive) {
  return pickFiles($(`disk${drive}File`), list => takeDisks(drive, list), true);
}
for (const drive of [0, 1]) onPicked($(`disk${drive}File`), list => takeDisks(drive, list));

async function takeDisks(drive, list) {
  try {
    const { disks, roms, tapes, all } = await waitFor(() => sortFiles(list));
    if (takeMachines(list, all)) return;
    if (disks.length) {
      insertDisks(drive, disks);
    } else if (roms.length) {
      say(T('ROM イメージです。カートリッジスロットに挿入してください'));
    } else if (tapes.length) {
      say(T('テープイメージです。「カセットテープ」で挿入してください'));
    } else if (all.some(file => file.size % 512)) {
      say(T('ディスクイメージではありません'));
    } else {
      // A file picked directly is accepted with any extension if its size is a multiple of 512 bytes.
      insertDisks(drive, list.some(isZip) ? [] : all);
    }
  } catch (err) {
    unreadable(err);
  }
}

/* ---- discarding changes ---- */
async function discardChanges(drive) {
  // The same image can be in both drives, and its changes are stored once.
  const { key, name } = floppies[drive];
  const both = [0, 1].map(d => [d, floppies[d]]).filter(([, disk]) => disk?.key === key);
  for (const [d] of both) changeDisk(d, null);
  await stored();
  try {
    await exclusive(() => Vault.remove('disks', key));
  } catch {
    for (const [d, disk] of both) changeDisk(d, disk);
    say(T('変更を破棄できませんでした'));
    return;
  }
  for (const [d, disk] of both) {
    forgetEjected(disk);
    disk.bytes = disk.first;
    disk.id = newId();
    disk.changed = false;
    changeDisk(d, disk);
  }
  say(T('{0} の変更を破棄しました', name));
}

/* ---- cards and menu ---- */
export function floppyCards() {
  const count = Math.max(1, emu.drives ?? 1, floppies[1] ? 2 : 0);
  return [0, 1].slice(0, count).map(floppyCard);
}

function floppyCard(drive) {
  const disk = floppies[drive], set = diskSets[drive], number = set.indexOf(disk) + 1;
  const title = T('ドライブ {0}', DRIVES[drive]);
  const position = number && set.length > 1 ? T('{0} / {1} 枚目', number, set.length) : '';
  const more = [position, changesText(disk)].filter(Boolean).join(T('、'));
  if (emu.drives === 0) return card(title, T('この機種にはディスクドライブがありません'), more, []);
  return card(title, disk ? disk.name : T('なし'), more, [
    set.length > 1 && [T('ディスクを入れ替え'), () => chooseDisk(drive, set)],
    [disk ? T('別のファイルを挿入') : T('挿入'), () => pickDisk(drive)],
    disk && [T('取り出し'), () => changeDisk(drive, null)],
    disk && [T('書き出す'), () => exportImage(disk)],
    disk?.changed && disk.handle
      && twice(T('元のファイルに上書き'), 'back' + disk.id, () => writeImageBack(disk), showMedia),
    disk?.changed && twice(T('変更を破棄'), 'forget' + disk.id, () => discardChanges(drive), showMedia)
  ]);
}

export function diskMenu(drive) {
  const disk = floppies[drive], set = diskSets[drive];
  return [
    ...set.length > 1 ? [{ label: T('ディスクを入れ替え…'), act: () => chooseDisk(drive, set) }] : [],
    { label: disk ? T('別のファイルを挿入…') : T('挿入…'), act: () => pickDisk(drive) },
    {
      label: T('取り出し') + (disk ? `: ${disk.name}` : ''),
      off: !disk,
      act: () => changeDisk(drive, null)
    }
  ];
}
