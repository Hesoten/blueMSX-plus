// Hard disk and SD card images in the cartridge slots. The images stay on the device: they are too large for the
// database, so only the changes are stored, and a save state only refers to the image.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, say } from './common.js';
import { emu, send } from './emu.js';
import { Panel } from './rail.js';
import { Stopped, onPicked, pickFiles, prompting, showResult, waitFor } from './wait.js';
import { card, choose, twice } from './cards.js';
import { errorText, exportFile, stampedName, writeBack } from './files.js';
import { cartUnits } from './cartridges.js';
import { contents, showEditor, slots, specialMenu } from './slots.js';
import { showMedia } from './media.js';
import { stored, unstored } from './stored.js';
import { exclusive } from './lock.js';
import { exportWithPowerOff } from './resume.js';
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
  if (!file && !slot.disks[unit]) {     // the machine does not have a remembered image, so it is not restarted
    slot.remembered[unit] = null;
    showMedia();
    say(T('イメージを取り出しました'));
    return;
  }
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
  slot.remembered[unit] = null;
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
const knownHandles = new Map();         // handles by image name, in memory because askForAccess() cannot wait for them

function remember(file) {
  const name = imageName(file);
  if (file.handle) knownHandles.set(name, file.handle);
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

async function storedHandle(disk) {
  const name = imageName(disk);
  if (!Vault.canFolder) return null;
  if (!knownHandles.has(name)) {
    const handle = await Vault.get('sync', name).catch(() => null);
    if (handle) knownHandles.set(name, handle);
  }
  return knownHandles.get(name) ?? null;
}

const READ = { mode: 'read' };
const isAllowed = handle => handle.queryPermission(READ).then(state => state === 'granted', () => false);

// Asks the user for access to a file. The browser allows this only for a few seconds after a press, and an answer does
// not extend that time. While the question is open, another call waits for the same answer.
const questions = new Map();            // promises of the open questions, by handle
function requestAccess(handle) {
  if (!questions.has(handle)) {
    const end = () => { questions.delete(handle); };
    questions.set(handle, prompting(handle.requestPermission(READ)).then(end, end));
  }
  return questions.get(handle);
}

// Opens the image if that is possible without asking the user.
async function openStoredImage(disk) {
  try {
    const handle = await storedHandle(disk);
    if (!handle || !await isAllowed(handle)) return false;
    return await checkImage(disk, [null, handle]);
  } catch {
    return false;       // moved or not permitted, so the user has to pick the file
  }
}

// Asks the user for an image that could not be opened: first for access, if only that is missing, and then for the
// file. starting is given when the machine is about to start, and returns false if it is not to start any more.
// Returns [file, handle, differs], or null for a start without the image, or throws Stopped.
export async function pickImage(disk, starting) {
  const box = $('chooseBox'), input = $('imageFile'), handle = await storedHandle(disk);
  let picked = null, skipped = false, refused = false;
  const show = (title, label, act) => {
    if (starting && !starting()) throw new Stopped();
    const buttons = [{ label, now: false, stays: true, act }];
    if (starting) buttons.push({ label: T('挿入せずに起動'), now: false, act() { skipped = true; } });
    return choose(title, buttons, button => button);
  };
  const finish = found => {
    picked = found;
    box.close();
  };

  if (handle && !await isAllowed(handle)) {
    await show(T('HDD/SD イメージ「{0}」を挿入するには、アクセスを許可してください', disk.name), T('許可する…'), async () => {
      await requestAccess(handle);
      const found = await openStoredImage(disk);
      if (!box.open || starting && !starting()) return;         // canceled, or another dialog is open now
      refused = !found || !starting && found[2];        // a state needs the same content
      finish(refused ? null : found);
    });
    if (!picked && !skipped && !refused) throw new Stopped();
  }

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
    if (found) finish(found);
    else unreadable();
  };
  if (!picked && !skipped) {
    onPicked(input, take);
    const title = handle ? T('HDD/SD イメージ「{0}」を開けませんでした。もう一度ファイルを選択してください', disk.name)
      : T('HDD/SD イメージ「{0}」を選択してください', disk.name);
    // The dialog stays open behind the file picker, because not every browser reports that the picker was closed.
    await show(title, T('ファイルを選択…'), () => pickFiles(input, take, false).catch(unreadable));
    input.onchange = null;
  }
  if (skipped) return null;
  if (!picked) throw new Stopped();
  remember(picked[0]);
  return picked;
}

// Asks for access to the images of a save state. All questions are requested at once, because the time in which the
// browser allows it may have passed when the first one is answered or the machine files are loaded.
export async function askForImages(state) {
  const disks = state.slots.flatMap(slot => slot.disks).filter(disk => disk && !pickedImages.has(imageName(disk)));
  const handles = await Promise.all(disks.map(storedHandle));
  await Promise.all(handles.filter(Boolean).map(requestAccess));
}

/* ---- images that were inserted when the page was closed ---- */
const declined = new Set();     // names of images that the user chose to start without, which are not asked for again

// Whether a machine that starts now needs the image. The number of units may be known only for another machine.
const isNeeded = (slot, unit) => unit < unitsOf(slot)
  && (slot.cart || slot.rom || !slot.unitsIn || slot.unitsIn === $('machine').value);

// Inserts the remembered images whose files can be read without asking the user.
export async function insertRemembered() {
  await insertEach(async disk => {
    const found = await openStoredImage(disk);
    return !emu.prepared && found;      // the power was turned on without waiting for this
  });
}

// Asks for access to the remaining ones. Must be called in the press that turns the power on, before any await.
export function askForAccess() {
  const needed = slots.flatMap(slot => slot.remembered.filter((disk, unit) => disk && isNeeded(slot, unit)));
  const names = needed.map(imageName).filter(name => !declined.has(name));
  const handles = names.map(name => knownHandles.get(name)).filter(Boolean);
  return Promise.all(handles.map(requestAccess));
}

