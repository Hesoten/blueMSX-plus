// The cartridge slots, with ROM images and special cartridges.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, say } from './common.js';
import { emu } from './emu.js';
import { Panel } from './rail.js';
import { Stopped, onPicked, pickFiles, unreadable, waitFor } from './wait.js';
import { card, choose } from './cards.js';
import { isZip, loadFile, sameName, sortFiles, storeErrorText } from './files.js';
import { CARTS, CART_ROMS, TYPE_GROUPS, cartLabel, cartText, cartUnits } from './cartridges.js';
import { showMedia } from './media.js';
import { insertDisks } from './floppies.js';
import { insertTapes } from './tapes.js';
import { showHardDisks } from './harddisks.js';
import { showMachines, takeMachines } from './imports.js';
import { boot } from './boot.js';
import { keepInserted } from './inserted.js';

// rom: ROM image, set: ROM images picked together, cart: name of a special cartridge, type: ROM type or -1 for
// automatic. The others are for hard disks, by unit. units: their number in the machine unitsIn, disks: image files,
// handles: file handles, states: the latest messages from the worker or what showStoredChanges() found, remembered:
// { name, size, key } of the images that were inserted when the page was closed and are not inserted yet.
export const emptySlot = () => ({
  rom: null, set: [], cart: '', type: -1,
  units: 0, unitsIn: '', disks: [null, null], handles: [null, null], states: [null, null], remembered: [null, null]
});
export const slots = [emptySlot(), emptySlot()];

const isFull = slot => !!(slot.cart || slot.rom);

// Name of the cartridge in a slot.
export function contents(slot) {
  if (slot.cart) return cartLabel(slot.cart);
  return slot.rom ? slot.rom.name : T('なし');
}

function changeSlot(i, now) {
  slots[i] = { ...emptySlot(), ...now };
  changed = true;
  showSlots();
  showEditor();
}

function restart() {
  changed = false;
  if (emu.power) Panel.open('');
  boot();
}

export function eject(i) {
  const name = contents(slots[i]);
  changeSlot(i, {});
  restart();
  say(emu.power ? T('{0} を取り出し、再起動しました', name) : T('{0} を取り出しました', name));
}

/* ---- ROM files for the special cartridges ---- */
export const roms = new Map();          // contents by the file name that the core looks for

export async function loadRoms() {
  try {
    const stored = (await openStore()).transaction('roms').objectStore('roms');
    const [names, files] = await Promise.all([answer(stored.getAllKeys()), answer(stored.getAll())]);
    names.forEach((name, i) => roms.set(name, files[i]));
  } catch { /* without the database, ROM files last only until the page closes */ }
}
export const romsLoaded = loadRoms();

// Returns a message if the ROM that a cartridge needs is not registered.
function missingRom(slot) {
  const [name, needed] = CART_ROMS[slot.cart] ?? [];
  return needed && !roms.has(name) ? T('{0} が未登録です', name) : '';
}

// Returns true if the file was stored in the database.
async function addRom(name, file) {
  const { bytes } = await loadFile(file);
  if (bytes.byteLength % 1024) throw new Error(T('ROM イメージではありません'));
  $('slotSay').textContent = '';
  roms.set(name, bytes);
  changed = true;
  showSlots();
  showEditor();
  try {
    const transaction = (await openStore()).transaction('roms', 'readwrite');
    transaction.objectStore('roms').put(bytes, name);
    await finished(transaction);
    showMachines().catch(() => {});     // a machine can use the same file
    return true;
  } catch {
    say(T('ブラウザに保存できません。次回はもう一度登録してください'));
    return false;
  }
}

/* ---- inserting ROM images ---- */
export function pickRom(i) {
  pickFiles($(`rom${i}File`), list => takeRoms(i, list), true);
}
for (const i of [0, 1]) onPicked($(`rom${i}File`), list => takeRoms(i, list));

async function takeRoms(i, list) {
  try {
    const found = await waitFor(() => sortFiles(list));
    if (takeMachines(list, found.all)) return;
    // A ROM that the special cartridge in the slot needs is registered for it and does not replace the cartridge.
    const needed = CART_ROMS[slots[i].cart]?.[0];
    const own = needed && found.roms.find(file => sameName(file.name, needed));
    if (own) {
      const stored = await addRom(needed, own);
      restart();
      if (stored) say(T('{0} を登録しました', needed));
    } else if (found.roms.length) {
      await insertRoms(i, found.roms);
    } else if (found.disks.length) {
      insertDisks(0, found.disks);
    } else if (found.tapes.length) {
      insertTapes(found.tapes);
    } else if (list.some(isZip)) {
      say(T('zip 内に ROM イメージが見つかりません'));
    } else if (found.all.some(file => file.size % 1024)) {
      say(T('ROM イメージではありません'));
    } else {
      await insertRoms(i, found.all);
    }
  } catch (err) {
    unreadable(err);
  }
}

export async function insertRoms(i, list) {
  if (list.length > 1) await chooseRom(i, list);
  else await putRom(i, list, list[0]);
}

async function putRom(i, list, rom) {
  if (slots[i].rom === rom) return;
  try {
    await waitFor(() => loadFile(rom));
    changeSlot(i, { rom, set: list });
    restart();
    const name = rom.name;
    say(emu.power ? T('{0} を挿入し、再起動しました', name) : T('{0} を挿入しました。電源を入れると起動します', name));
  } catch (err) {
    unreadable(err);
  }
}

