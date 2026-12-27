// Hard disk images for the worker. The image file is read in chunks on demand and is never modified.
// Blocks written by the MSX are kept in memory and in the browser's database.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause

/* ---- hashes ---- */
// Hashes byte arrays, one after another, to two numbers of 32 bits.
function hashParts(parts) {
  let h1 = 0x811c9dc5, h2 = 0x1b873593;
  for (const bytes of parts) {
    for (const byte of bytes) {
      h1 = Math.imul(h1 ^ byte, 0x01000193);
      h2 = Math.imul(h2 ^ byte, 0x5bd1e995) ^ h2 >>> 15;
    }
  }
  return [h1 >>> 0, h2 >>> 0];
}

// Returns a short hash of the contents in hex. crypto.subtle is missing outside a secure context.
async function digest(bytes) {
  const hex = (value, length) => value.toString(16).padStart(length, '0');
  if (globalThis.crypto?.subtle) {
    const hash = new Uint8Array(await crypto.subtle.digest('SHA-1', bytes));
    return Array.from(hash.subarray(0, 10), byte => hex(byte, 2)).join('');
  }
  return hashParts([new Uint8Array(bytes)]).map(half => hex(half, 8)).join('');
}

/* ---- a hard disk image ---- */
const delay = ms => new Promise(resolve => setTimeout(resolve, ms));

class HardDisk {
  static BLOCK = 4096;
  static CHUNK = 65536;
  static KEPT = 256;        // maximum number of file chunks in memory
  static AHEAD = 16;        // maximum number of chunks in one read

  constructor(file, tell) {
    this.file = file;
    this.tell = tell;       // called without arguments when the state may have changed
    this.blocks = new Map();
    this.dirty = new Set();
    this.chunks = new Map();
    this.run = 1;           // number of chunks in the next read of a sequence
    this.problem = '';
    this.failing = false;   // true after a read failed until the next one succeeds
    this.ours = false;      // true after the stored changes are loaded, required by flush()
  }

  get state() {
    return { bytes: this.blocks.size * HardDisk.BLOCK, problem: this.problem };
  }

  static keyName(file) {
    return `key|${file.name}|${file.size}`;
  }

  // Returns the database key for the changes of an image: its name, its size and a hash of samples of its contents. The
  // key is stored and reused while the date and the start of the file stay the same, because every read may take a
  // second on Android. fresh: always read the samples.
  static async keyOf(file, fresh = false) {
    const hash = parts => hashParts(parts).map(half => half.toString(16)).join('');
    const read = async (from, length, retries = 3) => {
      try {
        return new Uint8Array(await file.slice(from, from + length).arrayBuffer());
      } catch (err) {
        if (!retries) throw err;
        await delay(200);
        return read(from, length, retries - 1);
      }
    };
    // The start for the comparison includes 64 KB after the first megabyte, where partitions often begin.
    const first = await read(0, 17 << 16), start = first.subarray(0, 1 << 20);
    const mark = `${file.lastModified}|${hash([first])}`, name = HardDisk.keyName(file);
    if (!fresh) {
      const last = await transact('sync', 'readonly', store => answer(store.get(name))).catch(() => null);
      if (last?.mark === mark) return last.key;
    }
    const step = Math.floor(file.size / 64 / 512) * 512, parts = [start];
    let next = 1;
    await Promise.all(Array.from({ length: 8 }, async () => {
      while (next < 64) {
        const i = next++;
        parts[i] = await read(i * step, 4096);
      }
    }));
    // The date is not in the key, because iPadOS may change it.
    const key = `${file.name}|${file.size}|${hash(parts)}`;
    transact('sync', 'readwrite', store => { store.put({ mark, key }, name); }).catch(() => {});
    return key;
  }

  // Finds the key, takes the lock and loads the stored changes. A failure is given in this.problem.
  async open() {
    try {
      this.key = await HardDisk.keyOf(this.file);
    } catch {
      this.problem = 'read';
      return;
    }
    try {
      // Only one page at a time may save changes to an image. The previous worker holds the lock until it has saved.
      if (navigator.locks) await this.lock();
    } catch {
      this.problem = 'busy';
      return;
    }
    try {
      const [keys, values] = await transact('hd', 'readonly', store =>
        Promise.all([answer(store.getAllKeys(this.range())), answer(store.getAll(this.range()))]));
      keys.forEach(([, block], i) => this.blocks.set(block, values[i]));
      this.ours = true;
    } catch {
      this.problem = 'store';
    }
  }

