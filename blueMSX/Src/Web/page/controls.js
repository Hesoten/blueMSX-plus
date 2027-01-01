// The settings of the core on the page: the settings panel, the Control Deck, pause and the video output.
// settings.js and deck.js contain the classes.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, say, store } from './common.js';
import { STOPPED, emu, send } from './emu.js';
import { Panel } from './rail.js';
import { drawAgain, screen } from './picture.js';
import { follow, pressPower } from './power.js';
import { boot, pendingSettings } from './boot.js';

/* ---- values of the settings ---- */
// The default settings of the core. They are needed here because settings can be changed before the first start.
const DEFAULTS = [
  'speed=50 reverse=1 vdpSync=0 noLimits=0 vdpCommand=100 fdcTiming=0 hddBoost=1 casBoost=1 videoAuto=1 front=0',
  'pauseSwitch=0 audioSwitch=0 quirk=1 rensha=0 monitor=0 filter=0 gamma=100 brightness=100 contrast=100',
  'saturation=100 deinterlace=1 blend=0 scanlines=0 scanDepth=0 scanAuto=1 scanBright=100 scanShape=50 ghost=0',
  'ghostWidth=2 scaling=1 aspect=0 crop=0 cropLeft=0 cropRight=0 cropTop=0 cropBottom=0 border=0 stereo=1',
  'useMusic=1 useAudio=1 useMoon=1 music=2 audio=1 opllFilter=0 opllLow=5000 printer=0 musicEmu=1',
  'musicEmuOn=1 musicNuked=0 musicNukedOn=0 musicBlue=0 musicBlueOn=0 audioEmu=1 audioEmuOn=1 audioOpen=0',
  'audioOpenOn=0 audioBlue=0 audioBlueOn=0 volume0=100 volume1=100 volume2=95 volume3=95 volume4=95 volume5=95',
  'volume6=65 volume7=95 volume8=50 volume9=90 volume10=75 volume11=95 volume12=95 volume13=90'
].join(' ');

// Returns the settings that were stored for the core.
export function storedValues() {
  // Disk and tape acceleration is on by default, unlike in the Windows version. The defaults are added only once, so
  // that the user can turn them off.
  const usual = { sped: 'fdcTiming=0 hddBoost=1', spedTape: 'casBoost=1' };
  for (const [flag, values] of Object.entries(usual)) {
    if (store.get(flag, '')) continue;
    store.set('values', store.get('values', '') + ' ' + values);
    store.set(flag, '1');
  }
  return store.get('values', Object.values(usual).join(' '));
}

export const firstValues = () => DEFAULTS + ' ' + storedValues();

// Shows the settings of the core. text: name=value pairs, separated by spaces.
export function takeValues(text) {
  const values = {};
  for (const pair of text.split(' ')) {
    const [name, value] = pair.split('=');
    if (name) values[name] = +value;
  }
  screen.values = values;
  drawAgain();
  settings.took(values);
  $('videoAuto').checked = !!values.videoAuto;
  controls.set({ speed: values.speed });
}

// Applies a setting that the user has changed.
function changeValue(name, value) {
  const { values } = screen;
  values[name] = value;
  if (name === 'speed') controls.set({ speed: value });
  drawAgain();
  if (!emu.worker) {
    // A sound engine that is enabled now is available after the start.
    if (name + 'On' in values) values[name + 'On'] = value;
  } else if (emu.ready) {
    send({ do: 'set', name, value });
  } else {
    pendingSettings.set(name, value);
  }
  store.set('values', Object.entries(values).map(pair => pair.join('=')).join(' '));
}

/* ---- settings panel ---- */
export const LANGUAGE_TAB = 3;

// Controls in index.html that the panel shows a copy of.
const ownControls = Object.fromEntries(
  ['about', 'buffer', 'language', 'dropSlot', 'dropDrive', 'awake', 'behind', 'webxr'].map(id => [id, () => $(id)]));

export const settings = new SettingsPanel(document.querySelector('[data-panel=setup]'), ownControls, changeValue,
  () => boot());

export function openSettings(tab) {
  settings.show(tab);
  Panel.open('setup');
}

/* ---- Control Deck ---- */
export const controls = new Deck($('deck').firstChild, {
  run(e) {
    if (emu.power) pause();
    else pressPower(e.currentTarget, 'above', !e.detail);
  },
  step: (way, change) => send({ do: 'step', way, change }),
  hold: (which, on) => send({ do: 'hold', which, on }),
  speed(value) {
    if (settings.values.speed !== undefined) {
      settings.values.speed = value;
      settings.update();
    }
    settings.change('speed', value);
  },
  say
});

export function showDeck(on) {
  $('deck').hidden = !on;
  $('showDeck').setAttribute('aria-pressed', on);
  store.set('deck', on ? '1' : '');
  controls.letGo();
  controls.set({});
  send({ do: 'deck', on });
}
$('showDeck').onclick = () => showDeck($('deck').hidden);

/* ---- running, paused and stopped ---- */
// Label of the button that continues. A stopped machine is started again.
export const continueLabel = () => emu.state === STOPPED ? T('実行') : T('再開');

export function setState(state) {
  emu.state = state;
  follow();
  controls.set({ state: emu.power ? state : STOPPED });
  $('paused').hidden = !state;
  $('paused').setAttribute('aria-label', continueLabel());
}

export function pause() {
  if (emu.state === STOPPED) boot();
  else if (emu.ready) send({ do: 'pause' });
}
$('paused').onclick = pause;

/* ---- video output ---- */
// The video output can be selected if a cartridge has its own video chip.
let chips = [];

export const severalChips = () => chips.length > 1;

export function showVideo(list) {
  chips = list;
  $('videoRow').hidden = $('videoAutoRow').hidden = !severalChips();
  $('videoOut').replaceChildren(...chips.map(({ name, on }, i) => new Option(name, i, on, on)));
}
$('videoOut').onchange = () => send({ do: 'video', index: +$('videoOut').value });
$('videoAuto').onchange = () => send({ do: 'set', name: 'videoAuto', value: +$('videoAuto').checked });

export const videoMenu = () => [
  ...chips.map(({ name, on }, index) => ({ label: name, on, act: () => send({ do: 'video', index }) })),
  null,
  { label: T('ビデオチップの自動認識'), on: $('videoAuto').checked, act: () => $('videoAuto').click() }
];
