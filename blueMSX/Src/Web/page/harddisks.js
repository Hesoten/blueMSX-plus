// Hard disk and SD card images in the cartridge slots. The images stay on the device: they are too large for the
// database, so only the changes are stored, and a save state only refers to the image.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, say } from './common.js';
import { emu, send } from './emu.js';
import { Panel } from './rail.js';
import { Stopped, onPicked, pickFiles, prompting, waitFor } from './wait.js';
import { card, choose, twice } from './cards.js';
import { errorText, exportFile, writeBack } from './files.js';
import { cartUnits } from './cartridges.js';
import { contents, showEditor, slots, specialMenu } from './slots.js';
import { showMedia } from './media.js';
import { stored, unstored } from './stored.js';
import { exclusive } from './lock.js';
import { boot, boots, endWorker, ending } from './boot.js';
import { syncSoon } from './folder.js';

const ARCHIVES = /\.(zip|7z|gz|lzh|rar)$/i;
const SMALLEST = 512;           // bytes in a sector

// Messages for the values of HardDisk.problem.
const DISK_PROBLEMS = {         // T later
  read: 'ファイルを読み込めませんでした。もう一度選択してください。',
  busy: '別のタブで使用中のため、変更はブラウザに保存されません。「変更を反映して書き出す」で保存してください。',
  store: 'ブラウザに保存できません。変更はリセットや電源を切る操作でも失われます。「変更を反映して書き出す」で保存してください。'
};

// Number of images that a slot can hold. A ROM image can also be a hard disk interface.
const unitsOf = slot => slot.cart ? cartUnits(slot.cart) : slot.units;

function sizeText(bytes) {
  const KB = 1024, MB = KB * 1024, GB = MB * 1024;
  if (bytes < MB) return Math.ceil(bytes / KB) + ' KB';
  if (bytes < GB) return (bytes / MB).toFixed(bytes < 100 * MB ? 1 : 0) + ' MB';
  return (bytes / GB).toFixed(2) + ' GB';
}

/* ---- inserting ---- */
let pickingFor = [0, 0];        // slot and unit for which an image is being picked

function pickHardDisk(i, unit) {
  pickingFor = [i, unit];
  pickFiles($('hardFile'), list => putHardDisk(i, unit, list[0]), false);
}
onPicked($('hardFile'), ([file]) => putHardDisk(...pickingFor, file));

// Inserts an image and restarts the machine. file: null to eject the image.
export function putHardDisk(i, unit, file) {
  const slot = slots[i];
  if (file === undefined) return;
  if (file) {
    const problem = whyUnusable(file, slot.disks[unit]);
    if (problem) {
      say(problem);
      return;
    }
    remember(file);
  }
  slot.disks[unit] = file;
  slot.handles[unit] = file?.handle ?? null;
  slot.states[unit] = null;
  showMedia();
  showStoredChanges();
  if (emu.power) {
    Panel.open('');
    boot();
  }
  if (file) say(emu.power ? T('{0} を挿入し、再起動しました', file.name) : T('{0} を挿入しました', file.name));
  else say(emu.power ? T('イメージを取り出し、再起動しました') : T('イメージを取り出しました'));
}

// replaced: the image that file replaces.
function whyUnusable(file, replaced) {
  if (ARCHIVES.test(file.name)) return T('HDD イメージの圧縮ファイルには対応していません。展開してから選択してください');
  if (file.size < SMALLEST) return T('HDD イメージではありません');
  const isSame = disk => disk && disk.name === file.name && disk.size === file.size && disk !== replaced;
  if (slots.some(slot => slot.disks.some(isSame))) return T('同じイメージを複数のドライブに挿入することはできません');
  return '';
}

/* ---- finding the image of a save state ---- */
// The picked files are remembered while the page is open, and their handles are stored if the browser provides them.
const pickedImages = new Map();         // image name and size to [file, handle] pairs, newest first
const imageName = disk => `image|${disk.name}|${disk.size}`;

function remember(file) {
  const name = imageName(file);
  pickedImages.set(name, [[file, file.handle ?? null], ...pickedImages.get(name) ?? []].slice(0, 4));
  if (file.handle) Vault.put('sync', name, file.handle).catch(() => {});
}

// Checks whether a picked file is the image of the entry disk. Returns false or [file, handle, differs]. The file is
// read again, because it may have been changed or deleted since it was picked.
async function checkImage(disk, [file, handle]) {
  try {
    if (handle) file = Object.assign(await handle.getFile(), { handle });
    if (file.name !== disk.name || file.size !== disk.size) return false;
    const differs = disk.key ? await HardDisk.keyOf(file) !== disk.key : false;
    return [file, handle, differs];
  } catch {
    return false;
  }
}

