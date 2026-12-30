// The cassette tape. A tape is read-only until the user allows writing, as in the Windows version.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, say, twoDigits } from './common.js';
import { emu, send } from './emu.js';
import { Panel } from './rail.js';
import { onPicked, pickFiles, unreadable, waitFor } from './wait.js';
import { card, choose, twice } from './cards.js';
import { byName, imageForWorker, loadImage, newId, sortFiles } from './files.js';
import { ejected, forgetEjected, imageById, keepEjected, stored } from './stored.js';
import { changesText, exportImage, showMedia, writeImageBack } from './media.js';
import { exclusive } from './lock.js';
import { takeMachines } from './imports.js';
import { emptyWav } from './sound.js';
import { keepSets } from './sets.js';
import { keepInserted } from './inserted.js';

export let tape = null;
export let tapeSet = [];        // tapes picked together

// Sets the tape without telling the worker, before the machine starts. list: the tapes picked together with it.
export function placeTape(image, list = image ? [image] : []) {
  tape = image;
  tapeSet = list;
}
export function replaceTape(image) {
  tape = image;
}

const isTsx = image => /\.tsx$/i.test(image.name);      // the core cannot write this format

export const tapeForWorker = image => image && {
  ...imageForWorker(image),
  pos: image.pos ?? 0,
  readOnly: image.readOnly
};

export function changeTape(image) {
  const old = tape;
  tape = image;
  if (image) image.readOnly = isTsx(image) || (image.readOnly ?? !isMade(image.key));
  showMedia();
  if (image && emu.cassette === false) {
    say(T('この機種ではカセットテープを使用できません'));
    return;
  }
  send({ do: 'tape', tape: tapeForWorker(image) });
  if (old !== image) keepEjected(old);
  if (!image) say(T('カセットテープを取り出しました'));
  else if (Machines.BUNDLED.includes($('machine').value)) say(T('C-BIOS ではカセットテープを使用できません'));
  else say(T('{0} を挿入しました', image.name));
}

function setReadOnly(on) {
  if (!tape) return;
  tape.readOnly = on || isTsx(tape);
  send({ do: 'tapeWritable', on: !tape.readOnly });
  showMedia();
}
// Called when a theme has already changed the core.
export function tapeReadOnlyChanged(on) {
  if (!tape) return;
  tape.readOnly = on || isTsx(tape);
  showMedia();
}

/* ---- inserting ---- */
export async function insertTapes(tapes) {
  if (!tapes.length) say(T('テープイメージが見つかりません'));
  else if (tapes.length > 1) await chooseTape(tapes);
  else await putTape(tapes, tapes[0]);
}

async function putTape(list, image) {
  try {
    await waitFor(() => loadImage(image));
    tapeSet = list;
    changeTape(image);
    keepSets();
  } catch (err) {
    unreadable(err);
  }
}

const chooseTape = list => choose(T('挿入するテープ'), list, image => ({
  label: image.name,
  now: tape === image,
  act() {
    if (emu.power) Panel.open('');
    return putTape(list, image);
  }
}));

async function takeTapes(list) {
  try {
    const { tapes, all } = await waitFor(() => sortFiles(list));
    if (takeMachines(list, all)) return;
    await insertTapes(tapes);
  } catch (err) {
    unreadable(err);
  }
}
onPicked($('tapeFile'), takeTapes);

// Offers the tapes created here before the file picker.
export function pickTape() {
  const pickFile = () => pickFiles($('tapeFile'), takeTapes, true);
  const keys = madeTapes().filter(key => key !== tape?.key);
  if (!keys.length) return pickFile();
  return choose(T('挿入するテープ'), [...keys, ''], key => ({
    label: key ? madeName(key) : T('ファイルを選択…'),
    now: false,
    act: () => key ? putMadeTape(key) : pickFile()
  }));
}

/* ---- tapes created here ---- */
// They have no file and are found by their key in the database, which is the name with this suffix.
const MADE_SUFFIX = /\|made-[0-9a-f]+$/;
let madeKeys = [];              // keys in the database

export const isMade = key => MADE_SUFFIX.test(key);
const madeName = key => key.replace(MADE_SUFFIX, '');
const madeTapes = () => [...new Set([...madeKeys, ...ejected.map(image => image.key).filter(isMade)])];

export async function findMadeTapes() {
  try {
    madeKeys = (await Vault.keys('disks')).filter(isMade).sort(byName);
  } catch { /* the known ones are kept */ }
}

export function madeTape(key) {
  const bytes = emptyWav();
  return { id: newId(), name: madeName(key), key, bytes, first: bytes };
}

function putMadeTape(key) {
  const image = ejected.find(old => old.key === key) ?? madeTape(key);
  return putTape([image], image);
}

export async function newTape() {
  await findMadeTapes();
  const names = [...madeTapes().map(madeName), tape?.name];
  let number = 0, name;
  do name = `tape_${twoDigits(number++)}.wav`; while (names.includes(name));
  const random = [...crypto.getRandomValues(new Uint8Array(8))].map(byte => byte.toString(16).padStart(2, '0'));
  await putMadeTape(`${name}|made-${random.join('')}`);
}

