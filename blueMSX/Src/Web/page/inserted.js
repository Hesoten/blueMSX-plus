// Remembers the inserted media and brings them back when the page is opened again. The database holds a record like the
// media of a save state, and each picked file once. The changes of disks and tapes stay in the "disks" store.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { store } from './common.js';
import { isZip, loadFile, loadImage, sortFiles } from './files.js';
import { emptySlot, showSlots, slots } from './slots.js';
import { diskSets, floppies } from './floppies.js';
import { isMade, madeTape, placeTape, tape, tapeSet } from './tapes.js';
import { insertRemembered } from './harddisks.js';
import { showMedia } from './media.js';
import { contentKey, describeMedia } from './states.js';

const LARGEST = 64 << 20;               // for all files together
const LONGEST = 5000;                   // ms that turning on the power waits
const RECORD = 'inserted', fileKey = key => `${RECORD}|${key}`;
const MARK = 'inserting';               // preference that is set while the media are read

// The places are numbered: slots 0 and 1, drives 2 and 3, tape 4. The record has { entry, set } for each of them, as in
// a save state. set: { files, at }, the picked files and the position of the medium in them, or null.
const KINDS = ['roms', 'roms', 'disks', 'disks', 'tapes'];

let waiting = null;             // entries not brought back, by place, null before the record has been read
let sharing = false;            // both drives of the record have the same set
let forgotten = false;          // a save state has replaced all media
let started = false;            // the media may be written
let stopped = false;            // nothing more is inserted, because the power was turned on
let ended;
const brought = new Promise(resolve => { ended = resolve; });

let changes = 0, written = 0;   // number of the newest change, and of the last one that was stored completely
let tried = { json: '' };       // the record that was written last. complete: nothing is missing in the database
let done = Promise.resolve();   // the changes are written one after another

const known = new WeakMap();    // { name, key, size } of the picked files that have been read
const copies = new WeakMap();   // files made for media that were not picked, or whose zip is too large

const toRecord = (places, shared) => {
  const [entries, sets] = ['entry', 'set'].map(part => places.map(place => place[part]));
  return {
    slots: entries.slice(0, 2),
    floppies: entries.slice(2, 4),
    tape: entries[4],
    sets: { roms: sets.slice(0, 2), floppies: sets.slice(2, 4), shared, tape: sets[4] }
  };
};
const isHardDisk = disk => disk === null || typeof disk?.name === 'string' && disk.size > 0;
const isRecord = record => Vault.isMedia(record) && Array.isArray(record.sets?.roms)
  && record.slots.every(({ disks }) => disks.length === 2 && disks.every(isHardDisk));

async function readRecord() {
  const record = await Vault.get('sync', RECORD);
  if (!isRecord(record) || forgotten) {
    waiting = KINDS.map(() => null);
    return;
  }
  const { sets } = record, all = [...sets.roms, ...sets.floppies, sets.tape];
  waiting = [...record.slots, ...record.floppies, record.tape].map((entry, i) => ({ entry, set: all[i] }));
  sharing = !!sets.shared;
  tried = { json: JSON.stringify(record), complete: true };
}

// What the user inserts replaces what was not brought back. The second drive may have only got the set of the first.
function dropReplaced() {
  if (!waiting) return;
  const replaced = [
    ...slots.map(slot => slot.cart || slot.rom || slot.disks.some(Boolean)),
    ...floppies.map((disk, drive) => disk || !waiting[2 + drive]?.entry && diskSets[drive].length),
    tape
  ];
  waiting = waiting.map((place, i) => replaced[i] ? null : place);
}

// Called when a save state replaces all media.
export function forgetRemembered() {
  forgotten = true;
  waiting = KINDS.map(() => null);
}

/* ---- writing ---- */
// Called after every change of the media.
export function keepInserted() {
  dropReplaced();
  const change = ++changes;
  if (!started) return;
  done = done.then(async () => {
    if (change === changes && await write()) written = change;
  }).catch(() => {});
}

export const insertedDone = () => done;
export const insertedKept = () => started && written === changes;

// Adds what only the record needs to the entry of a slot.
const withImages = (entry, { units, unitsIn, remembered }) =>
  ({ ...entry, units, unitsIn, disks: entry.disks.map((disk, unit) => disk ?? remembered[unit]) });

