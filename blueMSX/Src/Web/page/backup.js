// Export of the saved data to a zip file and import from it. vault.js reads and writes the zip.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, lines } from './common.js';
import { emu } from './emu.js';
import { ask, card } from './cards.js';
import { errorText, newId, saveFile, stampedName, writeErrorText } from './files.js';
import { Stopped } from './wait.js';
import { images, stored, unstored } from './stored.js';
import { findMadeTapes } from './tapes.js';
import { showMedia } from './media.js';
import { showStoredChanges } from './harddisks.js';
import { showStates } from './states.js';
import { showData, tellLoad, whileBusy } from './imports.js';
import { exclusive } from './lock.js';
import { boot, endWorker, ending } from './boot.js';
import { tellSync } from './folder.js';

/* ---- export ---- */
const tellSave = text => { $('saveSay').textContent = text; };

async function exportAll() {
  tellSave(T('zip を作成中…'));
  await stored();
  try {
    const { saves, hd } = await unstored();
    const disks = images().filter(image => image.unsaved).map(({ key, name, bytes }) => [key, { key, name, bytes }]);
    const { zip, count, left, lost, done } = await Vault.exportZip({ saves, hd, disks });
    if (!count) {
      tellSave(T('書き出すデータがありません。'));
      return;
    }
    const { how } = await saveFile(stampedName('bluemsx.zip'), zip);
    if (how === 'saved') await done().catch(() => {});       // the zip is already saved, so an error is ignored
    const texts = {
      saved: T('{0} 件を書き出しました。', count),
      started: T('zip の書き出しを開始しました。'),
      left: T('zip を保存した場合は、「ファイル」アプリなどの保存先で確認できます。')
    };
    tellSave(lines(
      texts[how] + T('元のファイルと BIOS は別に保管してください。'),
      left.length && T('サイズの上限を超えたため除外したファイル: {0}', left.join(T('、'))),
      lost.length && T('変更を書き出せなかったイメージ: {0}', lost.join(T('、')))));
  } catch (err) {
    const canceled = err instanceof Stopped || err.name === 'AbortError';
    tellSave(canceled ? T('書き出しをキャンセルしました。') : T('書き出せませんでした: ') + writeErrorText(err));
  }
}
$('exportAll').onclick = () => whileBusy(exportAll);

/* ---- import ---- */
// list: the files of an exported zip or folder, for Vault.openZip().
export async function takeExport(list) {
  tellLoad(T('確認中…'));
  await stored();
  const plan = await Vault.openZip(list), failed = [...plan.bad];
  let count = 0;
  if (plan.take.length) {
    const wasRunning = !!emu.worker;
    if (wasRunning) {
      endWorker();
      await ending;
    }
    try {
      await exclusive(async () => {
        for (const path of plan.take) {
          try {
            await plan.take1(path);
            count++;
          } catch {
            failed.push(path);
          }
        }
      });
    } finally {
      await showImported();
      if (wasRunning) boot();
    }
    plan.take = [];
  }
  tellLoad(lines(
    count ? T('{0} 件を読み込みました。', count) : !failed.length && nothingImported(plan),
    plan.ask.length && T('{0} 件は、ブラウザ側と読み込み元の両方で変更されています。残すデータを下で選択してください。', plan.ask.length),
    failed.length && T('読み込めなかったファイル: {0}', failed.join(T('、'))),
    plan.unknown.length && T('元のディスクが不明なファイル: {0}', plan.unknown.join(T('、')))));
  askSync(plan, 'zip');
}

function nothingImported(plan) {
  if (plan.gone.length + plan.older.length) {
    return T('ブラウザのデータと異なるファイルがあります。下で選択してください。');
  }
  return T('新しいデータはありませんでした。');
}