/* ---- discarding changes ---- */
// Discards the changes of the inserted tape, or deletes a tape created here.
async function discardTape() {
  const image = tape, made = isMade(image.key);
  changeTape(null);
  await stored();
  try {
    await exclusive(() => Vault.remove('disks', image.key));
  } catch {
    changeTape(image);
    say(made ? T('削除できませんでした') : T('変更を破棄できませんでした'));
    return;
  }
  forgetEjected(image);
  if (made) {
    tapeSet = [];
    await findMadeTapes();
    say(T('{0} を削除しました', image.name));
    return;
  }
  Object.assign(image, { bytes: image.first, id: newId(), changed: false, pos: 0 });
  changeTape(image);
  say(T('{0} の変更を破棄しました', image.name));
}

/* ---- position ---- */
const FILE_TYPES = ['ASCII', 'BIN', 'BAS', 'Custom'];
const POSITIONS_PER_SECOND = 128;
export let gotTapeFiles = () => {};     // called when the worker answers

export function tapeMoved(id, pos) {
  const image = imageById(id);
  if (image) image.pos = pos;
  if (image === tape) keepInserted();
}

function seekTape(pos) {
  if (!tape) return;
  tape.pos = pos;
  keepInserted();
  send({ do: 'tapeSeek', pos });
}

function rewindTape() {
  seekTape(0);
  say(T('テープを巻き戻しました'));
}

function timeText(pos) {
  const seconds = Math.floor(pos / POSITIONS_PER_SECOND), minutes = Math.floor(seconds / 60);
  return `${Math.floor(minutes / 60)}h ${twoDigits(minutes % 60)}m ${twoDigits(seconds % 60)}s`;
}

// Shows the files on the tape and moves to the chosen one.
export async function chooseTapePosition() {
  if (!tape || !emu.ready) return;
  const image = tape;
  const { tapeFiles, pos } = await new Promise(resolve => {
    gotTapeFiles = resolve;
    send({ do: 'tapeFiles' });
  });
  if (tape !== image) return;
  const start = { pos: 0 };
  // The position is rounded down, so 1 is added.
  const current = pos && tapeFiles.findLast(file => file.pos <= pos + 1) || start;
  const label = file => [timeText(file.pos), FILE_TYPES[file.type], file.name].join('  ');
  choose(T('テープ位置'), [start, ...tapeFiles], file => ({
    label: file === start ? T('先頭') : label(file),
    now: file === current,
    act: () => seekTape(file.pos)
  }));
}

/* ---- card and menu ---- */
export const exportTape = () => exportImage(tape);

export function tapeCard() {
  const none = T('この機種ではカセットテープを使用できません');
  if (emu.cassette === false) {
    if (!tape) return card('', none, '', []);
    return card('', tape.name, none, [[T('取り出し'), () => changeTape(null)], [T('書き出す'), exportTape]]);
  }
  const image = tape, made = image && isMade(image.key), number = tapeSet.indexOf(image) + 1;
  const position = number && tapeSet.length > 1 ? T('{0} / {1} 本目', number, tapeSet.length) : '';
  const more = [position, changesText(image)].filter(Boolean).join(T('、'));
  const box = card('', image ? image.name : T('なし'), more, [
    position && [T('テープを入れ替え'), () => chooseTape(tapeSet)],
    [image ? T('別のファイルを挿入') : T('挿入'), pickTape],
    image ? [T('取り出し'), () => changeTape(null)] : [T('新規テープ'), newTape],
    image && emu.ready && [T('テープ位置…'), chooseTapePosition],
    image && [T('書き出す'), exportTape],
    image?.changed && image.handle
      && twice(T('元のファイルに上書き'), 'back' + image.id, () => writeImageBack(image), showMedia),
    image && (image.changed || made)
      && twice(made ? T('削除') : T('変更を破棄'), 'forget' + image.id, discardTape, showMedia)
  ]);
  if (image) box.lastChild.before(readOnlySwitch(image));
  return box;
}

function readOnlySwitch(image) {
  const label = document.createElement('label'), text = document.createElement('span');
  const input = document.createElement('input');
  label.className = 'set';
  text.textContent = T('読み込み専用');
  input.type = 'checkbox';
  input.checked = image.readOnly;
  input.disabled = isTsx(image);
  input.onchange = () => setReadOnly(input.checked);
  input.setAttribute('switch', '');
  label.append(text, input);
  return label;
}

export const tapeMenu = () => [
  ...tape && tapeSet.length > 1 ? [{ label: T('テープを入れ替え…'), act: () => chooseTape(tapeSet) }] : [],
  { label: tape ? T('別のファイルを挿入…') : T('挿入…'), act: pickTape },
  { label: T('新規テープ'), act: newTape },
  { label: T('取り出し') + (tape ? `: ${tape.name}` : ''), off: !tape, act: () => changeTape(null) },
  null,
  { label: T('テープ位置…'), off: !tape || !emu.ready, act: chooseTapePosition },
  { label: T('巻き戻し'), off: !tape, act: rewindTape },
  null,
  {
    label: T('読み込み専用'),
    on: !!tape?.readOnly,
    off: !tape || isTsx(tape),
    act: () => setReadOnly(!tape.readOnly)
  }
];
