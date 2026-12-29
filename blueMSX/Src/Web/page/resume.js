// Resuming after the browser has closed the page in the background, which Android and iPadOS may do at any time.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, lines } from './common.js';
import { PAUSED, RUNNING, STOPPED, emu, send } from './emu.js';
import { askForAccess, askForImages, hasUnstoredChanges } from './harddisks.js';
import { loadState, takeState } from './states.js';
import { powerOff, powerOn, showPowerMenu, storeAll } from './power.js';
import { pause } from './controls.js';
import { ending } from './boot.js';
import { runningSomewhere } from './lock.js';
import { dropSets } from './sets.js';
import { choose } from './cards.js';
import { Panel } from './rail.js';
import { Stopped, waitFor } from './wait.js';
import { isZip, needsSavingScreen } from './files.js';
import { unsaved } from './stored.js';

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
    const attempts = lastDone.then(async () => {
      const done = await attempt() || await attempt();
      if (!done) send({ do: 'release' });       // there is no state that later changes must match
      return done;
    });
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

// Time in ms after which the screen for saving is taken as not opened. iOS writes the file first, so it is longer when
// no machine has to wait for the end.
const returnWithin = () => emu.power ? 15000 : 60000;

// Clicks a link that saves a file in the app on the home screen of iOS, and resolves after the return from the screen
// for saving with which iOS replaces the page.
function openSavingScreen(link) {
  return new Promise(resolve => {
    addEventListener('pageshow', resolve, { once: true });
    setTimeout(resolve, returnWithin());
    link.click();
  });
}
const savingScreenOpens = () =>
  T('次の画面で保存してください。保存が終わっても画面は変わらないため、少し待ってから × で閉じてください。');

// Whether there are changes that the browser cannot store.
const isLosing = () => !!unsaved.size || hasUnstoredChanges();

// Opens the screen for saving after asking the user, because iOS may drop the page meanwhile. Throws an AbortError if
// the user cancels.
// asked: the user has already agreed, and no machine runs.
export async function leaveFor(link, name, asked) {
  if (asked) {
    await openSavingScreen(link);
    return;
  }
  const canceled = new DOMException('', 'AbortError');
  if (storing || leaving) throw canceled;
  let clicked = false;
  try {
    const resumable = await prepareToLeave();
    // An exported zip contains the changes that the browser cannot store.
    const losing = !isZip({ name }) && isLosing();
    const restarts = T('戻ったときに、ゲームなどが最初からになっていることがあります。続けたい場合は、いったんキャンセルして、「ステート」の「クイックセーブ」で保存してください。');
    const loses =
      T('戻ったときに、ゲームの進行状況や最近のセーブデータなどが失われていることがあります。残したい場合は、いったんキャンセルし、ゲームの中でセーブしてから、「マシン」の「書き出す」を実行してください。');
    const text = lines(savingScreenOpens(), losing ? loses : !resumable && restarts);
    const save = () => {
      clicked = true;
      return openSavingScreen(link);
    };
    await choose(text, [T('保存に進む')], label => ({ label, now: false, act: save }));
  } finally {
    stay();
  }
  if (!clicked) throw canceled;
}

export let asking = false;      // the machine is paused for an export, so the lock screen must not continue it

// Exports a hard disk image with the power off, because a running machine could change it. The state is stored first,
// so that the user can resume. build() returns the image, and save(image, asked) saves it, with asked as in leaveFor().
// Throws Stopped if the user cancels.
export async function exportWithPowerOff(build, save) {
  // Turning the power off would lose changes that are not stored.
  if (!emu.ready || emu.state === STOPPED || isLosing()) {
    await save(await build());
    return;
  }
  if (storing || leaving || asking) throw new Stopped();
  const wasRunning = emu.state === RUNNING;
  let image, saved, resumable;
  asking = true;
  try {
    if (wasRunning) pause();
    await waitFor(async job => {
      job.tell(T('書き出しの準備をしています…'));
      job.keep(true);
      resumable = await prepareToLeave();
      image = await build();
    });
    if (!isLosing()) {
      if (emu.state !== PAUSED) throw new Stopped();
      const opensScreen = needsSavingScreen(image);
      const text = T('MSX の電源を切ってから書き出します。')
        + (resumable ? T('あとで「前回の続きから再開」で続きに戻れます。')
          : T('この場面からは再開できません。今の状態を残したい場合は、キャンセルしてゲームの中でセーブしてください。'))
        + T('ゲームのセーブ中や、ディスクへの書き込み中は、キャンセルして終わるのを待ってください。');
      const turnOff = () => {
        if (resumable) attempted = false;       // stay() must not delete the state
        powerOff();
        Panel.open('');         // it may cover the button for resuming
        stay();
        saved = save(image, opensScreen);       // at once, because browsers require a press for it
      };
      await choose(lines(text, opensScreen && savingScreenOpens()), [T('電源を切って書き出す')],
        label => ({ label, now: false, act: turnOff }));
      if (!saved) throw new Stopped();
    }
  } finally {
    asking = false;
    if (!saved) {
      stay();
      if (wasRunning && emu.state === PAUSED) pause();
    }
  }
  if (saved) offerStored().catch(() => {});
  await (saved ?? save(image));
}

// Offers to resume after the machine has ended, if its last data did not delete the state.
async function offerStored() {
  await Promise.all([ending, lastDone]);
  const found = (await Vault.keys('sync')).includes('last');
  if (!emu.power) offer(found);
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