// Inserts them before the machine starts, and shows a dialog for each one that cannot be opened. access: the result of
// askForAccess(). Returns false if the machine is not to start.
export async function askForRemembered(access) {
  const turn = boots, starting = () => boots === turn;
  await Promise.all([access, writing]);
  // The files may have been changed since the page was opened.
  for (const { disks, handles } of slots) {
    for (const [unit, handle] of handles.entries()) {
      const file = await handle?.getFile().catch(() => null);
      if (file && handles[unit] === handle) disks[unit] = Object.assign(file, { handle });
    }
  }
  try {
    await insertEach(async (disk, slot, unit) => {
      const found = await openStoredImage(disk);
      if (found || declined.has(imageName(disk)) || !isNeeded(slot, unit)) return found;
      const picked = await pickImage(disk, starting);
      if (!picked) declined.add(imageName(disk));
      return picked;
    });
  } catch (err) {
    if (err instanceof Stopped) return false;
    throw err;
  }
  return starting();
}

// find(disk, slot, unit) returns [file, handle] for a remembered image, or a false value.
async function insertEach(find) {
  for (const slot of slots) {
    for (const [unit, disk] of slot.remembered.entries()) {
      // The user may have inserted the same image in another drive.
      const found = disk && !whyUnusable(disk) && await find(disk, slot, unit);
      if (!found || slot.remembered[unit] !== disk || whyUnusable(found[0])) continue;
      [slot.disks[unit], slot.handles[unit]] = found;
      slot.remembered[unit] = null;
      showMedia();
      showStoredChanges();
    }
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

// Whether an image has changes that the browser cannot store.
export const hasUnstoredChanges = () => slots.some(slot =>
  slot.states.some(state => state?.bytes && ['busy', 'store'].includes(state.problem)));

// Receives the result of discarding the changes of a disk, which has stopped the machine.
export function gotDiscarded(d) {
  boot();
  say(d.discarded ? T('{0} の変更を破棄しました', d.name) : T('変更を破棄できませんでした'));
  showEditor();
}

/* ---- writing changes ---- */
async function exportHardDisk(slot, unit) {
  const file = slot.disks[unit], handle = slot.handles[unit], { key } = slot.states[unit];
  const name = stampedName(file.name);
  const build = async () => {
    await stored();
    return HardDiskChanges.image(file, key, await unstoredBlocks(key));
  };
  const save = async (image, asked) => {
    if (await exportFile(name, image, handle, asked)) await tellEmptied(key);
  };
  try {
    await exportWithPowerOff(build, save);
  } catch (err) {
    say(err instanceof Stopped ? T('書き出しをキャンセルしました') : T('書き出せませんでした: ') + errorText(err));
  }
}

const unstoredBlocks = async key => (await unstored()).hd.find(disk => disk.key === key);

// The user chose the image itself as the destination of the export. The MSX may have written to it meanwhile.
async function tellEmptied(key) {
  await stored();
  const kept = !await unstoredBlocks(key) && !hasUnstoredChanges() && await HardDiskChanges.size(key).catch(() => 0);
  const text = T('元のファイルが保存先に選択されたため、元のファイルが空になりました');
  const advice =
    T('。ブラウザに保存された変更は残っています。同じ名前と内容のファイルを挿入すると、続けて使用できます');
  showResult(kept ? text + advice : text);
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
  const slot = slots[i], file = slot.disks[unit], image = file ?? slot.remembered[unit];
  const { bytes, problem } = slot.states[unit] ?? {};
  const number = unitsOf(slot) > 1 ? ` - ${unit + 1}` : '';
  let more = '';
  if (image) {
    more = sizeText(image.size);
    if (!file) more += T('、') + (emu.ready || declined.has(imageName(image)) ? T('挿入されていません') : T('電源を入れるときに挿入します'));
    else if (problem) more += T('、') + T(DISK_PROBLEMS[problem]);
    else if (bytes) more += T('、変更 {0}', sizeText(bytes));
  }
  const discard = () => send({ do: 'discard', disk: i * 2 + unit });
  return card(T('スロット {0}: {1}', i + 1, contents(slot)) + number, image ? image.name : T('なし'), more, [
    [file ? T('別のファイルを挿入') : T('挿入'), () => pickHardDisk(i, unit)],
    image && [T('取り出し'), () => putHardDisk(i, unit, null)],
    bytes && [T('変更を反映して書き出す'), () => exportHardDisk(slot, unit)],
    bytes && slot.handles[unit]
      && twice(T('元のファイルに上書き'), `hd${i}${unit}`, () => writeHardDiskBack(slot, unit), showMedia),
    bytes && emu.worker && twice(T('変更を破棄'), `undo${i}${unit}`, discard, showMedia)
  ]);
}

export function hardDiskMenu() {
  const items = slots.flatMap((slot, i) => Array.from({ length: unitsOf(slot) }, (_, unit) => {
    const file = slot.disks[unit], image = file ?? slot.remembered[unit];
    return {
      label: T('スロット {0} - {1}', i + 1, unit + 1) + (image ? `: ${image.name}` : ''),
      sub: [
        { label: file ? T('別のファイルを挿入…') : T('挿入…'), act: () => pickHardDisk(i, unit) },
        { label: T('取り出し'), off: !image, act: () => putHardDisk(i, unit, null) }
      ]
    };
  }));
  return items.length ? items : [{ label: T('対応カートリッジなし'), off: true, act() {} }];
}

export function showHardDisks() {
  Panel.open('media');
  $('hardTitle').scrollIntoView({ block: 'start' });
}
