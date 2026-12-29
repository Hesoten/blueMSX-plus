// Resuming after the browser has closed the page in the background, which Android and iPadOS may do at any time.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $ } from './common.js';
import { emu, send } from './emu.js';
import { askForAccess, askForImages } from './harddisks.js';
import { loadState, takeState } from './states.js';
import { powerOff, powerOn, showPowerMenu, storeAll } from './power.js';
import { runningSomewhere } from './lock.js';
import { dropSets } from './sets.js';

// The state of the machine is stored when the page is hidden. It is deleted when the page is shown again, because the
// disks may change after that.
let lastDone = Promise.resolve();       // the changes of the stored state are made one after another

// The steps after the first press of Android's back button. In both, the state is kept although the page is visible,
// and nothing else may be stored, because that could delete the state.
export let storing = false;     // the state is being stored
export let leaving = false;     // the app may be closing
let attempted = false;          // a state may have been stored for this

export function keepLast() {
  if (!emu.worker || !emu.ready || storing || leaving) return;
  lastDone = lastDone.then(storeState).catch(() => {});
}

// Returns whether the state was stored. It is not if the machine has written data in the meantime.
async function storeState() {
  try {
    const { info, bytes, complete, media } = await takeState('', true);
    const wanted = (document.hidden || storing || leaving) && emu.power && complete;
    if (wanted) await Vault.put('sync', 'last', { ...info, bytes, media, last: true });
    return wanted;
  } finally {
    if (!storing && !leaving && (!document.hidden || $('behind').checked)) send({ do: 'release' });
  }
}

// Stores the state before the app may be closed, and keeps it until stay(). Returns false if it could not be stored.
export async function prepareToLeave() {
  let stored = true;
  attempted = emu.worker && emu.ready;
  if (attempted) {
    storing = true;
    const attempt = () => storeState().catch(() => false);
    const attempts = lastDone.then(async () => await attempt() || await attempt());
    lastDone = attempts;
    stored = await Promise.race([attempts, new Promise(resolve => setTimeout(resolve, 5000, false))]);
  }
  leaving = true;
  storing = false;
  return stored;
}

// Continues normally, because the app was not closed after prepareToLeave().
export function stay() {
  leaving = false;
  if (document.hidden) storeAll();
  if (attempted && (!document.hidden || !emu.power)) dropLast();
}

export function dropLast() {
  offer(false);
  lastDone = lastDone.then(() => {
    send({ do: 'release' });
    return Vault.remove('sync', 'last');
  }).catch(() => {});
}

// Shows two buttons, for resuming and for starting from the beginning, or only one that turns the power on.
function offer(found) {
  if (!found && !$('starts').hidden && !emu.power) Menu.close();        // it may be the menu with the same two items
  $('starts').hidden = !found;
  showPowerMenu();
}

// Offers to resume if there is a stored state and no machine runs.
export async function showLast() {
  if (await runningSomewhere() || emu.power) return;
  const found = (await Vault.keys('sync')).includes('last');
  offer(found);
  if (!found) dropSets();
}

export let deciding = true;     // it is not known yet which buttons to show, so none is shown and none can be used

// Shows the buttons after the page is opened. A press before that could start normally and delete the state.
export async function showFirst() {
  await showLast().catch(() => {});
  deciding = false;
  $('off').classList.remove('wait');
}

export const cannotResume = () =>
  T('ディスク、テープ、または SRAM が変更されたため、前回の続きから再開できません。');

$('lastRun').onclick = async () => {
  const readLast = () => Vault.get('sync', 'last').catch(() => null);
  // Turning the power on first keeps the audio output within the tap.
  const on = powerOn();
  askForAccess();
  const found = await readLast();
  if (found) await askForImages(found);
  if (!await on) return;
  // Synchronization may have changed the disks and deleted the state.
  const state = await readLast();
  if (state) {
    loadState(async () => state);
    return;
  }
  offer(false);
  powerOff(cannotResume());
};
