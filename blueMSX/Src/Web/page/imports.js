// The machine configurations, SRAM and themes that the user has imported, and the choice of the machine.
// machines.js stores the files.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, lines, onAndroid, say, store } from './common.js';
import { emu } from './emu.js';
import { Panel } from './rail.js';
import { Stopped, onPicked, waitFor } from './wait.js';
import { ask, card, deleteTwice } from './cards.js';
import { errorText, isZip, storeErrorText } from './files.js';
import { loadRoms, showSlots } from './slots.js';
import { boot, endWorker, ending } from './boot.js';
import { stored } from './stored.js';
import { exclusive } from './lock.js';
import { themesDeleted } from './themes.js';
import { takeExport } from './backup.js';

/* ---- choice of the machine ---- */
export function showMachine() {
  $('machineName').textContent = $('offMachine').textContent = $('machine').selectedOptions[0].text;
}

function chooseMachine(name) {
  $('machine').value = name;
  store.set('machine', name);
  showMachine();
  $('machine').parentNode.classList.remove('next');
  if (emu.power) say(T('マシン構成を変更し、再起動しました'));
  boot();
}
$('machine').onchange = () => chooseMachine($('machine').value);

export const machineOption = name => [...$('machine').options].find(option => option.value === name);
const isBundled = name => Machines.BUNDLED.includes(name);

// Lists the machines of the user and returns the names of the usable ones.
export async function showMachines() {
  const { ready, short } = await Machines.list();
  const group = $('ownMachines'), selected = $('machine').value;
  group.replaceChildren(...ready.map(name => new Option(name, name)));
  group.hidden = !ready.length;
  $('machine').value = selected;
  if (!$('machine').value) $('machine').value = Machines.BUNDLED[0];
  $('shortBox').hidden = !short.length;
  $('shortCount').textContent = T('ROM が不足しているマシン構成（{0}）', short.length);
  $('shortList').textContent = short.map(([name, files]) => `${name}\n  ${files.join('\n  ')}`).join('\n');
  $('machineCount').textContent = T('{0} 個', ready.length);
  $('clearMachines').disabled = !ready.length && !short.length;
  return ready;
}

async function selectLastMachine() {
  try {
    await showMachines();
    const last = store.get('machine', '');
    if (machineOption(last)) $('machine').value = last;
    showMachine();
  } catch { /* the bundled machines can be used without the database */ }
}
export const machinesLoaded = selectLastMachine();

/* ---- stored data ---- */
export async function showData() {
  const saves = await Machines.saves().catch(() => []);
  $('saveCount').textContent = T('{0} 件', saves.length);
  $('clearSaves').disabled = !saves.length;
  // Games on disk save to the disk image, so changed disks are listed separately from the SRAM files.
  const disks = await Vault.count('disks').catch(() => 0);
  $('diskCount').textContent = T('{0} 件', disks);
  $('diskRow').hidden = !disks;
  const themes = await Machines.themes().catch(() => []);
  $('themeCount').textContent = T('{0} 個', themes.length);
  $('themeRow').hidden = !themes.length;
}

deleteTwice($('clearMachines'), async () => {
  try {
    await Machines.clear('machines');
  } catch (err) {
    say(T('削除できませんでした: ') + errorText(err));
    return;
  }
  $('machine').parentNode.classList.remove('next');
  const wasOwn = !isBundled($('machine').value);
  await showMachines();
  say(T('マシン構成を削除しました'));
  if (wasOwn) chooseMachine(Machines.BUNDLED[0]);
});

deleteTwice($('clearSaves'), async () => {
  endWorker();
  await ending;
  try {
    await exclusive(() => Machines.clear('saves'));
    say(T('SRAM を削除しました'));
  } catch (err) {
    say(T('削除できませんでした: ') + errorText(err));
  }
  showData();
  boot();
}, 'MegaFlashROM SCC+ SD のフラッシュメモリの内容も削除されます');       // T later

deleteTwice($('clearThemes'), async () => {
  try {
    await Machines.clear('themes');
    themesDeleted();
    say(T('テーマを削除しました'));
  } catch (err) {
    say(T('削除できませんでした: ') + errorText(err));
  }
  showData();
});

