// The user's Machines, SRAM and Themes, imported from a folder or a zip into the browser's database.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause

const Machines = (() => {
  const BUNDLED = ['MSX2+ - C-BIOS FDD - JP', 'MSXturboR - C-BIOS FDD', 'MSX - C-BIOS - JP'];
  const BUNDLED_FILES = ['shared roms/kanji.rom', 'shared roms/y8960_opll_voices.bin'];
  // The core opens these by exact name, and its file system is case-sensitive.
  const DEVICE_ROMS = ['SUNRISEIDE.rom', 'beeride.rom', 'novaxis.rom', 'mfrsd.rom', 'RDFIRMWA.ROM', 'FMPAC.rom',
    'MOONSOUND.rom', 'SFG-01.rom', 'SFG-05.rom', 'ym2608_rhythm.rom'];
  const LARGEST = 32 << 20;
  const BATCH = 40;             // number of files read and stored at once

  // Returns the name in the store "roms" of a file in the Shared Roms folder, or undefined for other files.
  function deviceRom(path) {
    const [folder, file] = path.split('/');
    if (!/^shared roms$/i.test(folder)) return undefined;
    return DEVICE_ROMS.find(name => name.toLowerCase() === file?.toLowerCase());
  }

  /* ---- sorting ---- */
  // Finds the Machines, SRAM and Themes files in list, which has [path, read, size] for each picked file. The three
  // folders may be at any depth, and the Machines folder may be missing when a single machine was picked.
  function sort(list) {
    const isMetadata = path => /(^|\/)(__MACOSX\/|\.)/.test(path);      // of macOS and iPadOS
    const files = list.filter(([, , size]) => !(size > LARGEST))
      .map(([path, read]) => [path.replace(/\\/g, '/').replace(/^\/+/, ''), read])
      .filter(([path]) => !isMetadata(path));
    const paths = files.map(([path]) => path);
    const insideMachines = machinePaths(paths);
    const machines = [], saves = [], themes = [];
    for (const [path, read] of files) {
      const save = path.match(/(?:^|\/)sram\/([^/]+)$/i)?.[1];
      const theme = path.match(/(?:^|\/)themes\/([^/]+\/.+)$/i)?.[1];
      const inside = insideMachines(path);
      if (save) saves.push([save, read]);
      else if (theme) themes.push([theme, read]);
      else if (inside && /^([^/]+\/[^/]+|[^/]+\.zip)$/i.test(inside)) machines.push([inside, read]);
    }
    if (!saves.length && !machines.length && !themes.length && areLooseSaves(paths)) {
      saves.push(...files.map(([path, read]) => [path.split('/').pop(), read]));
    }
    return { machines, saves, themes };
  }

  // Returns a function that gives the part of a path below the Machines folder, or undefined for other files.
  function machinePaths(paths) {
    if (paths.some(path => /(^|\/)machines\//i.test(path))) {
      return path => path.match(/(?:^|\/)machines\/(.+)$/i)?.[1];
    }
    // Without a Machines folder, the folder two levels above the first config.ini is used.
    const config = paths.find(path => /(^|\/)config\.ini$/i.test(path));
    if (!config) return () => undefined;
    const top = config.split('/').slice(0, -2).join('/');
    if (!top) return path => path;
    return path => path.startsWith(top + '/') ? path.slice(top.length + 1) : undefined;
  }

  // Whether the files are SRAM files that are not in an SRAM folder.
  function areLooseSaves(paths) {
    return paths.some(path => /\.sram$/i.test(path))
      && paths.every(path => path.split('/').length <= 2 && !/\.(rom|dsk|zip)$/i.test(path));
  }

  /* ---- storing ---- */
  // files: [key, read] of each file. each() is called after a file is read, and some() after a batch is stored.
  async function put(name, files, each, some) {
    const db = await openStore();
    try {
      for (let i = 0; i < files.length; i += BATCH) {
        const batch = await Promise.all(files.slice(i, i + BATCH).map(async ([key, read]) => {
          const bytes = await read();
          each?.();
          return [key, bytes];
        }));
        const transaction = begin(db, name, 'readwrite');
        for (const [key, bytes] of batch) transaction.objectStore(name).put(bytes, key);
        await finished(transaction);
        some?.();
      }
    } finally {
      db.close();
    }
  }

  // Stores the result of sort(). each(done, all) is called after each file is read and may throw to cancel. some() is
  // called after each batch of files is stored. ready() is awaited before SRAM files are stored.
  async function add({ machines, saves, themes }, each, some, ready) {
    const all = machines.length + themes.length + saves.length;
    let done = 0;
    const one = () => each?.(++done, all);

    const roms = [];            // files for the cartridges, which have a store of their own
    for (const [path, read] of machines) {
      const name = deviceRom(path);
      if (name) roms.push([name, read]);
    }
    // The config.ini files are stored first, so that machines of an interrupted import are listed and can be deleted.
    const order = ([path]) => /\/config\.ini$/i.test(path) ? 0 : 1;
    const others = machines.filter(([path]) => !deviceRom(path)).sort((a, b) => order(a) - order(b));
    await put('machines', others, one, some);
    await put('roms', roms, one, some);
    await put('themes', themes, one, some);

    // SRAM files already in the database are newer than the imported ones and are not replaced.
    let fresh = await newSaves(saves);
    if (fresh.length) {
      await ready?.();
      fresh = await newSaves(saves);    // ready() may have stored more
    }
    await put('saves', fresh, one, some);
    navigator.storage?.persist?.().catch(() => {});
    return {
      machines: machines.length,
      roms: roms.map(([name]) => name),
      themes: themes.filter(([path]) => /^[^/]+\/theme\.xml$/i.test(path)).length,
      saves: fresh.length,
      left: saves.length - fresh.length
    };
  }

  // Returns the entries of saves whose names are not in the database.
  async function newSaves(saves) {
    const stored = await Database.keys('saves');
    return saves.filter(([name]) => !stored.includes(name));
  }

  // Replaces stored files of the same name. ready() is awaited after all files are read and before any is written.
  async function addSaves(list, ready) {
    const files = await Promise.all(list.map(async ([name, read]) => [name, await read()]));
    await ready();
    await put('saves', files.map(([name, bytes]) => [name, () => bytes]));
    return list.length;
  }

  async function clear(name) {
    const db = await openStore(), transaction = begin(db, name, 'readwrite');
    transaction.objectStore(name).clear();
    await finished(transaction);
    db.close();
  }

  /* ---- reading ---- */
  // Returns the ROM files that a config.ini uses, as paths below the Machines folder.
  function romPaths(bytes) {
    const config = new TextDecoder().decode(bytes);
    // Lines with five numbers and a path in quotes.
    const slots = [...config.matchAll(/^[ \t]*\d+ +\d+ +\d+ +\d+ +\d+ +"([^"]*)"/gm)].map(match => match[1]);
    return slots.filter(Boolean).map(path => path.replace(/\\/g, '/').replace(/^machines\//i, ''));
  }

  // Returns { ready: names, short: [name, missing files] }. A machine without any ROM of its own is not in short.
  async function list() {
    const db = await openStore(), transaction = db.transaction(['machines', 'roms']);
    const store = transaction.objectStore('machines');
    const [keys, roms] = await Promise.all([answer(store.getAllKeys()),
      answer(transaction.objectStore('roms').getAllKeys())]);
    const lowerKeys = new Set(keys.map(key => key.toLowerCase()));
    const has = path => lowerKeys.has(path.toLowerCase()) || BUNDLED_FILES.includes(path.toLowerCase())
      || roms.includes(deviceRom(path));
    const ready = [], short = [];
    await Promise.all(keys.map(async key => {
      if (/^[^/]+\.zip$/i.test(key)) {
        ready.push(key.slice(0, -4));
        return;
      }
      if (!/^[^/]+\/config\.ini$/i.test(key)) return;
      const name = key.split('/')[0];
      if (BUNDLED.includes(name)) return;
      const missing = romPaths(await answer(store.get(key))).filter(path => !has(path));
      const isOwnRom = other => other.startsWith(name + '/') && /\.(rom|bin)$/i.test(other);
      if (!missing.length) ready.push(name);
      else if (keys.some(isOwnRom)) short.push([name, [...new Set(missing)]]);
    }));
    db.close();
    ready.sort((a, b) => a.localeCompare(b));
    short.sort(([a], [b]) => a.localeCompare(b));
    return { ready, short };
  }

  // Returns [path under /Machines, bytes] for all files of a machine, with the names used in its config.ini.
  async function files(name) {
    if (BUNDLED.includes(name)) return [];
    const db = await openStore(), transaction = db.transaction(['machines', 'roms']);
    const store = transaction.objectStore('machines'), roms = transaction.objectStore('roms');
    const keys = await answer(store.getAllKeys()), byLower = new Map(keys.map(key => [key.toLowerCase(), key]));
    const wanted = new Map(keys.filter(key => key.startsWith(name + '/')).map(key => [key, key]));  // path -> key
    const shared = new Map();           // path -> name in the store "roms"
    const zip = byLower.get(name.toLowerCase() + '.zip');
    const config = byLower.get(name.toLowerCase() + '/config.ini');
    if (config) {
      wanted.delete(config);
      wanted.set(name + '/config.ini', config);
      for (const path of romPaths(await answer(store.get(config)))) {
        const key = byLower.get(path.toLowerCase());
        if (key) wanted.set(path, key);
        else if (deviceRom(path)) shared.set(path, deviceRom(path));
      }
    } else if (zip) {
      wanted.set(name + '.zip', zip);
    }
    const read = (from, list) => [...list].map(async ([path, key]) => [path, await answer(from.get(key))]);
    const out = await Promise.all([...read(store, wanted), ...read(roms, shared)]);
    db.close();
    return out.filter(([, bytes]) => bytes);
  }

  // Returns [name, bytes] of each SRAM file.
  async function saves() {
    const db = await openStore(), store = db.transaction('saves').objectStore('saves');
    const [names, contents] = await Promise.all([answer(store.getAllKeys()), answer(store.getAll())]);
    db.close();
    return names.map((name, i) => [name, new Uint8Array(contents[i])]);
  }

  async function themes() {
    const db = await openStore();
    const keys = await answer(db.transaction('themes').objectStore('themes').getAllKeys());
    db.close();
    return [...new Set(keys.map(key => key.split('/')[0]))];
  }

  return { sort, add, addSaves, saves, themes, list, files, newSaves, clear, BUNDLED };
})();
