// The lock that allows only one tab at a time to run a machine. Two tabs would overwrite each other's disks and saves.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { emu } from './emu.js';
import { powerOff } from './power.js';
import { ending } from './boot.js';

const otherTabs = 'BroadcastChannel' in window ? new BroadcastChannel('bluemsx') : null;
let release = null;             // releases the lock, null while this tab does not hold it
let takeOver = false;           // the next request turns off the machine of the other tab
let users = 0;                  // number of active calls of exclusive()

if (otherTabs) {
  otherTabs.onmessage = e => {
    if (e.data === 'off' && emu.power) powerOff(T('別のタブで起動したため、電源を切りました。'));
  };
}

const request = options => new Promise(resolve => {
  navigator.locks.request('bluemsx-running', options, lock => {
    resolve(!!lock);
    // The lock is held until this promise is resolved.
    return lock && new Promise(done => { release = done; });
  }).catch(() => resolve(false));
});

// Returns false if another tab runs a machine. A second call then takes the lock from that tab.
export async function takeLock() {
  if (release || !navigator.locks) return true;
  if (takeOver) {
    takeOver = false;
    otherTabs?.postMessage('off');
    // A suspended tab does not answer and writes nothing, so its lock is stolen after 6 seconds.
    if (!await request({ signal: AbortSignal.timeout(6000) })) await request({ steal: true });
    return true;
  }
  if (await request({ ifAvailable: true })) return true;
  takeOver = true;
  return false;
}

// Releases the lock when the data of the last machine is stored, unless the lock is still needed.
export async function leaveLock() {
  await ending;
  if (emu.power || users) return;
  release?.();
  release = null;
}

// Runs act with the lock held, so that no other tab overwrites what act writes to the database.
// Throws an error with elsewhere set if another tab holds the lock.
export async function exclusive(act) {
  if (!await takeLock()) {
    takeOver = false;
    const text = T('別のタブで動作中です。そのタブのエミュレータを停止してから、もう一度実行してください');
    throw Object.assign(new Error(text), { elsewhere: true });
  }
  users++;
  try {
    return await act();
  } finally {
    users--;
    leaveLock();
  }
}

export const isWriting = () => users > 0;

export async function runningSomewhere() {
  return !!navigator.locks && (await navigator.locks.query()).held.some(lock => lock.name === 'bluemsx-running');
}
