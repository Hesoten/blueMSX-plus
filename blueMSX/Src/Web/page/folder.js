// Automatic synchronization of the saved data with a folder on this computer. vault.js compares and copies the files.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, lines, say } from './common.js';
import { emu } from './emu.js';
import { prompting } from './wait.js';
import { errorText } from './files.js';
import { exclusive } from './lock.js';
import { stored } from './stored.js';
import { askSync, showImported } from './backup.js';

export const tellSync = text => { $('syncSay').textContent = text; };

export let syncing = null;      // resolves when all started synchronizations have ended
let timer = null, due = Infinity;

// Synchronizes after a number of milliseconds, or earlier if that is already planned.
export function syncSoon(wait = 2000) {
  if (!Vault.folder) return;
  const time = performance.now() + wait;
  if (timer && due <= time) return;
  clearTimeout(timer);
  due = time;
  timer = setTimeout(syncNow, wait);
}

export function syncNow() {
  clearTimeout(timer);
  timer = null;
  if (!Vault.folder) return Promise.resolve();
  const sync = syncFolder();
  syncing = Promise.all([syncing, sync]).then(() => {});
  return sync;
}

async function syncFolder() {
  try {
    const plan = await syncFiles();
    if (plan.taken) await showImported();
    const time = new Date().toLocaleTimeString(Lang.locale, { timeStyle: 'short' });
    tellSync(lines(
      T('「{0}」と同期しました（{1}）。', Vault.folder, time),
      plan.failed.length && T('同期できなかったファイル: {0}', plan.failed.join(T('、')))));
    askSync(plan, 'folder');
    if (plan.ask.length) {
      say(T('ブラウザとフォルダの両方で変更されたファイルがあります。「マシン」で残すデータを選択してください'));
    }
  } catch (err) {
    tellSync(T('フォルダと同期できませんでした: ') + errorText(err));
    showFolder();
  }
}

// While a machine is running or starting, here or in another tab, new files in the folder are not imported.
async function syncFiles() {
  if (emu.worker || emu.power && emu.prepared) return Vault.syncFolder(false);
  try {
    return await exclusive(() => Vault.syncFolder(true));
  } catch (err) {
    if (err.elsewhere) return Vault.syncFolder(false);
    throw err;
  }
}

// how: result of Vault.openFolder(), if known.
export async function showFolder(how) {
  $('folderPart').hidden = $('folderNote').hidden = !Vault.canFolder;
  how ??= await Vault.openFolder(false).catch(() => '');
  $('folderOn').checked = how === 'open';
  if (how === 'closed') tellSync(T('電源を入れると、自動保存を再開します。'));
}

// Called before the machine starts, so that it uses the files changed in the folder.
export async function syncAtStart() {
  try {
    const how = await prompting(Vault.openFolder(true));
    if (how) await showFolder(how);
    if (how === 'open') await syncNow();
  } catch { /* syncNow shows its own errors in the panel */ }
}

async function startSync() {
  let how = await prompting(Vault.openFolder(true));
  if (!how) {
    await prompting(Vault.chooseFolder());
    how = 'open';
  }
  if (how !== 'open') {
    // The folder is forgotten, so that another one can be chosen next time.
    await Vault.leaveFolder();
    tellSync(T('フォルダへのアクセスが許可されていません。'));
    return;
  }
  tellSync(T('同期中…'));
  await stored();
  await syncNow();
}

async function stopSync() {
  await Vault.leaveFolder();
  tellSync(T('自動保存を停止しました。フォルダ内のファイルは削除されません。'));
  askSync(null, 'folder');
}

$('folderOn').onchange = async e => {
  try {
    await (e.target.checked ? startSync() : stopSync());
  } catch (err) {
    if (err.name !== 'AbortError') tellSync(T('フォルダにアクセスできませんでした: ') + errorText(err));
  } finally {
    showFolder();
  }
};
