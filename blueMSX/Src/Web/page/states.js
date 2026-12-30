// Save states: saving, the list, and loading.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, say, store } from './common.js';
import { emu } from './emu.js';
import { Panel } from './rail.js';
import { Stopped, waitFor } from './wait.js';
import { card, twice } from './cards.js';
import { errorText, loadImage, newId, storeErrorText } from './files.js';
import { screen, view } from './picture.js';
import { diskSets, floppies } from './floppies.js';
import { placeTape, tape } from './tapes.js';
import { emptySlot, showSlots, slots } from './slots.js';
import { askForImages, findImage, pickImage } from './harddisks.js';
import { machineOption, showMachine } from './imports.js';
import { keepEjected } from './stored.js';
import { boot, sayAtStart, skipHint } from './boot.js';
import { powerOff, powerOn } from './power.js';
import { holdSound } from './sound.js';
import { cannotResume } from './resume.js';
import { syncSoon } from './folder.js';
import { forgetRemembered } from './inserted.js';
import { noteSets, restoreSets, setsForState } from './sets.js';

/* ---- saving ---- */
const waiting = new Map();      // functions waiting for a state of the worker, by request number
let requests = 0;

export function gotState(d) {
  waiting.get(d.stateSaved)?.(d);
}

// Key of the contents of an image. The key of a floppy or tape image starts with its name.
export const contentKey = key => key.split('|').pop();

// Returns { info, media }. info: the inserted media as in a state. media: contents of the ROMs, disks and tape.
export function describeMedia() {
  const media = [];
  const addRom = rom => {
    media.push({ key: rom.key, name: rom.name, bytes: rom.bytes });
    return { name: rom.name, key: rom.key };
  };
  const addDisk = disk => {
    media.push({ key: contentKey(disk.key), name: disk.name, bytes: disk.first });
    return { name: disk.name, key: disk.key };
  };
  const hardDisks = slot => slot.disks.map((file, unit) =>
    file && { name: file.name, size: file.size, key: slot.states[unit]?.key });
  const info = {
    slots: slots.map(slot => ({
      cart: slot.cart,
      type: slot.type,
      rom: slot.rom && addRom(slot.rom),
      disks: hardDisks(slot)
    })),
    floppies: floppies.map(disk => disk && addDisk(disk)),
    tape: tape && { ...addDisk(tape), readOnly: tape.readOnly, pos: tape.pos ?? 0 }
  };
  return { info, media };
}

// Returns the state of the running machine as { info, bytes, complete, media, note }. complete: everything that the
// machine wrote is in the database. media: from describeMedia(). note: from noteSets().
// hold: the worker stores no later changes until it is told to.
export async function takeState(thumb, hold = false) {
  const image = tape, note = noteSets(), { info: inserted, media } = describeMedia();
  const info = { machine: $('machine').value, thumb, ...inserted };
  const id = ++requests;
  const { bytes, complete } = await new Promise(resolve => {
    waiting.set(id, resolve);
    emu.worker.postMessage({ do: 'state', id, hold });          // fails at once if no machine runs
    setTimeout(() => resolve({}), 8000);
  });
  waiting.delete(id);
  if (!bytes) throw new Error(T('エミュレータは停止しています'));
  if (info.tape) info.tape.pos = image.pos ?? 0;
  info.sets = note();
  return { info, bytes, complete, media, note };
}

function thumbnail() {
  const small = document.createElement('canvas');
  small.width = 256;
  small.height = 192;
  screen.draw();        // WebGL keeps the picture only until the browser shows the frame
  small.getContext('2d').drawImage(view, 0, 0, small.width, small.height);
  return small.toDataURL('image/jpeg', 0.8);
}

async function saveState() {
  if (!emu.worker) {
    say(T('電源を入れると保存できます'));
    return;
  }
  if ($('quickSave').disabled) return;
  $('quickSave').disabled = true;
  try {
    const { info, bytes, media, note } = await takeState(thumbnail());
    // A state is named after the first ROM, disk or tape, as in the Windows version.
    const first = slots[0].rom ?? slots[1].rom ?? floppies[0] ?? floppies[1] ?? tape;
    const [sets, files] = await setsForState(note);
    const id = await Vault.saveState(first?.name ?? 'unknown', { ...info, sets }, bytes, media, files);
    say(T('{0} に保存しました', id));
    $('stateTitle').value = '';
    if (Panel.now === 'state') Panel.open('');
    syncSoon();
  } catch (err) {
    say(T('保存できませんでした: ') + storeErrorText(err));
  }
  $('quickSave').disabled = false;
  showStates();
}
$('quickSave').onclick = saveState;

/* ---- list ---- */
// The id of a state is its title and a number.
const titleOf = state => state.id.replace(/_\d+$/, '');

// Shows the states of the title chosen in the list of titles, or all states.
export async function showStates() {
  const states = await Vault.states().catch(() => []);
  const select = $('stateTitle'), counts = new Map();
  for (const state of states) counts.set(titleOf(state), (counts.get(titleOf(state)) ?? 0) + 1);
  const title = counts.has(select.value) ? select.value : '';
  select.replaceChildren(
    new Option(T('すべて（{0}）', states.length), ''),
    ...[...counts].map(([name, count]) => new Option(T('{0}（{1}）', name, count), name)));
  select.value = title;
  select.hidden = counts.size < 2;
  $('states').replaceChildren(...states.filter(state => !title || titleOf(state) === title).map(stateCard));
}
$('stateTitle').onchange = showStates;

