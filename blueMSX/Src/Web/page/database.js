// The database of the browser, used by the page and the worker.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause

const STORES = ['roms', 'hd', 'machines', 'saves', 'themes', 'disks', 'states', 'media', 'sync'];

function openStore() {
  return new Promise((resolve, reject) => {
    const request = indexedDB.open('bluemsx', 4);
    let blocked = false;
    request.onupgradeneeded = () => {
      const db = request.result;
      for (const name of STORES) {
        if (!db.objectStoreNames.contains(name)) db.createObjectStore(name);
      }
    };
    request.onsuccess = () => {
      const db = request.result;
      db.onversionchange = () => db.close();
      if (blocked) db.close();
      else resolve(db);
    };
    request.onerror = () => reject(request.error);
    // The request stays open and has no error yet.
    request.onblocked = () => {
      blocked = true;
      const text = '別のタブで以前のバージョンが開いています。そのタブを閉じてから、もう一度実行してください';   // T later
      reject(new Error(typeof T === 'function' ? T(text) : text));
    };
  });
}

// Result of a request, and end of a transaction, as promises.
const answer = request => new Promise((resolve, reject) => {
  request.onsuccess = () => resolve(request.result);
  request.onerror = () => reject(request.error);
});
const finished = transaction => new Promise((resolve, reject) => {
  transaction.oncomplete = () => resolve();
  transaction.onabort = () => reject(transaction.error);        // a failed request aborts it, and only then sets error
});

// Starts a transaction on one store. The state for resuming depends on the disks and saves, so changing them deletes
// it.
function begin(db, name, mode) {
  const dropsLast = mode === 'readwrite' && ['hd', 'disks', 'saves'].includes(name);
  const transaction = db.transaction(dropsLast ? [name, 'sync'] : name, mode);
  if (dropsLast) transaction.objectStore('sync').delete('last');
  return transaction;
}

// Deletes the record and the copies of the inserted media (inserted.js), because all other data is more important.
const INSERTED_KEYS = IDBKeyRange.bound('inserted', 'inserted|\uffff');
async function dropCopies() {
  const db = await openStore();
  try {
    const transaction = db.transaction('sync', 'readwrite'), done = finished(transaction);
    transaction.objectStore('sync').delete(INSERTED_KEYS);
    await done;
  } finally {
    db.close();
  }
}
const isFull = err => err?.name === 'QuotaExceededError';

// Runs act(store) in one transaction and returns its result. A failure is retried once with a new connection, because
// Safari may close the connection of a page in the background. act must issue all its requests synchronously.
let base = null;
async function transact(name, mode, act) {
  for (let again = false; ; again = true) {
    const used = base ??= openStore();
    try {
      const transaction = begin(await used, name, mode), done = finished(transaction);
      const result = act(transaction.objectStore(name));
      result?.catch?.(() => {});
      await done;
      return await result;
    } catch (err) {
      if (base === used) base = null;
      used.then(db => db.close()).catch(() => {});
      if (again) throw err;
      if (isFull(err)) await dropCopies().catch(() => {});
    }
  }
}

// Requests on one store, each with its own connection and transaction.
const Database = (() => {
  // Runs act(store) in one transaction and returns its result. keep: the change does not affect the machine, so the
  // state for resuming is kept.
  async function attempt(name, mode, act, keep = false) {
    const db = await openStore();
    try {
      const transaction = keep ? db.transaction(name, mode) : begin(db, name, mode), done = finished(transaction);
      const result = await act(transaction.objectStore(name));
      await done;
      return result;
    } finally {
      db.close();
    }
  }
  // The same, but repeated without the copies of the inserted media if there is not enough space.
  async function access(...request) {
    try {
      return await attempt(...request);
    } catch (err) {
      if (!isFull(err)) throw err;
      await dropCopies().catch(() => {});
      return attempt(...request);
    }
  }
  const get = (name, key) => access(name, 'readonly', store => answer(store.get(key)));
  const put = (name, key, value) => access(name, 'readwrite', store => answer(store.put(value, key)));
  const remove = (name, key) => access(name, 'readwrite', store => answer(store.delete(key)));
  const keys = name => access(name, 'readonly', store => answer(store.getAllKeys()));
  const count = (name, range) => access(name, 'readonly', store => answer(store.count(range)));

  // Returns [key, value] of each entry, or of those in a range.
  const all = (name, range) => access(name, 'readonly', async store => {
    const [found, values] = await Promise.all([answer(store.getAllKeys(range)), answer(store.getAll(range))]);
    return found.map((key, i) => [key, values[i]]);
  });

  return { attempt, access, get, put, remove, keys, count, all };
})();
