// Starts the worker that runs the emulator core, ends it, and passes its messages to the other scripts.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, lines, say, store } from './common.js';
import { RUNNING, emu, send } from './emu.js';
import { audible, connectAudio, freshAudio, stopSound } from './sound.js';
import { builtIn, core, follow, powerOff } from './power.js';
import { forgetPicture, leds, takePicture } from './picture.js';
import { forgetTools, gotTool, openTools } from './toolwindows.js';
import { gotMeasurement, gotStats, resetStats } from './meter.js';
import { controls, setState, settings, showVideo, storedValues, takeValues } from './controls.js';
import { onTheme, theme } from './menus.js';
import { listThemes, themeWanted } from './themes.js';
import { showLamps } from './keyboard.js';
import { sendHeldKeys } from './keys.js';
import { roms, showEditor, showSlots, showTypes, slots } from './slots.js';
import { gotDiscarded, gotDiskState, writing } from './harddisks.js';
import { errorText, imageForWorker, refreshImage } from './files.js';
import { answered, imageWritten, noteStored, noteUnsaved } from './stored.js';
import { floppies } from './floppies.js';
import { gotTapeFiles, tape, tapeForWorker, tapeMoved } from './tapes.js';
import { gotState } from './states.js';
import { dropLast, keepLast } from './resume.js';
import { syncSoon } from './folder.js';
import { keepSets } from './sets.js';

export const pendingSettings = new Map();       // settings changed while the machine is starting
export let ending = Promise.resolve();          // resolves when the previous worker has ended
export let firstState = null;                   // state to load at the first start, requested before loading finished
export let boots = 0;           // number of calls of boot() and cancelBoot(), to detect a newer one

let bootEnded = () => {};       // called with true when the machine runs, with false when it was not started
let startText = '';             // message to show when the machine runs
let hinted = false;             // the hint about the BIOS has been shown or is not wanted
let givenFloppies = [];         // ids of the disks given to the worker at its start
let givenTape = null;           // the tape given to the worker at its start
let machineLang = '';           // language last sent to the worker

export const sayAtStart = text => { startText = text; };
export const skipHint = () => { hinted = true; };

export function sendLang() {
  machineLang = Lang.now;
  send({ do: 'language', lang: Lang.now });
}

/* ---- starting ---- */
// Starts the machine, or starts it again. state: contents of a save state to load.
// Returns true when the machine runs, or false if it was not started or was started again.
export async function boot(state = null) {
  if (!emu.power) return false;
  if (!emu.prepared) {
    if (firstState && !state) startText = '';
    firstState = state;
    return false;
  }
  const turn = ++boots, machine = $('machine').value;
  bootEnded(false);
  const result = new Promise(resolve => { bootEnded = resolve; });
  emu.ready = false;
  setTimeout(() => {
    if (turn !== boots || emu.ready) return;
    $('offText').textContent = T('起動中…');
    $('off').hidden = false;
    forgetPicture();
  }, 1000);
  endWorker();
  const audioReady = freshAudio();
  let machineFiles;
  try {
    [machineFiles] = await Promise.all([Machines.files(machine), ending]);
  } catch {
    const text = T('マシン構成を読み込めませんでした。別のマシン構成を選択するか、Machines フォルダをもう一度読み込んでください。');
    if (turn === boots) powerOff(text);
    return false;
  }
  // The previous machine or another tab may have changed the images.
  try {
    for (const image of [...floppies, tape]) if (image) await refreshImage(image);
  } catch (err) {
    if (turn === boots) powerOff(T('読み込めませんでした: ') + errorText(err));
    return false;
  }
  // Another image may be written while this waits.
  for (let last = null; last !== writing;) await (last = writing);
  await audioReady;
  if (turn !== boots) return false;

  setState(RUNNING);
  resetStats();
  showLamps(0);
  settings.stale = false;
  forgetTools();
  pendingSettings.clear();
  for (const slot of slots) slot.states = [null, null];
  startWorker(machine, machineFiles, state);
  return result;
}

function startWorker(machine, machineFiles, state) {
  const worker = emu.worker = new Worker('worker.js');
  worker.onerror = e => {
    if (worker !== emu.worker) return;
    const what = emu.ready ? T('エラーが発生したため、電源を切りました: ') : T('起動できませんでした: ');
    powerOff(what + (e.message || 'worker.js'));
  };
  worker.onmessage = e => { if (worker === emu.worker) receive(e.data); };

  const port = connectAudio();
  machineLang = Lang.now;
  givenFloppies = floppies.map(disk => disk?.id);
  givenTape = tapeForWorker(tape);
  worker.postMessage({
    do: 'start',
    wasm: core,
    port,
    machine,
    builtIn,
    machineFiles,
    state,
    lang: machineLang,
    buffer: +$('buffer').value,
    settings: store.get('settings', ''),
    values: storedValues(),
    theme: themeWanted(),
    tools: openTools(),
    deck: !$('deck').hidden,
    roms: [...roms],
    floppies: floppies.map(imageForWorker),
    tape: givenTape,
    slots: slots.map(({ rom, cart, type, disks }) => ({
      rom: rom && { name: rom.name, key: rom.key, bytes: rom.bytes },
      cart,
      type,
      disks
    }))
  }, [port]);
}