function stateCard(state) {
  const media = [state.slots[0].rom, state.slots[1].rom, ...state.floppies, state.tape].filter(Boolean);
  const others = media.map(({ name }) => name).filter(name => Vault.stateTitle(name) !== titleOf(state));
  const machine = machineOption(state.machine)?.text ?? state.machine;
  const time = new Date(state.time).toLocaleString(Lang.locale, { dateStyle: 'short', timeStyle: 'short' });
  const remove = async () => {
    try {
      await Vault.removeState(state.id);
    } catch (err) {
      say(T('削除できませんでした: ') + errorText(err));
    }
    showStates();
  };
  const box = card(time, state.id, [machine, ...others].join(T('、')), [
    [T('読み込む'), () => loadState(async () => state)],
    twice(T('削除'), 'state' + state.id, remove, showStates)
  ]);
  const image = new Image();
  if (/^data:image\/jpeg;base64,/.test(state.thumb)) image.src = state.thumb;
  image.alt = '';
  box.prepend(image);
  return box;
}

/* ---- loading ---- */
export let loadingState = false;

$('quickLoad').onclick = () => loadState(async () => (await Vault.states())[0]);

// find returns a promise of the state.
export async function loadState(find) {
  if (loadingState) return;
  loadingState = true;
  if (emu.worker) holdSound('load', true);
  let booted = false;
  try {
    const state = await waitFor(async () => {
      const found = await find();
      if (found) await askForImages(found);
      return found;
    });
    if (state) {
      if (emu.power || await powerOn()) await restore(state, () => { booted = true; });
    } else {
      say(T('保存したステートはありません'));
    }
  } catch (err) {
    const text = err instanceof Stopped ? err.message : T('読み込めませんでした: ') + errorText(err);
    const nothingRuns = booted ? !emu.ready : !emu.worker;
    if (emu.power && emu.prepared && nothingRuns) powerOff(text);
    else say(text);
  } finally {
    holdSound('load', false);
    loadingState = false;
  }
}

// Inserts the media of a state and starts its machine. booting() is called just before the start. state.last is set
// for the state for resuming, which contains its media. The machine keeps its media until all media of the state are
// found.
async function restore(state, booting) {
  if (!machineOption(state.machine)) {
    throw new Error(T('マシン構成「{0}」が見つかりません。「マシン」で読み込んでください', state.machine));
  }
  const readMedium = async ({ name, key }) => {
    const id = contentKey(key);
    const medium = state.last ? state.media.find(m => m.key === id) : await Vault.get('media', id);
    if (!medium) throw new Error(T('{0} が見つかりません', name));
    return { id: newId(), name, key, bytes: medium.bytes };
  };
  const readImage = async image => loadImage({ ...await readMedium(image), key: contentKey(image.key) });

  const [nextSlots, disks, nextTape, bytes] = await waitFor(async () => [
    await Promise.all(state.slots.map(async ({ cart, type, rom }) =>
      ({ ...emptySlot(), cart, type, rom: rom && await readMedium(rom) }))),
    await Promise.all(state.floppies.map(async disk => disk && readImage(disk))),
    state.tape && await readImage(state.tape),
    state.last ? state.bytes : await Vault.stateBytes(state)
  ]);
  if (nextTape) Object.assign(nextTape, { pos: state.tape.pos, readOnly: state.tape.readOnly });
  const [listA, listB, tapes] = await waitFor(() => restoreSets(state, disks, nextTape));
  const differing = await findHardDisks(state, nextSlots);
  if (!emu.power) return;       // turned off while the images were searched
  if (differing && state.last) {
    powerOff(cannotResume());
    return;
  }

  forgetRemembered();
  slots.splice(0, 2, ...nextSlots);
  for (const image of [...floppies, tape]) keepEjected(image);
  floppies.splice(0, 2, ...disks);
  diskSets.splice(0, 2, listA, listB);
  placeTape(nextTape ?? null, tapes);
  $('machine').value = state.machine;
  store.set('machine', state.machine);
  showMachine();
  showSlots();
  Panel.open('');
  skipHint();
  sayAtStart(loadedText(state, differing));
  booting();
  await waitFor(() => boot(bytes));
}

function loadedText(state, differing) {
  if (differing) return T('{0} を読み込みました。「{1}」の内容はステートの保存時と異なります', state.id, differing);
  return state.last ? T('前回の続きから再開しました') : T('{0} を読み込みました', state.id);
}

// Puts the hard disk images of a state in the slots, and asks for those that are not found. Returns the name of the
// last one whose content is not the same as when the state was saved.
async function findHardDisks(state, nextSlots) {
  let differing = '';
  for (const [i, { disks }] of state.slots.entries()) {
    for (const [unit, disk] of disks.entries()) {
      if (!disk) continue;
      const [file, handle, differs] = await waitFor(() => findImage(disk)) ?? await pickImage(disk);
      nextSlots[i].disks[unit] = file;
      nextSlots[i].handles[unit] = handle;
      if (differs) differing = disk.name;
    }
  }
  return differing;
}