// Returns whether the database has all inserted media.
async function write() {
  if (!waiting) await readRecord();
  dropReplaced();
  const { slots: inSlots, floppies: inDrives, tape: inDeck } = describeMedia().info;
  const now = [
    ...inSlots.map((entry, i) => ({ entry: withImages(entry, slots[i]), image: slots[i].rom, list: slots[i].set })),
    ...inDrives.map((entry, drive) => ({ entry, image: floppies[drive], list: diskSets[drive] })),
    { entry: inDeck, image: tape, list: tapeSet }
  ];
  const kept = [...waiting], shared = kept[2] || kept[3] ? sharing : diskSets[0] === diskSets[1];
  const files = new Map();      // the files of the record by key, as { size, read }
  for (const { size, key } of kept.flatMap(place => place?.set?.files ?? [])) files.set(key, { size });
  let places = [], fits = true;
  for (const [i, place] of now.entries()) {
    const described = kept[i] ?? await describe(place, files);
    fits &&= !!described;
    places.push(described ?? without(place));
  }

  const present = new Set(await Vault.access('sync', 'readonly', store => answer(store.getAllKeys(INSERTED_KEYS))));
  const json = JSON.stringify(toRecord(places, shared));
  // The files may have been deleted for data that is more important. Then they are not written again.
  if (json === tried.json) return tried.complete && present.has(RECORD);
  if (!tried.json && !places.some(({ entry, set }) => entry?.key || entry?.rom || entry?.cart || set)) return fits;
  tried = { json, complete: false };
  const isPresent = ({ key }) => present.has(fileKey(key));
  try {
    const bytes = new Map();
    for (const [key, { read }] of files) if (!isPresent({ key })) bytes.set(key, await read());
    await writeRecord(toRecord(places, shared), bytes);
  } catch {
    // Without space, only the media whose files are already there are remembered.
    fits = false;
    places = places.map(place => place.set?.files.every(isPresent) ?? true ? place : without(place));
    await writeRecord(toRecord(places, shared), new Map());
  }
  return tried.complete = fits;
}

// Writes the record and its files, and deletes the other files. Fails if a file is missing.
function writeRecord(record, bytes) {
  const { roms, floppies: disks, tape: tapes } = record.sets;
  const wanted = new Set([...roms, ...disks, tapes].flatMap(set => set?.files ?? []).map(({ key }) => key));
  return Vault.attempt('sync', 'readwrite', store => {
    // Another tab may have changed the files.
    store.getAllKeys(INSERTED_KEYS).onsuccess = ({ target: { result } }) => {
      for (const key of result) if (!wanted.has(key.slice(RECORD.length + 1))) store.delete(key);
      for (const key of wanted) {
        if (result.includes(fileKey(key))) continue;
        if (!bytes.has(key)) return store.transaction.abort();
        store.put(bytes.get(key), fileKey(key));
      }
      store.put(record, RECORD);
    };
  });
}

const without = ({ entry }) => ({ entry: entry?.disks ? { ...entry, rom: null } : null, set: null });

// Returns the { entry, set } of a place and adds its files to files. If the picked files are too large or cannot be
// read again, the set is reduced to the inserted medium. Returns null if that is too large as well.
async function describe({ entry, image, list }, files) {
  if (image ? isMade(image.key) : list.length < 2) return { entry, set: null };
  const members = image && !list.includes(image) ? [image] : list;
  const setOf = async picked => {
    const found = new Map(), different = [...new Set(picked)];
    for (const file of different) {
      const read = () => bytesOf(file, image);
      if (file.size > LARGEST) throw new Error('too large');
      if (!known.has(file)) known.set(file, { name: file.name, key: await digest(await read()), size: file.size });
      found.set(known.get(file).key, { ...known.get(file), read });
    }
    const all = new Map([...files, ...found]);
    if ([...all.values()].reduce((sum, { size }) => sum + size, 0) > LARGEST) throw new Error('too large');
    for (const [key, file] of found) files.set(key, file);
    return different.map(file => known.get(file));        // files with the same content have the same key
  };
  try {
    return { entry, set: { files: await setOf(members.map(copyOrPicked)), at: members.indexOf(image) } };
  } catch {
    if (!image) return { entry, set: null };
  }
  try {
    return { entry, set: { files: await setOf([copyOf(image)]), at: 0 } };
  } catch {
    return null;
  }
}

