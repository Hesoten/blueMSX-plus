// Turning the machine on and off, and what follows from it: the screen shown without a machine, sleep and background.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $ } from './common.js';
import { PAUSED, RUNNING, STOPPED, emu, send } from './emu.js';
import { Panel, peek } from './rail.js';
import { ctx, stuck, closeSound, freshAudio, openSound, renewAudio, playBehind } from './sound.js';
import { leaveLock, takeLock } from './lock.js';
import { boot, boots, cancelBoot, firstState } from './boot.js';
import { forgetPicture, leds } from './picture.js';
import { forgetTools } from './toolwindows.js';
import { clearStats } from './meter.js';
import { controls, pause, setState, settings, showVideo } from './controls.js';
import { runMenu, startMenu, theme } from './menus.js';
import { showLamps } from './keyboard.js';
import { allUp } from './keys.js';
import { romsLoaded, showEditor } from './slots.js';
import { showMedia } from './media.js';
import { askForAccess, askForRemembered, showStoredChanges } from './harddisks.js';
import { machinesLoaded } from './imports.js';
import { syncAtStart, syncing, syncNow } from './folder.js';
import { stored } from './stored.js';
import { broughtBack } from './inserted.js';
import { deciding, dropLast, keepLast, leaving, showLast, storing } from './resume.js';

/* ---- on and off ---- */
export function showPower(on, text = '') {
  emu.power = settings.live = on;
  if (!on) controls.set({ state: STOPPED });
  $('app').classList.toggle('on', on);
  $('power').setAttribute('aria-label', on ? T('電源') : T('電源を入れる'));
  if (!on) Menu.close();
  showPowerMenu();
  $('measure').disabled = $('shoot').disabled = !on;
  $('offText').textContent = text;
  $('off').classList.toggle('busy', on);
}

// Tells screen readers whether the power button of the rail opens a menu.
export function showPowerMenu() {
  if (emu.power || !$('starts').hidden) {
    $('power').setAttribute('aria-haspopup', 'menu');
  } else {
    $('power').removeAttribute('aria-haspopup');
    $('power').removeAttribute('aria-expanded');
  }
}

export function powerOff(text = '') {
  cancelBoot();
  forgetPicture();
  clearStats();
  emu.drives = emu.cassette = null;
  showVideo([]);
  setState(RUNNING);
  emu.ready = false;
  $('off').hidden = false;
  $('cover').hidden = true;
  settings.stale = false;
  showPower(false, text);
  follow();
  theme.set(null);
  showLamps(0);
  leds.stop();
  forgetTools();
  settings.update();
  showMedia();
  showStoredChanges();
  showEditor();
  closeSound();
  leaveLock();
  $('chooseBox').close();       // cancels loading a state that waits for an image
}

let preparing = null;           // resolves when the core and the stored data have been loaded
let turns = 0;                  // number of calls of powerOn(), to detect a newer one

// Must be called from a user gesture, because browsers block audio otherwise. Returns true if a machine can start.
export async function powerOn() {
  const turn = ++turns;
  emu.prepared = false;
  if ($('behind').checked) playBehind(true);      // within the user gesture, because Safari refuses it later
  showPower(true, core ? T('起動中…') : T('読み込み中…'));
  dispatchEvent(new Event('poweron'));
  const audioStarted = freshAudio();
  openSound();
  if (!await takeLock()) {
    if (turn === turns) powerOff(T('別のタブで動作中です。もう一度押すと、そのタブのエミュレータを停止して起動します。'));
    return false;
  }
  if (!emu.power) {
    leaveLock();
    return false;
  }
  if (!preparing) {
    loading ??= loadCore();
    preparing = Promise.all([loading, romsLoaded, machinesLoaded]);
  }
  try {
    await Promise.all([audioStarted, preparing, syncing, syncAtStart(), broughtBack()]);
    if (turn !== turns) return false;
  } catch (err) {
    if (turn !== turns) return false;
    loading = preparing = null;
    powerOff(T('読み込めませんでした: ') + err.message);
    return false;
  }
  emu.prepared = true;
  if (emu.power) $('offText').textContent = T('起動中…');
  return emu.power;
}

/* ---- loading the core ---- */
export let core = null;         // the compiled core.wasm, which every worker uses
export let builtIn = null;      // [path under /Machines, bytes] of each file of the built-in machines and shared ROMs
let loading = null;             // resolves when the core is loaded, null if it has to be loaded again

// Loads the core before the machine is turned on for the first time. An error is shown only then.
export function preloadCore() {
  loading = loadCore();
  loading.catch(() => { loading = null; });
}

