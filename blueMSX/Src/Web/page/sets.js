// The disks and tapes that were picked together, kept for save states. The database holds the picked files of the open
// sets, so that they need not be written again with every state for resuming.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { emu } from './emu.js';
import { loadImage, sortFiles } from './files.js';
import { diskSets, floppies } from './floppies.js';
import { tape, tapeSet } from './tapes.js';

const LARGEST = 64 << 20;               // for all files together

let files = null;               // files of the sets open at the last check, null if the database is unknown
let keys = new Map();           // key of each of these files that is in the database
let done = Promise.resolve();   // the changes are made one after another

// Another tab may use the database while the power is off.
addEventListener('poweron', () => {
  done = done.then(() => {
    files = null;
    keys = new Map();
  });
});

/* ---- the files of the open sets ---- */
// Stores the files of the open sets while a machine runs. Resolves when they are stored.
export function keepSets() {
  done = done.then(storeFiles).catch(() => {});
  return done;
}

async function storeFiles() {
  if (!emu.ready) return;
  // They are deleted when a state needs their space.
  if (keys.size && !await Vault.count('sync', 'sets')) {
    files = null;
    keys = new Map();
  }
  const sets = [...diskSets, tapeSet].filter(list => list.length > 1);
  const open = [...new Set(sets.flat().map(image => image.from))].filter(Boolean);
  if (files && open.length === files.length && open.every(file => files.includes(file))) return;
  const found = new Map(), nextKeys = new Map();
  let room = LARGEST;
  for (const file of open) {
    if (file.size > room) continue;
    try {
      const bytes = await file.arrayBuffer(), key = await digest(bytes);
      found.set(key, { key, name: file.name, bytes });
      nextKeys.set(file, key);
      room -= file.size;
    } catch { /* the states are saved without this set */ }
  }
  const old = new Set(keys.values());
  if (!files || old.size !== found.size || [...found.keys()].some(key => !old.has(key))) {
    if (found.size) await Vault.put('sync', 'sets', [...found.values()]);
    else await Vault.remove('sync', 'sets');
  }
  files = open;
  keys = nextKeys;
}

// Deletes the stored files when there is no state for resuming.
export function dropSets() {
  done = done.then(async () => {
    if (!emu.power) await Vault.remove('sync', 'sets');
  }).catch(() => {});
}

/* ---- saving ---- */
// Notes the open sets and returns a function that describes them for a state: { floppies: [A, B], shared, tape }.
// shared: both drives have the same set. A set is null if its files are not stored.
export function noteSets() {
  const disks = diskSets.map((list, drive) => [[...list], floppies[drive]]), tapes = [[...tapeSet], tape];
  const shared = diskSets[0] === diskSets[1];
  return () => ({ floppies: disks.map(describe), shared, tape: describe(tapes) });
}

// Returns { files, at }. at: position of the inserted image in the set, -1 if there is none.
function describe([list, image]) {
  const from = [...new Set(list.map(other => other.from))], at = list.indexOf(image);
  if (list.length < 2 || image && at < 0 || !from.every(file => keys.has(file))) return null;
  return { files: from.map(file => ({ name: file.name, key: keys.get(file) })), at };
}

// Returns the sets for a state that is saved, and their files as media. note: from noteSets(). The sets are undefined
// if a file cannot be read.
export async function setsForState(note) {
  await keepSets();
  const sets = note(), wanted = [...sets.floppies, sets.tape].flatMap(set => set?.files ?? []);
  const stored = wanted.length ? await Vault.get('sync', 'sets').catch(() => null) : null;
  const found = (stored ?? []).filter(({ key }) => wanted.some(file => file.key === key));
  return wanted.every(file => found.some(({ key }) => key === file.key)) ? [sets, found] : [undefined, []];
}

/* ---- loading ---- */
// Returns the lists of drive A, drive B and the tape for a state, with its loaded images in them.
export async function restoreSets(state, disks, tapeImage) {
  const { floppies: [a, b], shared, tape: tapes } = state.sets ?? { floppies: [null, null], tape: null };
  const stored = state.last ? await Vault.get('sync', 'sets').catch(() => null) ?? [] : null;
  const read = async ({ name, key }) => {
    const { bytes } = stored ? stored.find(file => file.key === key) : await Vault.get('media', key);
    return new File([bytes], name);
  };
  // Returns null if a file is missing or damaged.
  const open = async (set, kind) => {
    if (!set) return null;
    try {
      const sorted = await sortFiles(await Promise.all(set.files.map(read)));
      return kind === 'tapes' || sorted[kind].length ? sorted[kind] : sorted.all;
    } catch {
      return null;
    }
  };
  const copies = new Map();     // copy of each open set that contains an image of the state
  const place = (list, set, image, openSets) => {
    if (!image) return list ?? [];
    if (!list) return fromOpenSets(openSets, image, copies);
    return list[set.at]?.name === image.name ? putIn(list, set.at, image) : [image];
  };
  const listA = await open(a, 'disks'), listB = shared && b ? listA : await open(b, 'disks');
  const lists = [
    await place(listA, a, disks[0], diskSets),
    await place(listB, b, disks[1], diskSets),
    await place(await open(tapes, 'tapes'), tapes, tapeImage, [tapeSet])
  ];
  // If the state does not describe the sets, an empty drive keeps its set.
  for (const drive of state.sets ? [] : [0, 1]) {
    if (!disks[drive]) lists[drive] = copies.get(diskSets[drive]) ?? diskSets[drive];
  }
  return lists;
}

function putIn(list, at, image) {
  Object.assign(image, { from: list[at].from, size: list[at].size });
  list[at] = image;
  return list;
}

async function fromOpenSets(openSets, image, copies) {
  for (const list of openSets) {
    for (const [at, other] of list.entries()) {
      if (other.name !== image.name || other.size !== image.first.byteLength) continue;
      const same = await loadImage(other).then(({ key }) => key === image.key, () => false);
      if (!same) continue;
      if (!copies.has(list)) copies.set(list, [...list]);
      return putIn(copies.get(list), at, image);
    }
  }
  return [image];
}