// disk: hard disk entry of a save state. Returns undefined or [file, handle, differs], where differs is true if the
// content is not the same as when the state was saved.
export async function findImage(disk) {
  await writing;                // a file read before the end of the writing could not be used after it
  const inserted = slots.flatMap(slot => slot.disks.map((file, unit) => file && [file, slot.handles[unit]]));
  let changed;                  // an image in a slot whose content differs
  for (const candidate of inserted.filter(Boolean)) {
    const found = await checkImage(disk, candidate);
    if (found && !found[2]) return found;
    if (found) changed ??= found;
  }
  for (const candidate of pickedImages.get(imageName(disk)) ?? []) {
    const found = await checkImage(disk, candidate);
    if (found && !found[2]) return found;
  }
  const found = await openStoredImage(disk);
  if (found && !found[2]) {
    remember(found[0]);
    return found;
  }
  // An image in a slot is used even if its content differs, because changes may have been written back to the file.
  return changed;
}

async function openStoredImage(disk) {
  if (!Vault.canFolder) return false;
  try {
    const handle = await Vault.get('sync', imageName(disk));
    if (!handle || await prompting(handle.requestPermission({ mode: 'read' })) !== 'granted') return false;
    return await checkImage(disk, [null, handle]);
  } catch {
    return false;       // moved or not permitted, so the user has to pick the file
  }
}

// Asks the user for the image that findImage() did not find. Returns [file, handle, differs], or throws Stopped. The
// dialog stays open behind the file picker, because not every browser reports that the picker was closed.
export async function pickImage(disk) {
  const input = $('imageFile');
  let picked = null;
  const unreadable = () => { $('chooseTitle').textContent = T(DISK_PROBLEMS.read); };
  const take = async ([file]) => {
    if (imageName(file) !== imageName(disk)) {
      $('chooseTitle').textContent = T('ファイルの名前またはサイズが異なります。「{0}」を選択してください', disk.name);
      return;
    }
    let found;
    try {
      found = await waitFor(() => checkImage(disk, [file, file.handle ?? null]));
    } catch {
      return;           // canceled, so another file can be picked
    }
    if (found) {
      picked = found;
      $('chooseBox').close();
    } else {
      unreadable();
    }
  };
  onPicked(input, take);
  await choose(T('HDD/SD イメージ「{0}」を選択してください', disk.name), [disk], () => ({
    label: T('ファイルを選択…'),
    now: false,
    stays: true,
    act: () => pickFiles(input, take, false).catch(unreadable)
  }));
  input.onchange = null;
  if (!picked) throw new Stopped();
  remember(picked[0]);
  return picked;
}

// Asks for access to the images of a save state. The browser allows this only for a few seconds after a tap, which may
// have passed when the machine files are loaded.
export async function askForImages(state) {
  if (!Vault.canFolder) return;
  for (const disk of state.slots.flatMap(slot => slot.disks)) {
    if (!disk || pickedImages.has(imageName(disk))) continue;
    const handle = await Vault.get('sync', imageName(disk)).catch(() => null);
    if (handle) await prompting(handle.requestPermission({ mode: 'read' })).catch(() => {});
  }
}

/* ---- state of the images ---- */
let lookups = 0;                // number of calls of showStoredChanges(), to detect a newer one

// Shows the size of the changes in the database while the power is off. While it is on, the worker reports it.
export async function showStoredChanges() {
  const turn = ++lookups;
  await Promise.all([ending, writing]);
  for (const slot of slots) {
    for (const [unit, file] of slot.disks.entries()) {
      if (!file || emu.power) continue;
      const key = await HardDisk.keyOf(file).catch(() => '');
      const bytes = key && await HardDiskChanges.size(key).catch(() => 0);
      if (turn !== lookups || emu.power) return;
      if (slot.disks[unit] !== file) continue;
      slot.states[unit] = { key, bytes, problem: key ? '' : 'read' };
      showMedia();
    }
  }
}

// d: { disk: slot * 2 + unit, key, bytes, problem }
export function gotDiskState(d) {
  const { states } = slots[d.disk >> 1], unit = d.disk & 1;
  const before = states[unit]?.problem;
  states[unit] = d;
  showMedia();
  syncSoon(20000);
  if (d.problem && d.problem !== before) say('HDD/SD: ' + T(DISK_PROBLEMS[d.problem]), 10000);
  showEditor();
}

