// State of the emulated machine that several scripts use. worker.js runs the machine.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause

export const RATE = 44100;      // audio frames per second of the core

// Codes of keys with a special treatment (EC_* in InputEvent.h).
export const CAPS = 66, KANA = 71, PAUSE = 72;

export const RUNNING = 0, PAUSED = 1, STOPPED = 2;

export const emu = {
  worker: null,
  power: false,         // turned on by the user, although the machine may still be starting
  prepared: false,      // powerOn() has loaded everything and holds the lock, so a machine can start
  ready: false,         // the machine has started and accepts settings
  state: RUNNING,
  drives: null,         // number of floppy drives of the running machine, null if unknown
  cassette: null        // whether the running machine has a cassette port, null if unknown
};

export const send = message => emu.worker?.postMessage(message);
