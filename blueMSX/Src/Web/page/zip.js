// Reads single files of a zip on demand, and creates a zip without compression.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause

const CRC_TABLE = Uint32Array.from({ length: 256 }, (_, n) => {
  for (let bit = 0; bit < 8; bit++) n = n & 1 ? n >>> 1 ^ 0xedb88320 : n >>> 1;
  return n;
});
function crc32(bytes) {
  let crc = -1;
  for (let i = 0; i < bytes.length; i++) crc = CRC_TABLE[(crc ^ bytes[i]) & 255] ^ crc >>> 8;
  return ~crc >>> 0;
}

const toBytes = text => new TextEncoder().encode(text);

// Makes a name valid as a file name.
const cleanName = name => name.replace(/[\\/:*?"<>|\x00-\x1f]/g, '_').replace(/^\.+$/, '_');

// Signatures and sizes of the records of a zip.
const ZIP_LOCAL = 0x04034b50, ZIP_LOCAL_SIZE = 30;
const ZIP_ENTRY = 0x02014b50, ZIP_ENTRY_SIZE = 46;
const ZIP_END = 0x06054b50, ZIP_END_SIZE = 22;
const ZIP_STORED = 0, ZIP_DEFLATED = 8;         // compression methods

// Returns [path, () => bytes, size] for each file in a zip. Files larger than largest bytes are left out.
async function unzip(file, largest) {
  // The end record is followed by a comment of up to 64 KB.
  const tail = new DataView(await file.slice(Math.max(0, file.size - 65558)).arrayBuffer());
  let end = tail.byteLength - ZIP_END_SIZE;
  while (end >= 0 && tail.getUint32(end, true) !== ZIP_END) end--;
  if (end < 0) throw new Error(T('zip ファイルではありません'));
  const count = tail.getUint16(end + 10, true);
  const size = tail.getUint32(end + 12, true), start = tail.getUint32(end + 16, true);
  const directory = new DataView(await file.slice(start, start + size).arrayBuffer());
  try {
    return readDirectory(file, directory, count, largest);
  } catch (err) {
    throw err instanceof RangeError ? new Error(T('zip ファイルが破損しています')) : err;
  }
}

function readDirectory(file, directory, count, largest) {
  const files = [];
  for (let i = 0, at = 0; i < count; i++) {
    if (directory.getUint32(at, true) !== ZIP_ENTRY) throw new Error(T('zip ファイルが破損しています'));
    const nameLength = directory.getUint16(at + 28, true);
    const entry = {
      name: zipName(new Uint8Array(directory.buffer, at + ZIP_ENTRY_SIZE, nameLength)),
      method: directory.getUint16(at + 10, true),
      crc: directory.getUint32(at + 16, true),
      packed: directory.getUint32(at + 20, true),
      size: directory.getUint32(at + 24, true),
      start: directory.getUint32(at + 42, true)
    };
    if (!entry.name.endsWith('/') && entry.size <= largest) {
      files.push([entry.name, () => readZipFile(file, entry), entry.size]);
    }
    at += ZIP_ENTRY_SIZE + nameLength + directory.getUint16(at + 30, true) + directory.getUint16(at + 32, true);
  }
  return files;
}

// Zips made on Windows may have Japanese names in Shift_JIS.
function zipName(bytes) {
  try {
    return new TextDecoder('utf-8', { fatal: true }).decode(bytes);
  } catch {
    return new TextDecoder('shift_jis').decode(bytes);
  }
}

async function readZipFile(file, { name, method, crc, packed, size, start }) {
  const head = new DataView(await file.slice(start, start + ZIP_LOCAL_SIZE).arrayBuffer());
  const from = start + ZIP_LOCAL_SIZE + head.getUint16(26, true) + head.getUint16(28, true);
  if (method !== ZIP_STORED && method !== ZIP_DEFLATED) {
    throw new Error(T('{0} の圧縮形式には対応していません', name));
  }
  const broken = new Error(T('{0} が破損しています', name));
  let stream = file.slice(from, from + packed).stream();
  if (method === ZIP_DEFLATED) stream = stream.pipeThrough(new DecompressionStream('deflate-raw'));
  const reader = stream.getReader(), out = new Uint8Array(size);
  let filled = 0;
  try {
    for (;;) {
      const { done, value } = await reader.read();
      if (done) break;
      out.set(value, filled);           // throws when there is more data than the size given in the zip
      filled += value.length;
    }
  } catch {
    reader.cancel().catch(() => {});
    throw broken;
  }
  if (filled !== size || crc32(out) !== crc) throw broken;
  return out.buffer;
}

// files: [name, Uint8Array] for each file. Returns a Blob.
function makeZip(files) {
  const now = new Date(), parts = [], directory = [];
  const time = now.getHours() << 11 | now.getMinutes() << 5 | now.getSeconds() >> 1;
  const date = now.getFullYear() - 1980 << 9 | now.getMonth() + 1 << 5 | now.getDate();
  let at = 0, directorySize = 0;
  for (const [name, bytes] of files) {
    const nameBytes = toBytes(name), crc = crc32(bytes);
    // Writes the fields that the local header and the directory entry have in common.
    const putFields = view => {
      [20, 0x800, ZIP_STORED, time, date].forEach((value, i) => view.setUint16(i * 2, value, true));
      [crc, bytes.length, bytes.length].forEach((value, i) => view.setUint32(10 + i * 4, value, true));
      view.setUint16(22, nameBytes.length, true);
    };
    const local = new DataView(new ArrayBuffer(ZIP_LOCAL_SIZE));
    local.setUint32(0, ZIP_LOCAL, true);
    putFields(new DataView(local.buffer, 4));
    const entry = new DataView(new ArrayBuffer(ZIP_ENTRY_SIZE));
    entry.setUint32(0, ZIP_ENTRY, true);
    entry.setUint16(4, 20, true);
    putFields(new DataView(entry.buffer, 6));
    entry.setUint32(42, at, true);
    parts.push(local, nameBytes, bytes);
    directory.push(entry, nameBytes);
    at += ZIP_LOCAL_SIZE + nameBytes.length + bytes.length;
    directorySize += ZIP_ENTRY_SIZE + nameBytes.length;
  }
  const end = new DataView(new ArrayBuffer(ZIP_END_SIZE));
  end.setUint32(0, ZIP_END, true);
  end.setUint16(8, files.length, true);
  end.setUint16(10, files.length, true);
  end.setUint32(12, directorySize, true);
  end.setUint32(16, at, true);
  return new Blob([...parts, ...directory, end], { type: 'application/zip' });
}
