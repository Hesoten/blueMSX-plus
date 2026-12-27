// Caches the page so that it starts without a network. make_site.py fills in the version and the file list.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
const VERSION = '@VERSION@';
const FILES = @FILES@;      // path -> SHA-256, with './' for index.html
const CACHE = 'bluemsx-files';
const root = new URL('./', location).href;
// The cache key contains the hash of the file, so an update downloads only changed files.
const entry = path => root + 'kept/' + FILES[path] + '/' + (path === './' ? 'index.html' : path);

async function load(cache, path) {
  if (await cache.match(entry(path))) return;
  const r = await fetch(root + (path === './' ? '' : path), { cache: 'no-cache' });
  if (!r.ok) throw new Error(path + ': HTTP ' + r.status);
  const bytes = await r.arrayBuffer();
  // A file of another version, for example during an upload, fails the install, and the next visit retries it.
  // Only the version of index.html is checked, because the host may insert its own code there.
  if (path === './') {
    const text = new TextDecoder().decode(bytes);
    if (!text.includes(`content="${VERSION}"`)) throw new Error('index.html: another version');
  } else {
    const sum = new Uint8Array(await crypto.subtle.digest('SHA-256', bytes));
    const hash = [...sum].map(b => b.toString(16).padStart(2, '0')).join('');
    if (hash !== FILES[path]) throw new Error(path + ': another version');
  }
  const headers = { 'Content-Type': r.headers.get('Content-Type') || '', 'Content-Length': bytes.byteLength };
  for (const name of ['Content-Security-Policy', 'X-Content-Type-Options', 'Referrer-Policy']) {
    if (r.headers.has(name)) headers[name] = r.headers.get(name);
  }
  await cache.put(entry(path), new Response(bytes, { headers }));
}

addEventListener('install', e => e.waitUntil((async () => {
  const cache = await caches.open(CACHE);
  for (const path in FILES) await load(cache, path);
})()));

addEventListener('activate', e => e.waitUntil((async () => {
  const cache = await caches.open(CACHE), wanted = new Set(Object.keys(FILES).map(entry));
  for (const r of await cache.keys()) if (!wanted.has(decodeURI(r.url)) && !wanted.has(r.url)) await cache.delete(r);
  await clients.claim();
})()));

// Returns whether a page still runs a machine after 3 seconds. Without the lock API, any second page counts.
async function held() {
  if (!navigator.locks) return (await clients.matchAll({ includeUncontrolled: true, type: 'window' })).length > 1;
  for (let i = 0; i < 10; i++) {
    if (!(await navigator.locks.query()).held.some(lock => lock.name === 'bluemsx-running')) return false;
    await new Promise(r => setTimeout(r, 300));
  }
  return true;
}

// Activates this version when a page requests it. It stays inactive while a machine runs, because that page would get
// files of both versions.
addEventListener('message', e => {
  if (e.data === 'use') e.waitUntil(held().then(yes => yes ? e.source.postMessage('held') : skipWaiting()));
});

addEventListener('fetch', e => {
  const url = new URL(e.request.url);
  if (e.request.method !== 'GET' || !url.href.startsWith(root)) return;
  let path = url.href.slice(root.length).replace(/[?#].*$/, '');
  if (path === '' || path === 'index.html') path = './';
  if (path in FILES) e.respondWith(caches.open(CACHE).then(c => c.match(entry(path))).then(r => r || fetch(e.request)));
});
