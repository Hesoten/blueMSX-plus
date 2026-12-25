// Offline start, updates and home screen installation for the page on its own site.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
{
const $ = id => document.getElementById(id);
let started = false;
const inUse = () => started || !!window.pageBusy?.();
addEventListener('poweron', () => {
  started = true;
  navigator.storage?.persist?.().catch(() => {});
});

const built = new Date(document.querySelector('meta[name=bluemsx-built]').content);
const release = document.querySelector('meta[name=bluemsx-release]').content;
const version = document.querySelector('meta[name=bluemsx-version]').content;
let wanted = false;
const builtText = () => built.toLocaleString(Lang.locale, { dateStyle: 'short', timeStyle: 'short' });
window.pageVersion = { waiting: false, update() {}, name: () => release + '\n' + builtText() };
const showRelease = () => {
  $('release').textContent = T('blueMSX+ Web 版 バージョン {0}', window.pageVersion.name().replace('\n', ' '));
};
addEventListener('language', showRelease);
showRelease();
dispatchEvent(new Event('version'));
try {
  const before = localStorage.getItem('bluemsx.version');
  if (before !== version && (before || navigator.serviceWorker?.controller)) window.pageSay(T('新しいバージョンに更新しました'));
  localStorage.setItem('bluemsx.version', version);
} catch { /* without storage no message is shown */ }

// Counts the opening of the page, except offline and for the reload that installs an update.
function countOpen() {
  try {
    const updated = sessionStorage.getItem('bluemsx.updating');
    sessionStorage.removeItem('bluemsx.updating');
    if (updated) return;
  } catch { /* without storage every load is counted */ }
  if (!navigator.onLine) return;       // iOS can show a dialog for a request in airplane mode
  fetch('count', { method: 'POST', credentials: 'omit', keepalive: true }).catch(() => {});
}
countOpen();

async function keep() {
  const had = !!navigator.serviceWorker.controller;
  // Registers after the page has loaded its files (power.js), so that they are not downloaded twice.
  while (!had && !window.pageLoaded) await new Promise(r => setTimeout(r, 300));
  let mine = had, reloaded = false;       // without a previous worker, the first change is not an update
  navigator.serviceWorker.addEventListener('controllerchange', () => {
    if (!mine) { mine = true; return; }
    if (reloaded) return;
    reloaded = true;
    // Another page may have started the update. This page must not load files of the new version.
    const reload = () => {
      if (!wanted && window.pageRunning?.()) return setTimeout(reload, 500);
      try { sessionStorage.setItem('bluemsx.updating', '1'); } catch { /* the reload is then counted */ }
      location.reload();
    };
    reload();
  });
  const reg = await navigator.serviceWorker.register('sw.js', { updateViaCache: 'none' });
  const ready = () => {
    if (!reg.waiting || !navigator.serviceWorker.controller) return;
    if (inUse()) offer(); else reg.waiting.postMessage('use');
  };
  const offer = () => {
    if (!window.pageVersion.waiting) window.pageSay(T('新しいバージョンがあります。「設定」の「その他」で更新できます'), 8000);
    window.pageVersion.waiting = true;
    dispatchEvent(new Event('version'));
  };
  // The new version sends 'held' when it cannot be used because another page runs a machine.
  navigator.serviceWorker.addEventListener('message', e => { if (e.data === 'held' && !wanted) offer(); });
  window.pageVersion.update = async () => {
    wanted = true;
    await window.pageEnd();
    (reg.waiting ?? reg.active).postMessage('use');
    setTimeout(() => { wanted = false; window.pageSay(T('別のタブで使用中のため、更新できません。タブを閉じてから、もう一度実行してください')); }, 4000);
  };
  const watch = w => w?.addEventListener('statechange', () => {
    if (w.state === 'installed') ready();
    if (w.state === 'redundant' && !reg.active) console.warn('The files for offline use could not be saved.');
  });
  watch(reg.installing);
  reg.addEventListener('updatefound', () => watch(reg.installing));
  ready();
  // An app on the home screen may stay open for days, so it checks for updates when it is shown.
  let asked = Date.now();
  document.addEventListener('visibilitychange', () => {
    if (document.hidden) return;
    ready();
    if (!navigator.onLine || Date.now() - asked < 60000) return;
    asked = Date.now();
    reg.update().catch(() => {});
  });
}
if (navigator.serviceWorker) keep().catch(err => console.warn('The service worker could not be started.', err));

$('addHome').hidden = $('homeNote').hidden;       // set by imports.js: shown in a browser tab on iOS
addEventListener('beforeinstallprompt', e => {
  e.preventDefault();
  $('install').hidden = false;
  $('install').onclick = async () => { e.prompt(); await e.userChoice; $('install').hidden = true; };
});
addEventListener('appinstalled', () => { $('install').hidden = true; });
}