/* ---- importing ---- */
export const tellLoad = text => { $('loadSay').textContent = text; };

// Number of imports and exports in progress. Reloading the page would interrupt them.
export let busy = 0;
export async function whileBusy(act) {
  busy++;
  try {
    return await act();
  } finally {
    busy--;
  }
}

// The file input has no accept list, because Safari on an iPad may then not allow a zip file to be picked.
$('load').onclick = e => {
  const items = [
    { label: T('フォルダ（Machines、SRAM など）…'), act: () => $('loadFolder').click() },
    { label: T('zip ファイル…'), act: () => $('loadZip').click() }
  ];
  Menu.toggle(e.currentTarget, items, 'below', !e.detail);
};
onPicked($('loadFolder'), takeIn);
onPicked($('loadZip'), ([file]) => {
  if (isZip(file)) takeIn(file);
  else tellLoad(T('{0} は zip ファイルではありません。', file.name));
});

// Imports a zip of machines that was picked as a ROM, disk or tape. all: the files in it.
// Returns false for other files.
export function takeMachines(list, all) {
  if (list.length !== 1 || !isZip(list[0]) || !all.some(file => /^config\.ini$/i.test(file.name))) return false;
  Panel.open('unit');
  takeIn(list[0]);
  return true;
}

// Imports data from the device. source: a zip file, or an array with the files of a folder.
async function takeIn(source) {
  tellLoad('');
  $('loadAsk').replaceChildren();
  try {
    await waitFor(job => whileBusy(() => importFiles(source, job)).finally(() => { showData(); }));
  } catch (err) {
    const canceled = err instanceof Stopped;
    tellLoad(canceled ? T('読み込みをキャンセルしました。') : T('読み込めませんでした: ') + storeErrorText(err));
  }
}

async function importFiles(source, job) {
  // [path, read, size] of each file
  const entry = file => [file.webkitRelativePath || file.name, () => file.arrayBuffer(), file.size];
  const list = source instanceof File ? await unzip(source, Vault.LARGEST) : source.map(entry);
  const withoutTop = list.map(([path, ...rest]) => [path.slice(path.indexOf('/') + 1), ...rest]);
  const exported = [list, withoutTop].find(Vault.isExport);
  const zips = exported || source instanceof File ? [] : source.filter(isZipOfFolder);
  const found = Machines.sort(zips.length ? source.filter(file => !zips.includes(file)).map(entry) : list);
  await addFromZips(found, zips, job);
  const hasMachines = found.machines.length || found.themes.length;
  if (exported) {
    job.keep(true);
    await takeExport(exported);
    job.keep(false);
    // An exported folder can also contain the Machines and Themes folders of the Windows version.
    if (hasMachines) await addMachines({ ...found, saves: [] }, job, $('loadSay').textContent);
  } else if (hasMachines) {
    await addMachines(found, job);
  } else if (found.saves.length) {
    await addSaves(found.saves, job);
  } else {
    throw new Error(T('Machines、SRAM、Themes フォルダのいずれも見つかりません'));
  }
}

// Whether a file is directly in the picked folder and has the name of a zip of one of the three folders.
const isZipOfFolder = ({ name, webkitRelativePath: path }) =>
  path.split('/').length === 2 && /^(machines|sram|themes)[^/]*\.zip$/i.test(name);

// Adds the files in zips to found, the result of Machines.sort(), for each kind that has no files yet. A newer zip
// replaces files of the same name.
async function addFromZips(found, zips, job) {
  const missing = Object.keys(found).filter(kind => !found[kind].length);
  for (const zip of zips.sort((a, b) => a.lastModified - b.lastModified)) {
    job.check();
    const files = await unzip(zip, Vault.LARGEST).catch(err => {
      throw new Error(`${zip.name}: ${errorText(err)}`);
    });
    const inside = Machines.sort(files);
    for (const kind of missing) found[kind] = [...new Map([...found[kind], ...inside[kind]])];
  }
}