  // Resolves when the lock is taken. It is held until the worker ends.
  lock() {
    return new Promise((resolve, reject) => {
      const hold = () => {
        resolve();
        return new Promise(() => {});
      };
      navigator.locks.request('hd|' + this.key, { signal: AbortSignal.timeout(5000) }, hold).catch(reject);
    });
  }

  range() {
    return IDBKeyRange.bound([this.key, 0], [this.key, Infinity]);
  }

  setProblem(problem) {
    this.problem = problem;
    this.tell();
  }

  // A read can fail once and then succeed on Android, so it is tried for up to 2 seconds before the MSX gets an error.
  read(from, to) {
    const start = performance.now();
    for (;;) {
      try {
        const bytes = new Uint8Array(new FileReaderSync().readAsArrayBuffer(this.file.slice(from, to)));
        this.failing = false;
        if (this.problem === 'read' && this.ours) this.setProblem('');
        return bytes;
      } catch (err) {
        const now = performance.now();
        if (now - start > 2000 || this.failing) {
          this.failing = true;
          throw err;
        }
        while (performance.now() - now < 100);        // the core cannot wait for a promise
      }
    }
  }

  fromFile(block) {
    const { BLOCK, CHUNK, KEPT, AHEAD } = HardDisk;
    const at = block * BLOCK, number = Math.floor(at / CHUNK);
    let chunk = this.chunks.get(number);
    if (chunk) {
      this.chunks.delete(number);
    } else {
      // Sequential reads get longer, because opening the file takes longer than reading it.
      this.run = this.chunks.has(number - 1) ? Math.min(this.run * 2, AHEAD) : 1;
      const bytes = this.read(number * CHUNK, (number + this.run) * CHUNK);
      for (let i = 1; i * CHUNK < bytes.length; i++) {
        this.chunks.set(number + i, bytes.slice(i * CHUNK, (i + 1) * CHUNK));
      }
      chunk = bytes.slice(0, CHUNK);
    }
    this.chunks.set(number, chunk);     // the map is ordered from least to most recently used
    while (this.chunks.size > KEPT) this.chunks.delete(this.chunks.keys().next().value);
    const from = at - number * CHUNK;
    return chunk.subarray(from, from + BLOCK);
  }

  // Returns the changed content of a block, which starts as a copy of the file.
  blockForWriting(block) {
    let bytes = this.blocks.get(block);
    if (!bytes) {
      bytes = new Uint8Array(HardDisk.BLOCK);
      bytes.set(this.fromFile(block));
      this.blocks.set(block, bytes);
    }
    return bytes;
  }

  // Copies between the memory of the core and the disk at a byte offset. Returns false after an error.
  access(write, offset, memory) {
    try {
      for (let done = 0; done < memory.length;) {
        const block = Math.floor((offset + done) / HardDisk.BLOCK);
        const from = offset + done - block * HardDisk.BLOCK;
        const part = memory.subarray(done, done + HardDisk.BLOCK - from);
        if (write) {
          this.blockForWriting(block).set(part, from);
          this.dirty.add(block);
        } else {
          const bytes = this.blocks.get(block) ?? this.fromFile(block);
          part.set(bytes.subarray(from, from + part.length));
        }
        done += part.length;
      }
      return true;
    } catch {
      if (this.problem !== 'read') this.setProblem('read');
      return false;
    }
  }

  // Saves all changed blocks in one transaction, so the stored disk is never partly updated.
  flush() {
    if (!this.dirty.size || !this.ours) return this.writing;
    if (this.writing) return this.writing.then(() => this.flush());
    const blocks = [...this.dirty];
    this.dirty.clear();
    this.writing = this.writeBlocks(blocks);
    return this.writing;
  }

  async writeBlocks(blocks) {
    try {
      await transact('hd', 'readwrite', store => {
        for (const block of blocks) store.put(this.blocks.get(block), [this.key, block]);
      });
      if (this.problem === 'store') this.problem = '';
    } catch {
      for (const block of blocks) this.dirty.add(block);
      this.problem = 'store';
    }
    this.writing = undefined;
    this.tell();
  }

  // Deletes all changes, so that the disk is as in the image file again.
  async discard() {
    await this.writing;
    if (this.ours) await transact('hd', 'readwrite', store => { store.delete(this.range()); });
    this.blocks.clear();
    this.dirty.clear();
  }
}