const copyOrPicked = image => image.from ?? copyOf(image);
function copyOf(image) {
  if (!copies.has(image)) copies.set(image, new File([image.first ?? image.bytes], image.name));
  return copies.get(image);
}

// A picked file may become unreadable, so the content of the inserted medium is used if it is the whole file.
const bytesOf = async (file, image) =>
  image?.from === file && !isZip(file) ? image.first ?? image.bytes : file.arrayBuffer();

// Deletes the stored changes of an image that were written to its file. The record names the image without them, so it
// is changed in the same transaction.
export async function removeWrittenBack({ key }) {
  await done;
  await Vault.access('disks', 'readwrite', disks => {
    disks.delete(key);
    const sync = disks.transaction.objectStore('sync');
    sync.get(RECORD).onsuccess = ({ target: { result: record } }) => {
      if (!isRecord(record)) return;
      record.floppies = record.floppies.map(entry => entry?.key === key ? null : entry);
      if (record.tape?.key === key) record.tape = null;
      sync.put(record, RECORD);
    };
  });
  tried = { json: 'changed' };
}

/* ---- bringing back ---- */
// Inserts the media of the record while the power is off.
export async function bringBack() {
  try {
    // Another tab may be reading the media.
    await (navigator.locks ? navigator.locks.request('bluemsx-inserted', readMedia) : readMedia());
  } catch { /* the record is read again before the next change is written */ }
  started = true;
  ended();
  keepInserted();
}

// Resolves when the media are inserted, or after some seconds. Then nothing more is inserted.
export async function broughtBack() {
  await Promise.race([brought, new Promise(resolve => setTimeout(resolve, LONGEST))]);
  stopped = true;
}

async function readMedia() {
  const clear = () => store.set(MARK, '');
  // If the page crashed the last time, the media may have been the reason.
  if (store.get(MARK, '')) {
    clear();
    await dropCopies();
  }
  store.set(MARK, '1');
  addEventListener('pagehide', clear);
  try {
    await readRecord();
    const lists = new Map();
    for (const i of KINDS.keys()) await insert(i, lists).catch(() => {});
  } finally {
    clear();
    removeEventListener('pagehide', clear);
  }
}

// Inserts the medium of a place. An entry whose medium cannot be read stays in the record.
async function insert(i, lists) {
  const place = waiting[i];
  if (!place || stopped) return;
  const { entry, set } = place, inSlot = i < 2, medium = inSlot ? entry.rom : entry;
  let list = set ? await openSet(set, i, lists) : [];
  const image = medium && (isMade(medium.key) ? madeTape(medium.key) : list[set?.at]);
  if (medium) {
    if (image?.name !== medium.name) return;
    if (isMade(medium.key)) {
      if (!await Vault.count('disks', medium.key)) return;
      list = [image];
    }
    await (inSlot ? loadFile(image) : loadImage(image));
    if (image.key !== medium.key) return;
  }
  dropReplaced();
  if (stopped || waiting[i] !== place) return;
  if (inSlot) {
    const { cart, type, units, unitsIn, disks } = entry;
    slots[i] = { ...emptySlot(), cart, type, units, unitsIn, rom: image, set: list, remembered: [...disks] };
    showSlots();
    await insertRemembered();
    return;
  }
  if (i < 4) {
    floppies[i - 2] = image;
    diskSets[i - 2] = list;
  } else {
    placeTape(image && Object.assign(image, { pos: entry.pos, readOnly: entry.readOnly }), list);
  }
  showMedia();
}

// Returns the media in the picked files of a set. Drives that shared a set get the same list.
async function openSet({ files }, i, lists) {
  const id = sharing && KINDS[i] === 'disks' ? JSON.stringify(files) : i;
  if (!lists.has(id)) {
    const picked = [];
    for (const { name, key, size } of files) {
      const file = new File([await Vault.get('sync', fileKey(key)) ?? []], name);
      if (file.size !== size) throw new Error(name);
      known.set(file, { name, key, size });
      picked.push(file);
    }
    const sorted = await sortFiles(picked);
    lists.set(id, sorted[KINDS[i]].length ? sorted[KINDS[i]] : sorted.all);
  }
  return lists.get(id);
}
