// Starts the page: loads the modules, connects the controls that belong to none of them, and restores the choices of
// the user. worker.js runs the emulator.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause

// The first five modules do not depend on the others. The rest import each other in circles, so while a module loads,
// it may use only these five and functions declared with "function" in the others.
import { $, dialogOpen, say, store } from './common.js';
import { emu, send } from './emu.js';
import { Panel } from './rail.js';      // before wait.js, which stops some events
import { unreadable, waitFor, waiting } from './wait.js';
import { relabelAsked } from './cards.js';
import { draw, leds } from './picture.js';
import { layout, showTool, tools } from './toolwindows.js';
import { follow, powerOff, preloadCore, showPower } from './power.js';
import { ending, sendLang } from './boot.js';
import { firstValues, setState, settings, showDeck, takeValues } from './controls.js';
import { theme } from './menus.js';
import { clearShortest, showFastest, showStats } from './meter.js';
import { TAPES, sortFiles } from './files.js';
import { insertRoms, showEditor, showSlots, slots } from './slots.js';
import { floppies, insertDisks } from './floppies.js';
import { findMadeTapes, insertTapes, tape } from './tapes.js';
import { busy, showData, showMachine, showMachines, takeMachines } from './imports.js';
import { loadingState, showStates } from './states.js';
import { showFirst } from './resume.js';
import { ejected, images, stored, unsaved } from './stored.js';
import { bringBack, insertedDone, insertedKept } from './inserted.js';
import { hasUnstoredChanges, showStoredChanges } from './harddisks.js';
import { showFolder } from './folder.js';
import { isWriting } from './lock.js';
import './wholescreen.js';
import './pads.js';
import './keyboard.js';
import './back.js';

const LARGEST_DROP = 64 << 20;          // larger files are hard disk images
const RENEWED = 'bluemsx.renewed';      // message kept over the reload in pageRenew()

/* ---- dropped files ---- */
addEventListener('dragover', e => e.preventDefault());
addEventListener('drop', async e => {
  e.preventDefault();
  const list = [...e.dataTransfer?.files ?? []];
  if (!list.length || dialogOpen()) return;
  if (list.some(file => file.size > LARGEST_DROP && !TAPES.test(file.name))) {
    say(T('HDD イメージは「メディア」で挿入してください'));
    return;
  }
  try {
    const { disks, roms, tapes, all } = await waitFor(() => sortFiles(list));
    if (takeMachines(list, all)) return;
    if (!disks.length && !roms.length && !tapes.length) {
      say(T('ROM、ディスク、テープのイメージが見つかりません'));
      return;
    }
    if (roms.length) await insertRoms(+$('dropSlot').value, roms);
    if (disks.length) await insertDisks(+$('dropDrive').value, disks);
    if (tapes.length) await insertTapes(tapes);
  } catch (err) {
    unreadable(err);
  }
});

/* ---- choices of the user ---- */
Panel.onopen = name => { if (name === 'unit') showData(); };

for (const tool of tools) if (store.get(tool.id, '')) showTool(tool, true);
if (store.get('deck', '')) showDeck(true);

for (const id of ['buffer', 'padMode', 'ledMode', 'dropSlot', 'dropDrive']) {
  const value = store.get(id, null);
  if (value && [...$(id).options].some(option => option.value === value)) $(id).value = value;
}
for (const id of ['padMode', 'dropSlot', 'dropDrive']) $(id).onchange = () => store.set(id, $(id).value);
$('buffer').onchange = () => {
  store.set('buffer', $('buffer').value);
  clearShortest();
  send({ do: 'buffer', ms: +$('buffer').value });
};
leds.setMode($('ledMode').value);
$('ledMode').onchange = () => {
  leds.setMode($('ledMode').value);
  store.set('ledMode', leds.mode);
};
for (const [id, usual] of [['awake', '1'], ['behind', '']]) {
  $(id).checked = store.get(id, usual) === '1';
  $(id).onchange = () => {
    store.set(id, $(id).checked ? '1' : '');
    follow();
  };
}

