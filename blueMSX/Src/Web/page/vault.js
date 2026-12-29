// Saved data as files, for export to a zip and for synchronization with a folder on this computer.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause

const Vault = (() => {
  const FOLDERS = [
    'SRAM',             // same format as the SRAM folder of the Windows version
    'Disks',            // images of floppies and tapes that were written to
    'States',           // save states
    'Media',            // files that the save states use, each in a folder named after its hash
    'HDD'               // changed blocks of hard disk and SD card images
  ];
  const INDEX = 'bluemsx-web.json';             // key and name of the image for each file in Disks/
  const LARGEST = 512 << 20, LARGEST_ZIP = 1024 << 20;
  const { get, put, remove, all, keys, count, access, attempt } = Database;

  const toBuffer = bytes => {
    if (!(bytes instanceof Uint8Array)) return bytes;
    return bytes.buffer.slice(bytes.byteOffset, bytes.byteOffset + bytes.byteLength);
  };
  const lastPart = key => key.split('|').pop();         // the hash in a key
  const startingWith = prefix => IDBKeyRange.bound(prefix, prefix + '\uffff');

  /* ---- saved data as files ---- */
  // Returns { here, index }. here: path -> { bytes(), size }. index: path of a disk -> { key, name }.
  // known: the index of the zip or folder, whose paths are reused for the same disks.
  // extra: { saves, disks, hd } that could not be stored in the database.
  async function files(known = {}, extra = { saves: [], disks: [], hd: [] }) {
    const here = new Map(), index = {};
    const add = (path, size, bytes) => here.set(path, { size, bytes });
    const saves = new Map([...await all('saves'), ...extra.saves]);
    for (const [name, bytes] of saves) add('SRAM/' + name, bytes.byteLength, async () => toBuffer(bytes));

    const stored = new Map(await all('disks')), disks = new Map(stored);
    for (const [key, disk] of extra.disks) disks.set(key, { ...stored.get(key), ...disk });
    const taken = takenPaths(disks, known);
    for (const [key, disk] of disks) {
      const path = diskPath(key, disk, known, taken);
      taken.set(path.toLowerCase(), key);
      if (path !== disk.path) await storePath(key, path);
      index['Disks/' + path] = { key, name: disk.name };
      add('Disks/' + path, disk.bytes.byteLength, async () => toBuffer(disk.bytes));
    }

    for (const [id, { pack }] of await all('states')) add(`States/${id}.state`, pack.byteLength, async () => pack);
    for (const [key, { name, bytes }] of await all('media')) {
      add(`Media/${key}/${name}`, bytes.byteLength, async () => toBuffer(bytes));
    }
    const counts = await HardDiskChanges.counts();
    const rests = new Map(extra.hd.filter(disk => !disk.alone).map(disk => [disk.key, disk]));
    for (const [key, { blocks }] of rests) counts.set(key, (counts.get(key) ?? 0) + blocks.length);
    for (const [key, blocks] of counts) {
      add(HardDiskChanges.path(key), blocks * (HardDisk.BLOCK + 4), () => HardDiskChanges.pack(key, rests.get(key)));
    }
    return { here, index };
  }

  // The paths of disks below are without "Disks/". Disks with the same name get different paths.
  const withoutFolder = path => path.slice('Disks/'.length);

  // Returns a map from the paths in use, in lowercase, to the keys of the disks.
  function takenPaths(disks, known) {
    const taken = new Map();
    for (const [path, { key }] of Object.entries(known)) taken.set(withoutFolder(path).toLowerCase(), key);
    for (const [key, { path }] of disks) {
      if (path && !taken.has(path.toLowerCase())) taken.set(path.toLowerCase(), key);
    }
    return taken;
  }

  function diskPath(key, { path, name }, known, taken) {
    if (known['Disks/' + path]?.key === key) return path;
    const theirs = Object.entries(known).find(([, disk]) => disk.key === key);
    if (theirs) return withoutFolder(theirs[0]);
    const isFree = wanted => wanted && (taken.get(wanted.toLowerCase()) ?? key) === key;
    if (isFree(path)) return path;
    const clean = cleanName(name), dot = name.lastIndexOf('.'), hash = lastPart(key);
    const base = dot < 0 ? clean : clean.slice(0, dot), extension = dot < 0 ? '' : clean.slice(dot);
    const withHash = length => `${base} (${hash.slice(0, length)})${extension}`;
    return [clean, withHash(6), withHash(99)].find(isFree);
  }

  // Reads the entry again and changes only the path, because the machine may have saved the disk in the meantime.
  async function storePath(key, path) {
    const change = async store => {
      const now = await answer(store.get(key));
      if (now) store.put({ ...now, path }, key);
    };
    await access('disks', 'readwrite', change, true).catch(() => {});
  }

  function isOurs(path) {
    return /^(SRAM\/[^/]+|Disks\/[^/]+|States\/[^/]+\.state|Media\/[^/]+\/[^/]+|HDD\/[^/]+\.changes)$/.test(path)
      && !/(^|\/)\.|\\/.test(path);
  }

  function readIndex(text) {
    const { disks } = JSON.parse(text);
    const isValid = ([path, disk]) =>
      /^Disks\/[^/]+$/.test(path) && typeof disk?.key === 'string' && typeof disk.name === 'string';
    return Object.fromEntries(Object.entries(disks ?? {}).filter(isValid));
  }
  const indexText = disks => JSON.stringify({ version: 1, disks });

  // Stores a file of a zip or folder in the database.
  async function takeFile(path, bytes, known) {
    const [, folder, rest] = path.match(/^([^/]+)\/(.+)$/);
    if (folder === 'SRAM') {
      await put('saves', rest, new Uint8Array(bytes));
    } else if (folder === 'Disks') {
      const { key, name } = known[path];
      await put('disks', key, { key, name, bytes, path: rest, time: Date.now() });
    } else if (folder === 'States') {
      const state = await readState(bytes);
      await put('states', state.id, state);
    } else if (folder === 'Media') {
      const [key, name] = rest.split('/');
      await put('media', key, { name, bytes });
    } else {
      await HardDiskChanges.unpack(bytes);
    }
  }

  /* ---- states ---- */
  // A state file is a zip of state.sta from the core and info.json with what the page needs to start it.
  async function readState(pack) {
    const parts = new Map(await unzip(new Blob([pack]), LARGEST));
    if (!parts.has('info.json')) throw new Error(T('ステートファイルではありません'));
    const info = JSON.parse(new TextDecoder().decode(await parts.get('info.json')()));
    if (!isState(info) || !parts.has('state.sta')) throw new Error(T('ステートファイルが破損しています'));
    return { ...info, pack };
  }

  const isText = value => typeof value === 'string';

  // Whether a state has all the fields that the list and the start code use.
  const isState = state =>
    isText(state?.id) && isText(state.machine) && state.time > 0 && isMedia(state);

  // The same for the media of a state.
  function isMedia(state) {
    const isMedium = medium => medium === null || isText(medium?.key) && isText(medium.name);
    const isPair = list => Array.isArray(list) && list.length === 2;
    const isSet = set => set === null || Array.isArray(set?.files) && set.files.every(file => file && isMedium(file));
    const isSets = sets => isPair(sets?.floppies) && [...sets.floppies, sets.tape].every(isSet);
    return isPair(state?.slots) && state.slots.every(slot => slot && isMedium(slot.rom) && Array.isArray(slot.disks))
      && isPair(state.floppies) && state.floppies.every(isMedium)
      && isMedium(state.tape ?? null)
      && (state.sets === undefined || isSets(state.sets));
  }

  // Title of the states that are named after a file.
  const stateTitle = name => name.replace(/\.[^.]*$/, '').replace(/[\\/:*?"<>|]/g, '_') || 'unknown';

  // name: file name that the state is named after. used: { key, name, bytes } of the media. setFiles: the same for the
  // files of the sets, which are left out if the state cannot be stored with them. Returns the new id.
  async function saveState(name, info, sta, used, setFiles = []) {
    try {
      return await storeState(name, info, sta, [...used, ...setFiles]);
    } catch (err) {
      await removeUnused().catch(() => {});
      if (!setFiles.length) throw err;
      await remove('sync', 'sets').catch(() => {});     // takes the same space again
      return storeState(name, { ...info, sets: undefined }, sta, used);
    }
  }

  async function storeState(name, info, sta, used) {
    const ids = await keys('states');
    const numbered = number => `${stateTitle(name)}_${String(number).padStart(2, '0')}`;
    let number = 0;
    while (ids.includes(numbered(number))) number++;
    const id = numbered(number), full = { ...info, id, time: Date.now() };
    const zip = makeZip([['info.json', toBytes(JSON.stringify(full))], ['state.sta', new Uint8Array(sta)]]);
    const pack = await zip.arrayBuffer();
    for (const medium of used) {
      if (!await count('media', medium.key)) await put('media', medium.key, { name: medium.name, bytes: medium.bytes });
    }
    await put('states', id, { ...full, pack });
    return id;
  }

  // Returns the states, newest first.
  async function states() {
    const list = (await all('states')).map(([, state]) => state);
    return list.filter(isState).sort((a, b) => b.time - a.time);
  }

  async function stateBytes({ pack }) {
    return new Map(await unzip(new Blob([pack]), LARGEST)).get('state.sta')();
  }

  // Deletes a state and the media that no other state uses.
  async function removeState(id) {
    await remove('states', id);
    await removeUnused();
  }

  async function removeUnused() {
    const used = new Set();
    for (const { slots, floppies, tape, sets } of await states()) {
      const files = sets ? [...sets.floppies, sets.tape].flatMap(set => set?.files ?? []) : [];
      for (const medium of [...slots.map(slot => slot.rom), ...floppies, tape, ...files]) {
        if (medium) used.add(lastPart(medium.key));
      }
    }
    for (const key of await keys('media')) if (!used.has(key)) await remove('media', key);
  }

  /* ---- synchronization ---- */
  // Compares the files here with a zip or folder. where: "zip" or "folder". there: path -> { hash(), bytes(), mark }.
  // Returns lists of paths. New files count as changed.
  async function compare(where, here, there, known) {
    const plan = {
      take: [],         // changed there
      write: [],        // changed here
      ask: [],          // changed on both sides, or an older version is in the folder
      gone: [],         // deleted here
      bad: [],          // damaged
      unknown: [],      // disk missing from the index
      same: 0
    };
    const prefix = where + '|', synced = await all('sync', startingWith(prefix));
    const common = new Map(synced.map(([key, value]) => [key.slice(prefix.length), value]));
    // Whether both sides had this version. An older one counts only in a zip, where it is an old backup.
    const hadBoth = (last, hash) => !!last && (last.hash === hash || where === 'zip' && !!last.older?.includes(hash));

    for (const path of new Set([...here.keys(), ...there.keys()])) {
      const mine = here.get(path), other = there.get(path), last = common.get(path);
      if (!other) {
        plan.write.push(path);
        continue;
      }
      // A damaged file in a zip is skipped. A file that exists only there is read when it is taken.
      let theirs;
      if (mine || last) {
        theirs = await other.hash().catch(err => { if (where !== 'zip') throw err; });
        if (!theirs) {
          plan.bad.push(path);
          continue;
        }
      }
      if (!mine) {
        // A file that was deleted here after the last synchronization is not restored.
        if (path.startsWith('Disks/') && !known[path]) plan.unknown.push(path);
        else if (hadBoth(last, theirs)) plan.gone.push(path);
        else plan.take.push(path);
        continue;
      }
      const ours = await digest(await mine.bytes());
      if (ours === theirs) {
        plan.same++;
        if (last?.hash !== ours || last.mark !== other.mark) await agree(where, path, ours, other.mark);
      } else if (hadBoth(last, theirs)) {
        plan.write.push(path);
      } else if (ours === last?.hash && !last.older?.includes(theirs)) {
        plan.take.push(path);
      } else {
        plan.ask.push(path);
      }
    }
    return plan;
  }

  // Records a version that both sides have now.
  async function agree(where, path, hash, mark) {
    const key = where + '|' + path, last = await get('sync', key);
    const earlier = last ? [...new Set([...last.older ?? [], last.hash])] : [];
    await put('sync', key, { hash, mark, older: earlier.filter(old => old !== hash).slice(-20) });
  }

  async function takeOne(where, there, known, path) {
    const file = there.get(path), bytes = await file.bytes();
    await takeFile(path, bytes, known);
    await agree(where, path, await digest(bytes), file.mark);
  }

  /* ---- one zip ---- */
  // extra: as for files(). done() of the result has to be called when the zip is saved.
  async function exportZip(extra) {
    // Changes of a hard disk whose stored changes could not be loaded cannot be combined with them.
    const isUsable = disk => disk.key && !disk.alone;
    const lost = extra.hd.filter(disk => !isUsable(disk)).map(disk => disk.name);
    extra = { ...extra, hd: extra.hd.filter(isUsable) };
    const { here, index } = await files({}, extra), list = [], left = [];
    let total = 0;
    for (const [path, file] of here) {
      if (file.size > LARGEST || total + file.size > LARGEST_ZIP) {
        left.push(path);
        continue;
      }
      total += file.size;
      list.push([path, new Uint8Array(await file.bytes())]);
    }
    const hashes = await Promise.all(list.map(async ([path, bytes]) => [path, await digest(bytes)]));
    const zip = makeZip([[INDEX, toBytes(indexText(index))], ...list]);

    // The files from extra are not in the database, so they are not recorded as common versions.
    const extraDisks = new Set(extra.disks.map(([key]) => key));
    const notStored = new Set([
      ...extra.saves.map(([name]) => 'SRAM/' + name),
      ...extra.hd.map(disk => HardDiskChanges.path(disk.key)),
      ...Object.keys(index).filter(path => extraDisks.has(index[path].key))
    ]);
    const done = async () => {
      for (const [path, hash] of hashes) if (!notStored.has(path)) await agree('zip', path, hash);
    };
    return { zip, count: list.length, left, lost, done };
  }

  // list: [path, read] of each file in a zip or in the folder it was unpacked to.
  async function openZip(list) {
    const there = new Map();
    let known = {};
    for (const [path, read] of list) {
      if (path === INDEX) {
        known = readIndex(new TextDecoder().decode(await read()));
      } else if (isOurs(path)) {
        let hash;
        there.set(path, { bytes: read, hash: () => hash ??= read().then(digest) });
      }
    }
    if (!there.size) throw new Error(T('読み込めるデータがありません'));
    const { here, index } = await files(known), plan = await compare('zip', here, there, known);
    const older = plan.write.filter(path => there.has(path));
    return { ...plan, older, take1: path => takeOne('zip', there, { ...index, ...known }, path) };
  }

  const isExport = list => list.some(([path]) => path === INDEX);

  /* ---- folder on this computer ---- */
  // Browsers refuse the folder picker in an embedded page.
  const canFolder = typeof showDirectoryPicker === 'function' && window.top === window;
  let folder = null;            // null while the browser does not allow access to it
  let remembered = null;        // the chosen folder, also without access
  let choices = 0;              // increased when another folder is chosen or the folder is forgotten
  const markOf = file => file.lastModified + '/' + file.size;

  function useFolder(handle) {
    folder = remembered = handle;
    choices++;
  }

  // Synchronizations and changes of the folder run one after the other.
  let lastSync = Promise.resolve();
  function inTurn(act) {
    lastSync = lastSync.catch(() => {}).then(act);
    return lastSync;
  }

  async function chooseFolder() {
    const picked = await showDirectoryPicker({ id: 'bluemsx', mode: 'readwrite' });
    await inTurn(async () => {
      if (!await isStored(picked)) await remove('sync', startingWith('folder|'));
      await put('sync', 'folder', picked);
      useFolder(picked);
    });
  }

  // Whether a folder is the one in the database. Another tab may have changed it.
  async function isStored(handle) {
    const stored = await get('sync', 'folder');
    return !!stored && stored.isSameEntry(handle).catch(() => false);
  }

  // Returns '', 'open' or 'closed'. ask: request the permission again, which works only during a user action.
  async function openFolder(ask) {
    if (!canFolder) return '';
    const before = choices, how = { mode: 'readwrite' };
    const chosen = folder ?? await get('sync', 'folder').catch(() => null) ?? null;
    let state = await chosen?.queryPermission(how);
    if (chosen && state !== 'granted' && ask) state = await chosen.requestPermission(how).catch(() => 'denied');
    if (before !== choices) return openFolder(false);
    remembered = chosen;
    folder = state === 'granted' ? chosen : null;
    if (!chosen) return '';
    return folder ? 'open' : 'closed';
  }

  async function leaveFolder() {
    useFolder(null);            // stops a synchronization in progress
    await inTurn(async () => {
      await remove('sync', 'folder');
      useFolder(null);          // a change of the folder may have been waiting
    });
  }

  // Creates or replaces a file in the folder. Returns its mark.
  async function write(path, bytes) {
    const parts = path.split('/'), name = parts.pop();
    let directory = folder;
    for (const part of parts) directory = await directory.getDirectoryHandle(part, { create: true });
    const handle = await directory.getFileHandle(name, { create: true }), writer = await handle.createWritable();
    try {
      await writer.write(bytes);
      await writer.close();
    } catch (err) {
      await writer.abort().catch(() => {});
      throw err;
    }
    return markOf(await handle.getFile());
  }

  // Runs open(). Returns undefined if the file or directory does not exist or its name is not allowed.
  async function ifFound(open) {
    try {
      return await open();
    } catch (err) {
      if (!['NotFoundError', 'TypeMismatchError', 'TypeError'].includes(err.name)) throw err;
    }
  }

  // Returns the handle of a file in the folder. The file system may ignore the case of the path.
  const find = path => ifFound(async () => {
    const parts = path.split('/'), name = parts.pop();
    let directory = folder;
    for (const part of parts) directory = await directory.getDirectoryHandle(part);
    return directory.getFileHandle(name);
  });

  // Returns the files of the folder as { there, known } for compare(). synced: the recorded versions.
  async function readFolder(synced) {
    await folder.keys().next();        // fails if the folder no longer exists
    const there = new Map(), index = await find(INDEX);
    const known = index ? readIndex(await (await index.getFile()).text()) : {};
    async function walk(directory, parent) {
      for await (const [name, handle] of directory.entries()) {
        const path = `${parent}/${name}`;
        if (handle.kind === 'directory') {
          if (parent === 'Media') await walk(handle, path);
        } else if (isOurs(path) && !name.endsWith('.crswap')) {        // .crswap: Chrome's file for an unfinished write
          there.set(path, folderFile(await handle.getFile(), synced.get('folder|' + path)));
        }
      }
    }
    for (const name of FOLDERS) {
      const directory = await ifFound(() => folder.getDirectoryHandle(name));
      if (directory) await walk(directory, name);
    }
    return { there, known };
  }

  // The file system may find a file under our path that it lists under another one, such as GAME.DSK for Game.dsk. This
  // changes its path in there to ours. If the listed one is also in here, two files cannot be saved separately, so ours
  // is removed from here. Returns the removed paths.
  async function matchPaths(here, there, known, synced) {
    const fold = path => path.normalize().toLowerCase(), removed = [];
    for (const path of new Set([...here.keys(), ...Object.keys(known)])) {
      const handle = !there.has(path) && await find(path);
      if (!handle) continue;
      const listed = [...there.keys()].find(other => fold(other) === fold(path));
      if (listed && (here.has(listed) || known[listed])) {
        if (here.delete(path)) removed.push(path);
        continue;
      }
      there.delete(listed);
      there.set(path, folderFile(await handle.getFile(), synced.get('folder|' + path)));
    }
    return removed;
  }

  // last: the recorded version. Its hash is used if the file has not changed since.
  function folderFile(file, last) {
    const mark = markOf(file);
    let hash = last?.mark === mark ? Promise.resolve(last.hash) : null;
    return {
      mark,
      size: file.size,
      bytes: () => file.arrayBuffer(),
      hash: () => hash ??= file.arrayBuffer().then(digest)
    };
  }

  // Writes the files that changed here to the folder and returns the rest of the plan. take: also import the files that
  // changed there, which requires that no machine is running. Returns null if there is no folder any more.
  const syncFolder = take => inTurn(() => syncNow(take));

  async function syncNow(take) {
    const root = folder;
    if (!root) return null;
    if (!await isStored(root)) {
      if (folder === root) useFolder(null);
      return null;
    }
    const synced = new Map(await all('sync', startingWith('folder|')));
    const { there, known } = await readFolder(synced), { here, index } = await files(known);
    const removed = await matchPaths(here, there, known, synced);
    // A file that is too large on either side is left out on both, so that the other version is not overwritten.
    const large = [...here, ...there].filter(([, { size }]) => size > LARGEST).map(([path]) => path);
    for (const path of large) {
      here.delete(path);
      there.delete(path);
    }
    const plan = await compare('folder', here, there, known);
    const take1 = path => takeOne('folder', there, { ...index, ...known }, path);
    const keep1 = async path => {
      const bytes = await here.get(path).bytes();
      await agree('folder', path, await digest(bytes), await write(path, bytes));
    };
    plan.failed = [...new Set([...large, ...removed])];
    for (const path of plan.write) {
      try {
        // A file that was written just now can have the same name in the folder.
        if (!there.has(path) && await find(path)) plan.failed.push(path);
        else await keep1(path);
      } catch (err) {
        if (err.name === 'NotAllowedError') throw err;
        plan.failed.push(path);
      }
    }
    // A disk that is not saved yet is left out, because a file with its path belongs to the user.
    const listed = { ...known, ...index };
    for (const path of [...plan.ask, ...plan.failed]) if (!known[path]) delete listed[path];
    const writeIndex = () => write(INDEX, toBytes(indexText(listed)));
    if (Object.keys(index).length && indexText(listed) !== indexText(known)) await writeIndex();
    // Does what the user chose for a file. After that, its disk belongs in the index.
    const settle = act => path => inTurn(async () => {
      if (folder !== root) throw new Error(T('フォルダが変更されています'));
      await act(path);
      if (!index[path] || listed[path]) return;
      listed[path] = index[path];
      await writeIndex();
    });
    for (const path of take ? plan.take.splice(0) : []) {
      try {
        await take1(path);
        plan.taken = (plan.taken ?? 0) + 1;
      } catch {
        plan.failed.push(path);
      }
    }
    return { ...plan, take1: settle(take1), keep1: settle(keep1) };
  }

  return {
    INDEX, LARGEST, get, put, remove, all, keys, count, access, attempt,
    isMedia, stateTitle, saveState, states, stateBytes, removeState,
    isExport, exportZip, openZip,
    canFolder, chooseFolder, openFolder, leaveFolder, syncFolder,
    get folder() { return folder?.name ?? ''; },
    get folderName() { return remembered?.name ?? ''; }
  };
})();
