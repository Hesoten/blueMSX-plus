// The changed blocks of hard disk images: stored in the database, exported as a file, or written to the image.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause

const HardDiskChanges = (() => {
  const { access, all, count, keys, remove } = Database;
  const MAGIC = 'blueMSX+ HD changes 1\n';

  const range = key => IDBKeyRange.bound([key, 0], [key, Infinity]);

  // Returns [block number, bytes] of each changed block of an image.
  async function storedBlocks(key) {
    return (await all('hd', range(key))).map(([[, block], bytes]) => [block, bytes]);
  }

  // Returns a map from the keys of the images to the number of changed blocks.
  async function counts() {
    const found = new Map();
    for (const [key] of await keys('hd')) found.set(key, (found.get(key) ?? 0) + 1);
    return found;
  }

  // Returns the size of the changed blocks of an image in bytes.
  const size = async key => await count('hd', range(key)) * HardDisk.BLOCK;

  function path(key) {
    const [name, , hash] = key.split('|');
    return `HDD/${cleanName(name)}.${hash}.changes`;
  }

  // Adds the blocks that only the worker has, which are newer.
  function withRest(blocks, rest) {
    if (!rest) return blocks;
    return [...new Map([...blocks, ...rest.blocks])].sort(([a], [b]) => a - b);
  }

  // A file of changes is MAGIC, a line of JSON, and then the number (32 bits) and the bytes of each block.
  async function pack(key, rest) {
    const blocks = withRest(await storedBlocks(key), rest);
    const head = toBytes(MAGIC + JSON.stringify({ key, block: HardDisk.BLOCK, count: blocks.length }) + '\n');
    const out = new Uint8Array(head.length + blocks.length * (4 + HardDisk.BLOCK)), view = new DataView(out.buffer);
    out.set(head);
    let at = head.length;
    for (const [number, bytes] of blocks) {
      view.setUint32(at, number, true);
      out.set(bytes, at + 4);
      at += 4 + HardDisk.BLOCK;
    }
    return out.buffer;
  }

  async function unpack(buffer) {
    const bytes = new Uint8Array(buffer), text = new TextDecoder().decode(bytes.subarray(0, 4096));
    const first = text.indexOf('\n') + 1, second = text.indexOf('\n', first);
    if (text.slice(0, first) !== MAGIC || second < 0) throw new Error(T('HDD の変更データではありません'));
    const { key, block, count: blocks } = JSON.parse(text.slice(first, second));
    const start = toBytes(text.slice(0, second + 1)).length;
    if (block !== HardDisk.BLOCK || bytes.length !== start + blocks * (4 + block)) {
      throw new Error(T('HDD の変更データが破損しています'));
    }
    const view = new DataView(bytes.buffer);
    await access('hd', 'readwrite', store => {
      store.delete(range(key));
      for (let i = 0; i < blocks; i++) {
        const at = start + i * (4 + block);
        store.put(bytes.slice(at + 4, at + 4 + block), [key, view.getUint32(at, true)]);
      }
    });
  }

  // Returns the image with the changes applied. rest: { blocks, alone } that only the worker has. With alone set, the
  // blocks in the database are not used.
  async function image(file, key, rest) {
    const parts = [];
    let at = 0;
    for (const [number, bytes] of withRest(rest?.alone ? [] : await storedBlocks(key), rest)) {
      const from = number * HardDisk.BLOCK;
      if (from > at) parts.push(file.slice(at, from));
      parts.push(bytes.subarray(0, Math.min(HardDisk.BLOCK, file.size - from)));
      at = Math.min(file.size, from + HardDisk.BLOCK);
    }
    if (at < file.size) parts.push(file.slice(at));
    return new Blob(parts, { type: 'application/octet-stream' });
  }

  // Writes the changes to the image file and deletes them from the database. Fails if the file was modified after it
  // was picked. The browser replaces the file only on close(), so an error leaves it unchanged.
  async function writeBack(handle, key, picked) {
    const now = await handle.getFile(), size = now.size;
    if (now.lastModified !== picked.lastModified || await HardDisk.keyOf(now, true) !== key) {
      throw new Error(T('ファイルが別のアプリで変更されています'));
    }
    await remove('sync', HardDisk.keyName(now));
    const writer = await handle.createWritable({ keepExistingData: true });
    try {
      for (const [number, bytes] of await storedBlocks(key)) {
        const position = number * HardDisk.BLOCK;
        const data = bytes.subarray(0, Math.min(HardDisk.BLOCK, size - position));
        await writer.write({ type: 'write', position, data });
      }
      await writer.close();
    } catch (err) {
      await writer.abort().catch(() => {});
      throw err;
    }
    await remove('hd', range(key));
  }

  return { counts, size, path, pack, unpack, image, writeBack };
})();