async function loadCore() {
  const megabytes = bytes => (bytes / 1048576).toFixed(1);
  // The size of both files in bytes, which is present only on the deployed site.
  const total = +document.querySelector('meta[name=bluemsx-size]')?.content;
  const ofTotal = total ? ' / ' + megabytes(total) : '';
  let size = 0;
  const download = async name => {
    const response = await fetch(name);
    if (!response.ok) throw new Error(name + ': HTTP ' + response.status);
    const reader = response.body.getReader(), parts = [];
    for (;;) {
      const { done, value } = await reader.read();
      if (done) return new Blob(parts);
      parts.push(value);
      size += value.length;
      if (emu.power) $('offText').textContent = T('読み込み中（{0}{1} MB）', megabytes(size), ofTotal);
    }
  };

  const zip = await download('machines.zip');
  let files;
  try {
    files = await Promise.all((await unzip(zip, Infinity)).map(async ([path, read]) => [path, await read()]));
  } catch (err) {
    throw new Error('machines.zip: ' + err.message);
  }
  const wasm = await WebAssembly.compile(await (await download('core.wasm')).arrayBuffer());
  core = wasm;
  builtIn = files;
  window.pageLoaded = true;
}

/* ---- buttons ---- */
async function start() {
  if (emu.power || deciding) return;
  const on = powerOn(), access = askForAccess();
  if (!await on) return;
  const turn = boots, ready = !!firstState || await askForRemembered(access);
  if (boots !== turn) return;           // a state was loaded or the power was turned off
  if (ready) boot(firstState);
  else powerOff();
}
$('go').onclick = $('fresh').onclick = start;

// A button outside the picture was pressed while the power is off: with a stored state, a menu beside the button has
// the same two items as the picture. byKey: pressed with a key.
export function pressPower(button, side, byKey) {
  if (deciding) return;
  if ($('starts').hidden) start();
  else Menu.toggle(button, startMenu(), side, byKey);
}

// Turning the power on takes one press. Turning it off or resetting can lose data, so both need a second press in the
// menu.
$('power').onclick = e => {
  Panel.open('');
  const side = $('rail').offsetWidth > $('rail').offsetHeight ? 'above' : 'right';
  if (emu.power || !$('starts').hidden) peek(true);
  if (emu.power) Menu.toggle($('power'), runMenu(), side, !e.detail);
  else pressPower($('power'), side, !e.detail);
};
$('offMachine').onclick = () => Panel.open('unit');
$('resume').onclick = () => {
  openSound();
  if (stuck) renewAudio().then(() => { $('cover').hidden = ctx.state === 'running'; });
  if (emu.state === PAUSED) pause();
};

/* ---- sleep and background ---- */
let wakeLock = null, requesting = false;

async function keepAwake() {
  const wanted = () => emu.power && emu.ready && !emu.state && !document.hidden && $('awake').checked;
  const active = () => !!wakeLock && !wakeLock.released;
  if (requesting || !navigator.wakeLock) return;
  requesting = true;
  let failed = false;
  try {
    if (wanted() && !active()) wakeLock = await navigator.wakeLock.request('screen');
    if (!wanted()) await wakeLock?.release();
  } catch {
    failed = true;      // refused, for example when the battery is low
  }
  requesting = false;
  if (wanted() !== active() && !document.hidden && !failed) keepAwake();
}

// Updates the sleep and background playback after the machine, the page or a setting has changed.
export function follow() {
  const playing = emu.power && emu.ready && !emu.state && $('behind').checked;
  keepAwake();
  playBehind(playing);
  if (document.hidden && !playing) closeSound();
  else if (emu.power) openSound();
  // The delay does not matter in the background, where the browser may slow the page down.
  send({ do: 'buffer', ms: document.hidden && playing ? 400 : +$('buffer').value });
}

// While the machine runs in the background, the state for resuming is stored once a minute.
setInterval(() => {
  if (document.hidden && emu.power && ctx?.state === 'running') keepLast();
}, 60000);

// Stores everything, because the browser may close the page in the background.
export function storeAll() {
  keepLast();
  stored().then(() => syncNow()).catch(() => {});
}

document.addEventListener('visibilitychange', () => {
  if (!document.hidden && !emu.power) showLast().catch(() => {});
  if (!ctx) return;
  allUp();
  follow();
  if (storing || leaving) return;       // stay() does this later
  if (document.hidden) storeAll();
  else if (emu.power && emu.ready) dropLast();
});
addEventListener('pageshow', () => { if (ctx) follow(); });