// Updates the page after files were imported into the database.
export async function showImported() {
  await findMadeTapes();
  for (const image of images()) {
    if (!image.first) continue;
    const entry = await Vault.get('disks', image.key).catch(() => null);
    if (entry) Object.assign(image, { bytes: entry.bytes, changed: true, id: newId() });
  }
  showMedia();
  showStoredChanges();
  showStates();
  showData();
}

/* ---- questions about the import ---- */
const someOf = list => {
  const names = list.slice(0, 4).join(T('、'));
  return list.length > 4 ? T('{0} など', names) : names;
};

// Shows cards for the files that need a decision or a restart. plan: result of a comparison of Vault, or null to remove
// the cards. there: "zip" or "folder".
export function askSync(plan, there) {
  const id = there === 'zip' ? 'loadAsk' : 'syncAsk';
  ask(id, () => plan ? syncCards(plan, there) : []);
}

function syncCards(plan, there) {
  const isInZip = there === 'zip', tell = isInZip ? tellLoad : tellSync;
  const again = () => askSync(plan, there);
  const settled = path => {
    plan.ask = plan.ask.filter(other => other !== path);
    plan.take = plan.take.filter(other => other !== path);
  };
  // Runs act() while no machine runs, because it changes the data in the database. Returns { wasRunning, done }, where
  // done is false after an error.
  const importing = async act => {
    const wasRunning = !!emu.worker;
    if (wasRunning) {
      endWorker();
      await ending;
    }
    let done = false;
    try {
      await exclusive(act);
      done = true;
    } catch (err) {
      tell(T('読み込めませんでした: ') + errorText(err));
    }
    return { wasRunning, done };
  };
  const finish = async wasRunning => {
    await showImported();
    if (wasRunning) boot();
    again();
  };

  const takeTheirs = async path => {
    const { wasRunning, done } = await importing(() => plan.take1(path));
    if (done) settled(path);
    await finish(wasRunning);
  };
  const keepMine = async path => {
    // A folder gets the version of this browser. A zip is not changed.
    if (plan.keep1) {
      try {
        await plan.keep1(path);
      } catch (err) {
        tell(T('書き込めませんでした: ') + errorText(err));
        return;
      }
    }
    settled(path);
    again();
  };
  // Imports the files in the list plan[name].
  const takeList = async (name, done) => {
    const paths = [...plan[name]];
    const { wasRunning } = await importing(async () => {
      for (const path of paths) await plan.take1(path);
      plan[name] = [];
      done?.(paths.length);
    });
    await finish(wasRunning);
  };

  const cards = plan.ask.map(path => {
    const text = T('残すデータを選択してください。もう一方は上書きされます。');
    return card(T('ブラウザ側と読み込み元の両方で変更されています'), path, text, [
      [T('このブラウザ'), () => keepMine(path)],
      [isInZip ? 'zip' : T('フォルダ'), () => takeTheirs(path)]
    ]);
  });

  // Data that was deleted here or is older than the current data is imported from a zip only after confirmation.
  const confirm = (name, title, label) => {
    const paths = plan[name];
    if (!isInZip || !paths.length) return;
    const done = count => tell(T('{0} 件を読み込みました。', count));
    const cancel = () => {
      plan[name] = [];
      again();
    };
    cards.push(card(title, T('{0} 件', paths.length), someOf(paths), [
      [label, () => takeList(name, done)],
      [T('キャンセル'), cancel]
    ]));
  };
  const running = !!emu.worker;
  confirm('gone', T('ブラウザにないデータ'), running ? T('復元して再起動') : T('復元'));
  confirm('older', T('以前のデータ'), running ? T('上書きして再起動') : T('上書きして読み込む'));

  if (plan.take.length) {
    const title = isInZip ? T('zip の新しいデータ') : T('フォルダの新しいデータ');
    cards.push(card(title, T('未読み込み: {0} 件', plan.take.length), someOf(plan.take), [
      [running ? T('読み込んで再起動') : T('読み込む|import'), () => takeList('take')]
    ]));
  }
  return cards;
}