// Imports machines and themes, with the SRAM files beside them. before: the first line of the result.
async function addMachines(found, job, before = '') {
  await stored();
  const wasRunning = !!emu.worker;
  let added, partly = false;
  try {
    const add = () => Machines.add(found, (done, all) => {
      job.check();
      job.tell(T('読み込み中（{0} / {1}）', done, all));
    }, () => { partly = true; }, endMachine);
    const addsSaves = (await Machines.newSaves(found.saves)).length > 0;
    added = await (addsSaves ? exclusive(add) : add());
    job.keep(true);
  } catch (err) {
    await loadRoms();
    await showMachines();
    showSlots();
    if (partly && err instanceof Stopped) {
      tellLoad(T('読み込みをキャンセルしました。一部のデータは読み込み済みです。'));
    }
    throw err;
  } finally {
    if (wasRunning && !emu.worker) boot();
  }
  await loadRoms();
  const ready = await showMachines();
  showSlots();
  const folders = found.machines.map(([path]) => path.match(/^([^/]+)(\/config\.ini|\.zip)$/i)?.[1]);
  const names = new Set(folders.filter(name => name && !isBundled(name)));
  const usable = [...names].filter(name => ready.includes(name)).length, unusable = names.size - usable;
  // Highlights the machine selector until the user selects a machine.
  if (usable && isBundled($('machine').value)) {
    $('machine').parentNode.classList.add('next');
    $('machine').parentNode.scrollIntoView({ block: 'center' });
  }
  const { roms, saves, left, themes } = added;
  tellLoad(lines(
    before || T('読み込みました。'),
    usable && T('使用できるマシン構成: {0} 個', usable),
    unusable && T('ROM がないため使用できないマシン構成: {0} 個', unusable),
    roms.length && T('カートリッジ用の ROM: {0}', roms.join(T('、'))),
    saves && T('SRAM: {0} 件', saves),
    left && T('SRAM {0} 件は、同じ名前のデータがあるため読み込みませんでした。', left),
    themes && T('テーマ: {0} 個（次回の起動時から「表示」で選択できます）', themes)));
}

// Ends the machine before SRAM files are imported, because it would overwrite them when it saves its own.
function endMachine() {
  endWorker();
  return ending;
}

// Imports SRAM files. Asks first if some would be overwritten.
async function addSaves(list, job) {
  const names = new Set((await Machines.saves()).map(([name]) => name));
  const same = list.filter(([name]) => names.has(name)).length;
  job.check();
  if (!same) {
    job.keep(true);
    await writeSaves(list);
    return;
  }
  tellLoad('');
  const overwrite = () => waitFor(later => {
    later.keep(true);
    return writeSaves(list);
  });
  ask('loadAsk', () => [
    card(T('SRAM の読み込み'), T('{0} 件', list.length), T('同じ名前の SRAM {0} 件を上書きします。', same), [
      [T('上書きして読み込む'), overwrite],
      [T('キャンセル'), () => $('loadAsk').replaceChildren()]
    ])
  ]);
}

async function writeSaves(list) {
  $('loadAsk').replaceChildren();
  const wasRunning = !!emu.worker;
  try {
    const count = await exclusive(() => Machines.addSaves(list, endMachine));
    tellLoad(T('SRAM を {0} 件読み込みました。', count));
  } catch (err) {
    tellLoad(T('読み込めませんでした: ') + errorText(err));
  }
  if (wasRunning && !emu.worker) boot();
  showData();
}

/* ---- notes for some devices ---- */
const onApple = /iP(ad|hone)/.test(navigator.userAgent)
  || navigator.platform === 'MacIntel' && navigator.maxTouchPoints > 1;
const inHomeApp = onApple && !!navigator.standalone;
// Shown only in a browser tab on iOS, because an app on the home screen keeps its data permanently.
$('homeNote').hidden = !onApple || inHomeApp || window.top !== window;
// An app on the iOS home screen has a storage of its own. Apps installed by Chrome or Edge share that of the browser.
$('lostInApp').hidden = !inHomeApp;
$('lostInBrowser').hidden = onApple;
$('androidNote').hidden = !onAndroid;