//webxr aframe integration
const isVrHeadset = /Quest|Pico|Steam|Valve/i. test( navigator. userAgent || '');
$('webxr'). checked = store. get('webxr', isVrHeadset ? '1' : '') === '1';
$('webxr'). onchange = () => {
  store. set('webxr', $('webxr'). checked ? '1' : '');
  window. setWebXREnabled?.($('webxr'). checked);
};
navigator. xr?. isSessionSupported?.('immersive-vr'). then( supported => {
  window. msxVrSupported = !! supported;
  settings. update();
  if ( supported && $('webxr'). checked) window. setWebXREnabled?.( true);
}). catch(() => {});


// Each switch presses the button named in data-shows and follows its state.
for (const box of document.querySelectorAll('[data-shows]')) {
  const button = $(box.dataset.shows);
  const show = () => { box.checked = button.getAttribute('aria-pressed') === 'true'; };
  box.onchange = () => {
    button.click();
    show();
  };
  new MutationObserver(show).observe(button, { attributeFilter: ['aria-pressed'] });
  show();
}

/* ---- language ---- */
$('language').value = Lang.wanted;
$('language').onchange = () => Lang.choose($('language').value);
// Texts written by the scripts are written again. A message already on the page keeps its language.
addEventListener('language', () => {
  Menu.close();
  if (Panel.now) $('panelTitle').textContent = document.querySelector(`[data-panel=${Panel.now}]`).dataset.title;
  $('power').setAttribute('aria-label', emu.power ? T('電源') : T('電源を入れる'));
  settings.relabel();
  theme.relabel();
  layout.relabel();
  setState(emu.state);
  showSlots();
  showEditor();
  showMachines().then(showMachine).catch(() => {});
  showData();
  showStates();
  relabelAsked();
  showFastest();
  showStats();
  if (emu.ready) sendLang();
});

/* ---- about ---- */
$('about').onclick = async () => {
  $('info').showModal();
  $('info').scrollTop = 0;
  const licenses = $('licenses');
  if (licenses.textContent) return;
  try {
    licenses.textContent = await (await fetch('licenses.txt')).text();
  } catch {
    licenses.textContent = T('読み込めませんでした');
  }
};
$('closeInfo').onclick = () => $('info').close();

/* ---- start ---- */
showMachine();
showSlots();
findMadeTapes();
showData();
showFirst();
showFolder();
showStates();
requestAnimationFrame(draw);
requestAnimationFrame(() => setTimeout(bringBack));
showPower(false);
takeValues(firstValues());
preloadCore();

/* ---- used by site/install.js and check.js ---- */
const active = () => emu.power || loadingState || busy > 0 || waiting();
const holdsMedia = () => floppies.some(Boolean) || !!tape
  || slots.some(slot => slot.cart || slot.rom || slot.disks.some(Boolean));

window.pageRunning = active;
// Whether reloading the page would lose data. The inserted media are brought back.
const atRisk = () => active() || isWriting() || dialogOpen() || unsaved.size > 0 || ejected.length > 0
  || images().some(image => image.unsaved)
  || holdsMedia() && !insertedKept();
// The user has to pick hard disk images without a file handle again.
window.pageBusy = () => atRisk()
  || slots.some(({ disks, handles }) => disks.some((file, unit) => file && !handles[unit]));
window.pageSay = say;
window.pageEnd = async () => {
  if (emu.power) {
    powerOff();
    await ending;
  }
  await stored();
  await insertedDone();
};
// Reloads the page, because iOS blurs its top after the screen for saving. text: message to show afterwards. Returns
// false if data could be lost or the page might not load.
window.pageRenew = async text => {
  if (active()) return false;
  await showStoredChanges();            // it waits until the last machine has ended
  await insertedDone();
  const loads = navigator.serviceWorker?.controller || navigator.onLine;
  if (!loads || atRisk() || hasUnstoredChanges() || $('loadAsk').hasChildNodes()) return false;
  try {
    sessionStorage.setItem(RENEWED, text);
    sessionStorage.setItem('bluemsx.updating', '1');    // install.js does not count this opening
  } catch { /* the message is not shown */ }
  location.reload();
  return true;
};
addEventListener('version', () => settings.update());
settings.update();
try {
  const text = sessionStorage.getItem(RENEWED);
  sessionStorage.removeItem(RENEWED);
  if (text) say(text, 10000);
} catch { /* the message is not shown */ }
window.pageReady = true;