const chooseRom = (i, list) => choose(T('スロット {0} に挿入する ROM', i + 1), list, rom => ({
  label: rom.name,
  now: slots[i].rom === rom,
  act: () => putRom(i, list, rom)
}));

/* ---- inserting special cartridges ---- */
export function putCart(i, name) {
  // Selecting the inserted cartridge again keeps its disk images.
  const inserted = slots[i].cart === name;
  if (inserted && !missingRom(slots[i])) return;
  if (!inserted) changeSlot(i, { cart: name });
  if (missingRom(slots[i])) {
    const was = changed;
    openEditor(i);
    changed = was;
    showEditor();
    return;
  }
  restart();
  const label = cartLabel(name);
  say(emu.power ? T('{0} を挿入し、再起動しました', label) : T('{0} を挿入しました', label));
  if (cartUnits(name)) showHardDisks();
}

export function specialMenu(i) {
  const item = cart => ({
    label: cartText(cart),
    on: slots[i].cart === cart[0],
    act: () => putCart(i, cart[0])
  });
  return CARTS.map(([label, carts]) =>
    Array.isArray(carts) ? { label: T(label), sub: carts.map(item) } : item([carts, label]));
}

/* ---- settings of a slot ---- */
// The dialog shows the type of a ROM image, or the ROM file of a special cartridge.
let editing = 0;                // the slot in the dialog
let changed = false;            // the machine has to be restarted when the dialog closes

const hasSettings = slot => slot.rom ? !!$('romType').options.length : slot.cart in CART_ROMS;

function openEditor(i) {
  editing = i;
  changed = false;
  $('slotSay').textContent = '';
  showEditor();
  $('slotBox').showModal();
}

export function showEditor() {
  const slot = slots[editing];
  $('slotTitle').textContent = T('スロット {0} の設定', editing + 1);
  $('slotNow').textContent = contents(slot);
  $('typeRow').hidden = !slot.rom || !$('romType').options.length;
  $('romType').value = slot.type;
  const [name, needed] = CART_ROMS[slot.cart] ?? [];
  $('needRow').hidden = !name;
  if (name) {
    const registered = roms.has(name), absent = needed ? T('未登録（必須）') : T('未登録（任意）');
    $('needName').textContent = name;
    $('needText').textContent = registered ? T('登録済み') : absent;
    $('needLabel').textContent = registered ? T('変更') : T('登録');
  }
  $('slotDone').textContent = changed && emu.power ? T('再起動して反映') : T('閉じる');
}

// types: [type, group, label] of each ROM type.
export function showTypes(types) {
  const list = $('romType'), selected = list.value;
  list.replaceChildren(new Option(T('自動'), -1));
  let element, last;
  for (const [type, group, label] of types) {
    if (group !== last) {
      last = group;
      element = document.createElement('optgroup');
      element.label = T(TYPE_GROUPS[group]);
      list.append(element);
    }
    element.append(new Option(label, type));
  }
  if (selected) list.value = selected;
}

$('romType').onchange = () => {
  slots[editing].type = +$('romType').value;
  keepInserted();
  changed = true;
  showEditor();
};

onPicked($('need'), async list => {
  const [name] = CART_ROMS[slots[editing].cart];
  try {
    const { roms: found, all } = await waitFor(() => sortFiles(list));
    const inZip = found.length === 1 && found[0];
    const file = found.find(rom => sameName(rom.name, name)) ?? (isZip(list[0]) ? inZip : all[0]);
    if (!file) throw new Error(T('zip 内に {0} が見つかりません', name));
    await addRom(name, file);
  } catch (err) {
    $('slotSay').textContent = err instanceof Stopped ? '' : T('読み込めませんでした: ') + storeErrorText(err);
  }
});

$('slotDone').onclick = () => $('slotBox').close();
$('slotBox').onclose = () => {
  if (!changed) return;
  restart();
  const { cart, disks } = slots[editing];
  if (cartUnits(cart) && !disks.some(Boolean)) showHardDisks();
};

/* ---- cards and menu ---- */
export function showSlots() {
  $('carts').replaceChildren(...slots.map(slotCard));
  showMedia();
}

function slotCard(slot, i) {
  const { set } = slot;
  const several = set.length > 1 ? T('選択できる ROM: {0} 個', set.length) : '';
  return card(T('スロット {0}', i + 1), contents(slot), missingRom(slot) || several, [
    set.length > 1 && [T('ROM を入れ替え'), () => chooseRom(i, set)],
    [isFull(slot) ? T('別のファイルを挿入') : T('挿入'), () => pickRom(i)],
    isFull(slot) && [T('取り出し'), () => eject(i)],
    [T('特殊カートリッジ…'), e => Menu.toggle(e.currentTarget, specialMenu(i), 'below', !e.detail)],
    hasSettings(slot) && [T('設定…'), () => openEditor(i)]
  ]);
}

export function cartMenu(i) {
  const slot = slots[i];
  return [
    ...slot.set.length > 1 ? [{ label: T('ROM を入れ替え…'), act: () => chooseRom(i, slots[i].set) }] : [],
    { label: isFull(slot) ? T('別のファイルを挿入…') : T('挿入…'), act: () => pickRom(i) },
    {
      label: T('取り出し') + (isFull(slot) ? `: ${contents(slot)}` : ''),
      off: !isFull(slot),
      act: () => eject(i)
    },
    null,
    { label: T('特殊カートリッジ'), sub: specialMenu(i) },
    { label: T('設定…'), off: !hasSettings(slot), act: () => openEditor(i) }
  ];
}