function machineStarted(d) {
  emu.ready = true;
  follow();
  dropLast();
  keepSets();
  if (document.hidden) keepLast();
  bootEnded(true);
  if ($('power').getAttribute('aria-expanded') === 'true') {
    // Opens the menu again, because its items are now enabled.
    Menu.close();
    $('power').click();
  }
  for (const [name, value] of pendingSettings) send({ do: 'set', name, value });
  sendHeldKeys();
  if (Lang.now !== machineLang) sendLang();
  sendChangedImages();
  $('off').hidden = true;
  leds.start({
    turboR: d.turboR,
    floppy: d.drives > 0,
    hard: d.units.some(n => n > 0),
    tape: !d.turboR
  });
  $('cover').hidden = audible();
  slots.forEach((slot, i) => Object.assign(slot, { units: d.units[i], unitsIn: $('machine').value }));
  emu.drives = d.drives;
  emu.cassette = !d.turboR;
  showTypes(d.types);
  showSlots();
  sayStarted(d.missing);
  showEditor();
  sayHint(d.missing);
}

// Images can be changed while the machine is starting. All old ones are ejected first, because an image that is
// inserted while the same one is in a drive takes over its content.
function sendChangedImages() {
  const changed = [0, 1].filter(drive => floppies[drive]?.id !== givenFloppies[drive]);
  const tapeChanged = tape?.id !== givenTape?.id;
  for (const drive of changed) send({ do: 'disk', drive, disk: null });
  if (tapeChanged) send({ do: 'tape', tape: null });
  for (const drive of changed) send({ do: 'disk', drive, disk: imageForWorker(floppies[drive]) });
  if (tapeChanged) send({ do: 'tape', tape: tapeForWorker(tape) });
  else if (tape && tape.readOnly !== givenTape.readOnly) send({ do: 'tapeWritable', on: !tape.readOnly });
}

// missing: [unusable, name] of each ROM file that the machine could not load.
function sayStarted(missing) {
  const files = missing.map(([unusable, name]) =>
    +unusable ? T('{0}（内容不一致）', name) : T('{0} が見つかりません', name));
  const text = lines(startText,
    files.length && T('{0}。「メディア」で登録してください', files.join(T('、'))));
  if (text) say(text, text.length > 40 ? 10000 : 5000);
  startText = '';
}

// Explains once how to get BASIC, if the machine has nothing to start.
function sayHint(missing) {
  if (hinted || missing.length || !Machines.BUNDLED.includes($('machine').value)) return;
  if (floppies.some(Boolean) || tape || slots.some(slot => slot.rom || slot.cart)) return;
  hinted = true;
  const text = $('ownMachines').children.length ? T('BASIC を使用するには、「マシン」でマシン構成を選択してください')
    : T('BASIC を使用するには、「マシン」で BIOS を読み込んでください');
  say(text, 10000);
}

/* ---- messages from the worker ---- */
// The functions by the property that a message of each kind has.
const RECEIVERS = {
  picture: d => takePicture(d, emu.worker),
  tool: d => gotTool(d),
  savesKept: d => answered(d.savesKept),
  unkept: d => answered(d.id, d.unkept),
  kept(d) {
    noteStored(d.kept, d.id);
    syncSoon();
  },
  stateSaved: d => gotState(d),
  floppy: d => imageWritten(d.floppy),
  tapeAt: d => tapeMoved(d.tapeAt, d.pos),
  tapeFiles: d => gotTapeFiles(d),
  lamps: d => showLamps(d.lamps),
  deck: d => controls.set({ now: d.deck }),
  skin: d => theme.draw(d),
  layout: d => theme.set(d.layout),
  tip: d => theme.hint(d.tip),
  event: d => onTheme(d.event, d.a, d.b),
  themes: d => listThemes(d.themes),
  values(d) {
    store.set('values', d.values);
    takeValues(d.values);
  },
  video: d => showVideo(d.video),
  settings: d => store.set('settings', d.settings),
  stats: d => gotStats(d.stats),
  disk: d => gotDiskState(d),
  discarded: d => gotDiscarded(d),
  started: d => machineStarted(d),
  types(d) {
    showTypes(d.types);
    showSlots();
    showEditor();
  },
  unsaved: d => noteUnsaved(d.unsaved, d.id),
  failed: d => failed(d.failed),
  measured: d => gotMeasurement(d.measured)
};

function receive(message) {
  const kind = Object.keys(RECEIVERS).find(name => message[name] !== undefined);
  RECEIVERS[kind]?.(message);
}

function failed(text) {
  if (emu.ready) powerOff(T('エラーが発生したため、電源を切りました: ') + text);
  else powerOff(T('起動できませんでした: ') + text + T('\n別の ROM またはマシン構成を選択してください。'));
}

/* ---- ending ---- */
// The old worker stores the saves and disk changes before it ends. It is terminated after 5 seconds.
export function endWorker() {
  if (!emu.worker) return;
  const old = emu.worker;
  emu.worker = null;
  stopSound();
  ending = new Promise(resolve => {
    old.onmessage = ({ data: d }) => {
      if (d.floppy) imageWritten(d.floppy);
      if (d.tapeAt) tapeMoved(d.tapeAt, d.pos);
      if (d.kept) RECEIVERS.kept(d);
      if (d.unsaved) noteUnsaved(d.unsaved, d.id);
      if (d.ended) resolve();
    };
    old.postMessage({ do: 'end' });
    setTimeout(() => {
      old.terminate();
      resolve();
    }, 5000);
  });
}

// Used when the power is turned off.
export function cancelBoot() {
  boots++;
  bootEnded(false);
  firstState = null;
  startText = '';
  hinted = false;
  endWorker();
}