// Receives the result of discarding the changes of a disk, which has stopped the machine.
export function gotDiscarded(d) {
  boot();
  say(d.discarded ? T('{0} の変更を破棄しました', d.name) : T('変更を破棄できませんでした'));
  showEditor();
}

/* ---- writing changes ---- */
async function exportHardDisk(slot, unit) {
  const file = slot.disks[unit], { key } = slot.states[unit];
  await stored();
  try {
    const rest = (await unstored()).hd.find(disk => disk.key === key);
    await exportFile(file.name, await HardDiskChanges.image(file, key, rest));
  } catch (err) {
    say(T('書き出せませんでした: ') + errorText(err));
  }
}

// Resolves when the changes are written to the image files and the new files are in the slots. No worker starts before.
export let writing = Promise.resolve();

async function writeHardDiskBack(slot, unit) {
  const { key } = slot.states[unit], file = slot.disks[unit], handle = slot.handles[unit];
  let ended = false, turn = 0;
  const write = async () => {
    const before = writing;
    let finish;
    writing = new Promise(resolve => { finish = resolve; });
    try {
      await exclusive(async () => {
        ended = !!emu.worker;
        endWorker();
        turn = boots;
        if (slot.disks[unit] === file) slot.states[unit] = null;        // hides the buttons for the changes
        showMedia();
        await Promise.all([ending, before]);
        await HardDiskChanges.writeBack(handle, key, file);
        if (slot.disks[unit] !== file) return;
        slot.disks[unit] = Object.assign(await handle.getFile(), { handle });
        remember(slot.disks[unit]);
      });
    } finally {
      finish();
    }
  };
  await writeBack(handle, write);
  // Another call of boot() may already be waiting, possibly with a state to load.
  if (ended && !emu.worker && boots === turn) boot();
  else showStoredChanges();
}

/* ---- cards and menu ---- */
export function hardDiskCards() {
  const cards = slots.flatMap((slot, i) => Array.from({ length: unitsOf(slot) }, (_, unit) => hardDiskCard(i, unit)));
  if (cards.length) return cards;
  // An image can only be inserted if a cartridge or the machine has a hard disk interface.
  const freeSlot = slots[0].cart || slots[0].rom ? 1 : 0;
  const openMenu = e => Menu.toggle(e.currentTarget, specialMenu(freeSlot), 'below', !e.detail);
  return [card('', T('なし'), T('IDE、SCSI などの対応カートリッジが必要です'), [[T('特殊カートリッジ…'), openMenu]])];
}

function hardDiskCard(i, unit) {
  const slot = slots[i], file = slot.disks[unit], { bytes, problem } = slot.states[unit] ?? {};
  const number = unitsOf(slot) > 1 ? ` - ${unit + 1}` : '';
  let more = '';
  if (file) {
    more = sizeText(file.size);
    if (problem) more += T('、') + T(DISK_PROBLEMS[problem]);
    else if (bytes) more += T('、変更 {0}', sizeText(bytes));
  }
  const discard = () => send({ do: 'discard', disk: i * 2 + unit });
  return card(T('スロット {0}: {1}', i + 1, contents(slot)) + number, file ? file.name : T('なし'), more, [
    [file ? T('別のファイルを挿入') : T('挿入'), () => pickHardDisk(i, unit)],
    file && [T('取り出し'), () => putHardDisk(i, unit, null)],
    bytes && [T('変更を反映して書き出す'), () => exportHardDisk(slot, unit)],
    bytes && slot.handles[unit]
      && twice(T('元のファイルに上書き'), `hd${i}${unit}`, () => writeHardDiskBack(slot, unit), showMedia),
    bytes && emu.worker && twice(T('変更を破棄'), `undo${i}${unit}`, discard, showMedia)
  ]);
}

export function hardDiskMenu() {
  const items = slots.flatMap((slot, i) => Array.from({ length: unitsOf(slot) }, (_, unit) => {
    const file = slot.disks[unit];
    return {
      label: T('スロット {0} - {1}', i + 1, unit + 1) + (file ? `: ${file.name}` : ''),
      sub: [
        { label: file ? T('別のファイルを挿入…') : T('挿入…'), act: () => pickHardDisk(i, unit) },
        { label: T('取り出し'), off: !file, act: () => putHardDisk(i, unit, null) }
      ]
    };
  }));
  return items.length ? items : [{ label: T('対応カートリッジなし'), off: true, act() {} }];
}

export function showHardDisks() {
  Panel.open('media');
  $('hardTitle').scrollIntoView({ block: 'start' });
}
