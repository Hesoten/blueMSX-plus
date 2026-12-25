// Runs the emulator core. The audio code has its own message port, so that the sound continues while the page's thread
// is busy.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
importScripts('core.js', 'database.js', 'disk.js');

const RATE = 44100;
const HOLD = RATE / 20;     // minimum time a key is held, because the MSX misses a shorter tap

let core, port, running = false;

// Texts from the core have one entry per line, with tabs between the fields.
const table = name => core.ccall(name, 'string').split('\n').filter(Boolean).map(line => line.split('\t'));

/* ---- keys ---- */
const downAt = new Map(), upAt = new Map();     // by key code, in frames of the clock

function key(code, down) {
  if (down) {
    upAt.delete(code);
    downAt.set(code, clock);
    core._webKey(code, 1);
  } else if (downAt.has(code)) {
    upAt.set(code, downAt.get(code) + HOLD);
  }
}

function releaseKeys() {
  for (const [code, at] of upAt) {
    if (clock < at) continue;
    core._webKey(code, 0);
    upAt.delete(code);
    downAt.delete(code);
  }
}

function allKeysUp() {
  core._webKeysUp();
  downAt.clear();
  upAt.clear();
}

/* ---- picture ---- */
let pictures = 0;           // pictures the page has not returned
let spare = [];             // returned buffers

function sendPicture() {
  if (pictures > 2) return;     // the page always holds the picture on display
  const p = core._webFrame();
  if (!p) return;
  const w = core._webFrameWidth(), h = core._webFrameHeight(), size = w * h * 4;
  let buffer = spare.pop();
  if (!buffer || buffer.byteLength !== size) buffer = new ArrayBuffer(size);
  new Uint8Array(buffer).set(core.HEAPU8.subarray(p, p + size));
  pictures++;
  const kind = core._webFrameKind();
  postMessage({ picture: buffer, w, h, wide: kind & 1, interlaced: kind & 2, rate: kind & 4 ? 50 : 60 }, [buffer]);
}

function pictureReturned(buffer) {
  pictures--;
  if (spare.length < 2) spare.push(buffer);
}

/* ---- running ---- */
let clock = 0;              // audio frames emulated
let target = 0;             // audio frames to keep queued
let sent = 0, played = 0;
let playing = false;        // false while the page holds the sound, and the machine with it
let gaps = 0, ownGaps = 0;  // ownGaps: gaps caused by startup and measure()
let gapsBefore = 0, settleAt = 0;       // gaps until settleAt are counted as ownGaps
let settings = '', lampsShown = 0, lampsAt = 0;

// busy and tools: time in ms, made: audio frames, longest: longest time for one part, low: shortest queue
const newStat = (frames = 0, since = 0) => ({ tools: 0, busy: 0, made: 0, longest: 0, low: Infinity, frames, since });
let stat = newStat();

function pump() {
  if (!running) return;
  const queued = sent - played;
  if (settleAt) {
    ownGaps = gaps - gapsBefore;
    if (performance.now() > settleAt) settleAt = 0;
    stat.low = Infinity;
  } else {
    stat.low = Math.min(stat.low, queued);
  }
  fillQueue(target - queued);
  if (playing) runAhead();
  drawTheme();
  const now = performance.now();
  if (now > lampsAt) {
    lampsAt = now + 80;
    tellLamps();
    if (deckOn) tellDeck();
  }
  if (now - stat.since >= 500) everyHalfSecond(now);
}

function fillQueue(want) {
  while (want > 0) {
    const start = performance.now();
    const frames = core._webRun(Math.min(want, RATE / 100));
    if (!frames) break;
    const p = core._webAudio() >> 1;
    const pcm = core.HEAP16.slice(p, p + frames * 2);
    core._webAudioClear();
    clock += frames;
    sent += frames;
    want -= frames;
    port.postMessage({ pcm, quiet: !!(core._webState() || rewindTimer) }, [pcm.buffer]);
    releaseKeys();
    sendPicture();
    const took = performance.now() - start;
    stat.busy += took;
    stat.made += frames;
    stat.longest = Math.max(stat.longest, took);
  }
}

// At maximum speed or during a disk or tape boost, runs the machine without sound in the remaining time.
function runAhead() {
  const from = performance.now();
  while (core._webAhead()) {
    const start = performance.now();
    if (start - from > 6 || stat.busy > 0.7 * (start - stat.since)) break;
    const frames = core._webRun(RATE / 200);
    core._webAudioClear();
    clock += frames;
    stat.made += frames;
    releaseKeys();
    sendPicture();
    stat.busy += performance.now() - start;
  }
}

function everyHalfSecond(now) {
  const time = now - stat.since, frames = core._webFrameSeq();
  const speed = stat.made / RATE * 1000 / time, load = stat.busy / time, fps = (frames - stat.frames) * 1000 / time;
  postMessage({
    stats: {
      speed, load, fps,
      tools: stat.tools / time,
      longest: stat.longest,
      queued: Math.max(0, Math.min(stat.low, target)) / RATE * 1000,
      gaps: gaps - ownGaps
    }
  });
  core._webStats(Math.round(fps), Math.round(load * 1000), Math.round(speed * 100));
  stat = newStat(frames, now);
  if (!holding) {
    for (const disk of disks) disk?.flush();
    saveSometimes(now);
  }
  tellSettings();
  tellValues();
}

function tellLamps() {
  const lamps = core._webLamps();
  if (lamps === lampsShown) return;
  lampsShown = lamps;
  postMessage({ lamps });
}

function tellSettings() {
  const now = core.ccall('webSettings', 'string');
  if (now === settings) return;
  settings = now;
  postMessage({ settings });
}

// Measures the speed by running ten emulated seconds at full speed, with pictures and without sound.
function measure() {
  const start = performance.now();
  let made = 0;
  gapsBefore = gaps - ownGaps;
  while (made < RATE * 10) {
    const frames = core._webRun(RATE / 100);
    if (!frames) break;
    made += frames;
    core._webAudioClear();
    core._webFrame();
  }
  core._webFrameAgain();
  clock += made;
  settleAt = performance.now() + 500;
  stat = newStat(core._webFrameSeq(), performance.now());
  postMessage({ measured: made / RATE * 1000 / (performance.now() - start) });
}

/* ---- Control Deck ---- */
const REWIND = 2;           // rewind speed in frames per frame period
let deckOn = false, deckTold = '';
let rewindAt = 0, rewindTimer = 0;
let seeking = 0;            // direction (-1 or 1) of the search for a different picture, 0 if none
let seekTimer = 0;

function hold(which, on) {
  if (which === 'fast') {
    core._webFast(+on);
    return;
  }
  clearTimeout(rewindTimer);
  rewindTimer = 0;
  core._webRewindHold(+on);
  if (!on) return;
  seeking = 0;
  rewindAt = performance.now();
  rewindOn();
}

// Goes back by the frames that are due, so a slow device shows fewer pictures at the same rewind speed.
function rewindOn() {
  const now = performance.now(), rate = core._webFrameKind() & 4 ? 50 : 60;
  const ms = 1000 / rate / REWIND, due = Math.floor((now - rewindAt) / ms);
  if (due >= REWIND) {
    const frames = Math.min(due, 12);
    core._webRewind(frames);
    sendPicture();
    rewindAt = due > frames ? now : rewindAt + frames * ms;
  }
  rewindTimer = setTimeout(rewindOn, 2);
}

// change: go to the next picture that differs. The search continues in seek() if it takes long.
function step(way, change) {
  const more = core._webStep(way, +change);
  sendPicture();
  seekAgain(more ? way : 0);
}

function seek() {
  if (!running || !seeking) return;
  const from = performance.now();
  let more;
  do more = core._webStepOn();
  while (more && performance.now() - from < 12);
  sendPicture();
  seekAgain(more ? seeking : 0);
}

function seekAgain(way) {
  clearTimeout(seekTimer);
  seeking = way;
  if (way) seekTimer = setTimeout(seek);
}

function tellDeck() {
  const deck = {
    frame: core._webFrameNumber(),
    step: core._webBackRefusal(1),
    rewind: core._webBackRefusal(0),
    gaveUp: core._webStepGaveUp(),
    seeking
  };
  const text = JSON.stringify(deck);
  if (text === deckTold) return;
  deckTold = text;
  postMessage({ deck });
}

function pause() {
  seeking = 0;
  core._webPause();
}

/* ---- theme ---- */
let themeOn = false, themeAt = 0, pressedAt = 0;
let texts = [];             // text that the page draws over the theme picture sent with it
let points = [];            // pointer events not yet sent to the theme
let values = '', video = '';

function tellValues() {
  const now = core.ccall('webValues', 'string');
  if (now !== values) {
    values = now;
    postMessage({ values });
  }
  const chips = core.ccall('webVideo', 'string');
  if (chips !== video) {
    video = chips;
    postMessage({ video: table('webVideo').map(([on, name]) => ({ on: !!+on, name })) });
  }
}

function addPoint(point) {
  // Only the latest of several movements is needed.
  if (points.at(-1)?.button === -1 && point.button === -1) points.pop();
  points.push(point);
  drawTheme();
}

// A release waits for HOLD like a key, because the MSX misses a quick tap on the theme's keyboard.
const isDue = point => point.button || clock >= pressedAt + HOLD || core._webState();

function drawTheme() {
  if (!themeOn) return;
  while (points.length && isDue(points[0])) {
    const { x, y, button } = points.shift();
    if (button === 1) pressedAt = clock;
    const tip = core.ccall('webThemePointer', 'string', ['number', 'number', 'number'], [x, y, button]);
    postMessage({ tip });
    if (button !== -1) tellValues();
    themeAt = 0;
  }
  const now = performance.now();
  if (now < themeAt) return;
  themeAt = now + 60;
  const p = core._webThemeDraw() >> 2;
  const over = texts;
  texts = [];
  if (!p) return;
  const [x, y, w, h] = core.HEAP32.subarray(p, p + 4);
  const skin = core.HEAPU8.slice((p + 4) * 4, (p + 4 + w * h) * 4).buffer;
  postMessage({ skin, x, y, w, h, texts: over }, [skin]);
}

function tellLayout() {
  const p = core._webThemeLayout() >> 2;
  if (!p) {
    postMessage({ layout: null });
    return;
  }
  const [w, h, x, y, ew, eh, bar0, bar1, bar2, color0, color1, color2, bar3, cornerCount] =
    core.HEAP32.subarray(p, p + 16);
  const corners = [...core.HEAP32.slice(p + 16, p + 16 + cornerCount * 2)];
  const bar = [bar0, bar1, bar2, bar3], colors = [color0, color1, color2];
  postMessage({ layout: { w, h, x, y, ew, eh, bar, colors, corners } });
}

// Copies the files of the user's themes selected by isWanted(key) from the database to the core's file system. The
// theme.xml files are copied at startup, and the other files of a theme when it is shown.
const copied = new Set();
async function readThemes(isWanted) {
  try {
    const db = await openStore(), stored = db.transaction('themes').objectStore('themes');
    const keys = (await answer(stored.getAllKeys())).filter(name => !copied.has(name) && isWanted(name));
    const files = await Promise.all(keys.map(name => answer(stored.get(name))));
    db.close();
    keys.forEach((name, i) => {
      copied.add(name);
      const path = '/Themes/' + name.replace(/\/theme\.xml$/i, '/Theme.xml');
      core.FS.mkdirTree(path.slice(0, path.lastIndexOf('/')));
      core.FS.writeFile(path, new Uint8Array(files[i]));
    });
  } catch { /* the built-in themes still work */ }
}

let shows = 0, wanted = null;       // wanted: theme to show at the end of startup
async function showTheme({ name, page }) {
  const turn = ++shows, path = table('webThemes').find(theme => theme[0] === name)?.[1];
  if (path) {
    // A theme can use the pictures of another theme, such as "../Other/fonts/font.bmp".
    const own = path.replace(/^\/?Themes\//, '');
    const xml = core.FS.readFile(`/Themes/${own}/Theme.xml`, { encoding: 'utf8' }).replace(/\\/g, '/').toLowerCase();
    await readThemes(file => {
      const folder = file.split('/')[0];
      return folder === own || xml.includes(`/${folder.toLowerCase()}/`);
    });
  }
  if (turn !== shows) return;
  points = [];
  themeOn = !!core.ccall('webThemeShow', 'number', ['string', 'number'], [name, page]);
  tellLayout();
  themeAt = 0;
  drawTheme();
}

function onEvent(name, a, b) {
  if (name === 'values') {
    tellValues();
    return;
  }
  if (name === 'themePage' && themeOn) tellLayout();
  postMessage({ event: name, a, b });
}

function setLanguage(lang) {
  core._webLanguage(+(lang === 'en'));
  postMessage({ types: table('webRomTypes') });
  drawTheme();
}

/* ---- tool windows ---- */
const toolsOn = new Set();
let late = 0;               // audio output latency in frames

// Draws a frame of a tool window. Sound has priority: when less than half of the target is queued, the page gets a null
// buffer and asks again.
function drawTool({ tool, w, h, scale, events }) {
  let buffer = null;
  if (running && toolsOn.has(tool)) {
    pump();
    const start = performance.now();
    for (const e of events) {
      if (e.wheel) core._webToolWheel(tool, e.x, e.y);
      else core._webToolPointer(tool, e.x, e.y, e.button, e.touch);
    }
    if (sent - played >= target / 2) {
      core._webUnheard(Math.max(0, sent - played) + late);
      const p = core._webToolDraw(tool, w, h, scale);
      if (p) buffer = core.HEAPU8.slice(p, p + core._webToolSize()).buffer;
    }
    stat.tools += performance.now() - start;
  }
  postMessage({ tool, buffer, w, h, held: buffer ? core._webToolHeld(tool) : 0 }, buffer ? [buffer] : []);
}

function showTool(tool, on) {
  if (on) toolsOn.add(tool);
  else toolsOn.delete(tool);
  if (running) core._webToolShow(tool, on);
}

/* ---- floppies and tapes ---- */
// The media by the page's id, as { id, key, name, path, told, kept, writing }. told: the contents that the page has.
// kept: the contents in the database, or null after a failed write. writing: the write in progress, or null.
const inserted = new Map();
const floppies = [null, null];
let tape = null, tapeWrites = 0;

// Writes a file to /media/<key>/ and returns its path. key is the hash of the contents. Save files are named after the
// ROM, so the file name is kept. A state opens its files by path, so the path must not change.
function writeMedium(name, bytes, key) {
  const dot = name.lastIndexOf('.'), folder = '/media/' + key;
  core.FS.mkdirTree(folder);
  const file = dot < 0 ? name : name.slice(0, dot) + name.slice(dot).toLowerCase();
  const path = folder + '/' + file.replace(/\//g, '_');
  core.FS.writeFile(path, new Uint8Array(bytes));
  return path;
}

// Writes a disk or tape to the core's file system, unless it is already there.
function put(image) {
  if (inserted.has(image.id)) return;
  // The same image in a drive may contain newer data, so its file is used and not written again.
  const live = [...floppies, tape].find(other => other?.key === image.key);
  const { id, key: imageKey, name } = image;
  const path = live ? live.path : writeMedium(name, image.bytes, imageKey.split('|').pop());
  const told = new Uint8Array(image.bytes), stored = image.unsaved ? null : new Uint8Array(image.bytes);
  inserted.set(id, { id, key: imageKey, name, path, told, kept: live ? live.kept : stored });
}

function insert(drive, disk) {
  const old = floppies[drive];
  // put() does not replace a disk that was inserted before, so the data written to it is kept.
  if (disk) put(disk);
  floppies[drive] = disk && inserted.get(disk.id);
  core.ccall('webInsertDisk', null, ['number', 'string'], [drive, disk ? floppies[drive].path : '']);
  if (old) keepFloppy(old);        // the core writes the remaining data when the disk is ejected
}

function insertTape(image) {
  const old = tape;
  if (image) put(image);
  tape = image && inserted.get(image.id);
  prepareTape(image);
  core.ccall('webInsertTape', null, ['string'], [image ? tape.path : '']);
  if (!old) return;
  postMessage({ tapeAt: old.id, pos: core._webTapeLeftAt() });
  tapeWritten();
  keepFloppy(old);                 // ejecting may write the end of a save to the file
  if (tape && tape !== old) keepFloppy(tape);      // the same tape, inserted again
}

// Sets the position of the next inserted tape, and whether it can be written to.
function prepareTape(image) {
  core._webNextTape(image?.pos ?? 0, +!!(image && !image.readOnly));
}

// Whether the tape was written to since the last call.
function tapeWritten() {
  const now = core._webTapeWrites() >>> 0, more = now !== tapeWrites;
  tapeWrites = now;
  return more;
}

function tellTapePosition() {
  if (tape) postMessage({ tapeAt: tape.id, pos: core._webTapePosition() });
}

function tellTapeFiles() {
  const tapeFiles = table('webTapeFiles').map(([pos, type, name]) => ({ pos: +pos, type: +type, name }));
  postMessage({ tapeFiles, pos: core._webTapePosition() });
}

function same(a, b) {
  if (!a || a.length !== b.length) return false;
  for (let i = 0; i < a.length; i++) if (a[i] !== b[i]) return false;
  return true;
}

// Saves a changed floppy or tape to the database under its original key and sends it to the page.
function keepFloppy(image) {
  const { id, key: imageKey, name } = image, bytes = core.FS.readFile(image.path);
  if (!same(image.told, bytes)) {
    image.told = bytes;
    postMessage({ floppy: { id, bytes: bytes.slice().buffer } });
  }
  if (same(image.kept, bytes)) return image.writing;
  image.kept = bytes;
  const write = () => transact('disks', 'readwrite', store => {
    store.get(imageKey).onsuccess = e => {
      store.put({ ...e.target.result, name, key: imageKey, bytes: bytes.buffer, time: Date.now() }, imageKey);
    };
  });
  const succeeded = () => postMessage({ kept: 'disks', id });
  const failed = () => {
    if (image.kept === bytes) image.kept = null;
    postMessage({ unsaved: 'disks', id });
  };
  // One write at a time, because a repeated older one would replace a newer one. The content is the one of this moment,
  // because a state that is saved now depends on it.
  const writing = Promise.resolve(image.writing).then(write).then(succeeded, failed).then(() => {
    if (image.writing === writing) image.writing = null;
  });
  image.writing = writing;
  return writing;
}

// Saves the disks in the drives, the tape if it was written to, and ejected media that could not be saved before.
// last: true after the machine has stopped, because stopping writes the end of a tape.
function keepFloppies(last = false) {
  core._webFlushDisks();
  const written = tapeWritten() || last;
  const isWanted = image => floppies.includes(image) || !image.kept || image.writing || written && image === tape;
  return Promise.all([...inserted.values()].filter(isWanted).map(keepFloppy));
}

/* ---- saved data of the machine and cartridges (SRAM, flash, clock) ---- */
const saved = new Map();    // file name -> contents that were loaded or passed to the database
const inDatabase = new Map();       // file name -> contents that this worker last loaded or stored
let savesKnown = false, saving = null, savesFailed = false;
let ownTab;                 // id of the tab of this worker, which has the lock at the start

async function openSaves() {
  ownTab = await lockOwner();
  core.FS.mkdir('/SRAM');
  try {
    const [names, files] = await transact('saves', 'readonly', store =>
      Promise.all([answer(store.getAllKeys()), answer(store.getAll())]));
    names.forEach((name, i) => {
      try {
        core.FS.writeFile('/SRAM/' + name, new Uint8Array(files[i]));
        const bytes = new Uint8Array(files[i]);
        saved.set(name, bytes);
        inDatabase.set(name, bytes);
      } catch { /* a file with an invalid name is skipped */ }
    });
    savesKnown = true;
  } catch {
    postMessage({ unsaved: 'saves' });
  }
}

// Whether two versions of a save file are the same. The core takes the time from the device at each start, so the time
// in a .cmos file (registers 0 to 12 and the leap year in 24) does not count.
function sameSave(name, a, b) {
  if (!a || !name.endsWith('.cmos')) return same(a, b);
  const withoutTime = bytes => bytes.map((value, i) => i < 13 || i === 24 ? 0 : value);
  return same(withoutTime(a), withoutTime(b));
}

// Returns [name, bytes] of the files in /SRAM that are not in the database.
function newSaves() {
  const names = core.FS.readdir('/SRAM').filter(name => name !== '.' && name !== '..');
  return names.map(name => [name, core.FS.readFile('/SRAM/' + name)])
    .filter(([name, bytes]) => !sameSave(name, saved.get(name), bytes));
}

// Returns the id of the tab that holds the lock of lock.js, or undefined.
async function lockOwner() {
  const locks = await navigator.locks?.query().catch(() => null);
  return locks?.held.find(lock => lock.name === 'bluemsx-running')?.clientId;
}

// Whether the database has the version that this worker knows.
function isKnown(name, stored) {
  const known = inDatabase.get(name);
  return stored ? same(known, new Uint8Array(stored)) : !known;
}

function keepSaves() {
  // The stored files could not be read, so they must not be overwritten.
  if (!savesKnown) return Promise.resolve();
  const fresh = newSaves();
  for (const [name, bytes] of fresh) saved.set(name, bytes);
  savesFailed = false;
  if (!fresh.length) return saving ?? Promise.resolve();
  let written;
  const write = async () => {
    // Another tab takes the lock when this one is suspended. The files that it has stored are newer.
    const hasLock = await lockOwner() === ownTab;
    await transact('saves', 'readwrite', store => {
      written = [];
      for (const [name, bytes] of fresh) {
        store.get(name).onsuccess = e => {
          if (!hasLock && !isKnown(name, e.target.result)) return;
          store.put(bytes, name);
          written.push([name, bytes]);
        };
      }
    });
  };
  const succeeded = () => {
    for (const [name, bytes] of written) inDatabase.set(name, bytes);
    postMessage({ kept: 'saves' });
  };
  const failed = () => {
    savesFailed = true;
    for (const [name, bytes] of fresh) if (saved.get(name) === bytes) saved.delete(name);
    postMessage({ unsaved: 'saves' });
  };
  saving = Promise.resolve(saving).then(write).then(succeeded, failed);        // one write at a time
  return saving;
}

let nextSave = 0;
function saveSometimes(now) {
  if (now < nextSave) return;
  nextSave = performance.now() + 5000;
  keepFloppies();
  if (core._webSaveSram() || savesFailed) keepSaves();
}

async function keepAll() {
  if (running) {
    core._webSaveSram();
    tellTapePosition();
  }
  await Promise.all([running && keepSaves(), running && keepFloppies(), ...disks.map(disk => disk?.flush())]);
}

// Returns the files of /SRAM and the hard disk blocks that are not in the database, for export by the page.
// alone: the stored blocks were not loaded, so they must not be combined with these.
function unkept() {
  const hd = disks.filter(disk => disk?.dirty.size).map(disk => ({
    key: disk.key,
    name: disk.file.name,
    alone: !disk.ours,
    blocks: [...disk.dirty].map(block => [block, disk.blocks.get(block)])
  }));
  return { saves: running ? newSaves() : [], hd };
}

/* ---- save states ---- */
// Later changes of disks and saves are not stored until 'release', so that the stored ones match the state.
let holding = false;

function saveState(id, holdLater) {
  holding = holdLater;
  let bytes = null;
  if (running) tellTapePosition();
  if (running && core.ccall('webSaveState', 'number', ['string'], ['/save.sta'])) {
    bytes = core.FS.readFile('/save.sta').buffer;
    core.FS.unlink('/save.sta');
  }
  // The disks are saved as well, because the state depends on their current contents.
  keepAll().then(() => {
    const { saves, hd } = unkept();
    const complete = !saves.length && !hd.length && [...inserted.values()].every(image => image.kept);
    postMessage({ stateSaved: id, bytes, complete }, bytes ? [bytes] : []);
  });
}

/* ---- hard disks ---- */
const disks = [];           // HardDisk at index slot * 2 + unit

function tellDisk(n) {
  postMessage({ disk: n, key: disks[n].key, ...disks[n].state });
}

async function openDisk(n, file) {
  disks[n] = new HardDisk(file, () => tellDisk(n));
  await disks[n].open();
  tellDisk(n);
}

function openDisks(slots) {
  return Promise.all(slots.flatMap((slot, i) =>
    slot.disks.map((file, unit) => file && openDisk(i * 2 + unit, file))));
}

// Stops the machine, saves all other data and deletes the changes of hard disk n.
async function discard(n) {
  const wasRunning = running;
  running = false;
  try {
    if (wasRunning) {
      core._webStop();
      tellTapePosition();
      await Promise.all([keepSaves(), keepFloppies(true)]);
    }
    await disks[n].discard();
    postMessage({ discarded: true, name: disks[n].file.name });
  } catch {
    postMessage({ discarded: false });
  }
}

/* ---- start and end ---- */
// Creates the core from the module that the page has compiled, which is faster than compiling it for every worker.
function createCore(module) {
  return new Promise((resolve, reject) => {
    const instantiateWasm = (imports, done) => {
      WebAssembly.instantiate(module, imports).then(instance => done(instance, module)).catch(reject);
      return {};
    };
    BlueMsxCore({ instantiateWasm, print: () => {}, printErr: () => {} }).then(resolve, reject);
  });
}

async function start(d) {
  // Set before the first await, because messages may change these during startup.
  for (const tool of d.tools) toolsOn.add(tool);
  deckOn = d.deck;
  wanted = d.theme;
  await openDisks(d.slots);
  core = await createCore(d.wasm);
  writeMachine(d);
  await openSaves();
  core.hd = (write, n, offset, p, length) => disks[n].access(write, offset, core.HEAPU8.subarray(p, p + length));
  const problem = insertCartridges(d.slots);
  if (problem) {
    postMessage({ failed: problem });
    return;
  }
  core.event = onEvent;
  core.themeText = (x, y, w, h, color, right, text) => texts.push({ x, y, w, h, color, right, text });
  await readThemes(file => /^[^/]+\/theme\.xml$/i.test(file));
  const started = startMachine(d);
  if (!started) return;
  insertMedia(d);
  postMessage({ themes: table('webThemes').map(([name]) => name) });
  tellValues();
  let shown;
  do await showTheme(shown = wanted);      // another theme can be chosen while this waits
  while (shown !== wanted);
  stat.since = performance.now();
  settleAt = stat.since + 500;
  running = true;
  for (const tool of toolsOn) showTool(tool, true);
  postMessage({
    started: true,
    types: table('webRomTypes'),
    missing: table('webWarnings'),
    turboR: !!core._webTurboR(),
    drives: core._webDrives(),
    units: [core._webHardDiskUnits(0), core._webHardDiskUnits(1)]
  });
  pump();
}

// Later files replace earlier ones with the same name.
function writeMachine({ builtIn, roms, machineFiles }) {
  core.FS.mkdir('/media');
  const shared = roms.map(([name, bytes]) => ['Shared Roms/' + name, bytes]);
  for (const [name, bytes] of [...builtIn, ...shared, ...machineFiles]) {
    core.FS.mkdirTree('/Machines/' + name.split('/').slice(0, -1).join('/'));
    core.FS.writeFile('/Machines/' + name, new Uint8Array(bytes));
  }
}

// Returns a message from the core if a cartridge cannot be used.
function insertCartridges(slots) {
  for (const [i, { cart, rom, type, disks: files }] of slots.entries()) {
    const path = cart || (rom ? writeMedium(rom.name, rom.bytes, rom.key) : '');
    if (!path) continue;
    const problem = core.ccall('webSetCart', 'string', ['number', 'string', 'number'], [i, path, type]);
    if (problem) return problem;
    files.forEach((file, unit) => { if (file) core._webSetHardDisk(i, unit, file.size); });
  }
  return '';
}

// Returns false after an error.
function startMachine(d) {
  if (d.state) {
    for (const disk of d.floppies) if (disk) put(disk);
    if (d.tape) put(d.tape);
    prepareTape(d.tape);
    core.FS.writeFile('/start.sta', new Uint8Array(d.state));
  }
  core._webLanguage(+(d.lang === 'en'));
  const types = ['string', 'string', 'number', 'string', 'string'];
  const values = [d.machine, d.state ? '/start.sta' : '', RATE, d.settings, d.values];
  if (core.ccall('webStart', 'number', types, values)) return true;
  postMessage({ failed: core.ccall('webError', 'string') });
  return false;
}

function insertMedia(d) {
  if (d.state) {
    // Loading the state has already inserted its disks and tape.
    d.floppies.forEach((disk, drive) => { if (disk) floppies[drive] = inserted.get(disk.id); });
    if (d.tape) tape = inserted.get(d.tape.id);
    return;
  }
  d.floppies.forEach((disk, drive) => { if (disk) insert(drive, disk); });
  if (d.tape) insertTape(d.tape);
}

async function end() {
  const wasRunning = running;
  running = false;
  if (wasRunning) {
    // After an error in the core a save file can be incomplete, so the save files are not stored.
    let clean = true;
    try {
      core._webStop();
      tellTapePosition();
    } catch {
      clean = false;
    }
    await Promise.all([clean && keepSaves(), keepFloppies(clean)]);
  }
  await Promise.all(disks.map(disk => disk?.flush()));
  tellEnd();
}

function tellEnd() {
  postMessage({ ended: true });
  close();
}

/* ---- audio port ---- */
function usePort(newPort, ms) {
  if (port) port.onmessage = null;
  port = newPort;
  sent = played = gaps = ownGaps = gapsBefore = 0;
  port.onmessage = ({ data }) => {
    playing = data.played > played;
    played = data.played;
    gaps = data.gaps;
    pump();
  };
  setTarget(ms);
}

function setTarget(ms) {
  target = Math.round(RATE * ms / 1000);
  port.postMessage({ wait: Math.round(target * 0.9) });
}

/* ---- messages from the page ---- */
const RECEIVERS = {
  start(d) {
    usePort(d.port, d.buffer);
    start(d).catch(err => postMessage({ failed: String(err) }));
  },
  port(d) {
    usePort(d.port, d.buffer);
    pump();
  },
  buffer(d) {
    setTarget(d.ms);
    pump();
  },
  theme(d) {
    if (running) showTheme(d);
    else wanted = d;
  },
  tool(d) {
    late = d.late;
    drawTool(d);
  },
  deck(d) {
    deckOn = d.on;
    deckTold = '';
  },
  given: d => pictureReturned(d.buffer),
  show: d => showTool(d.tool, d.on),
  point: d => addPoint(d),
  end: () => end().catch(tellEnd),
  saves: d => keepAll().then(() => postMessage({ savesKept: d.id })),
  unkept: d => postMessage({ unkept: unkept(), id: d.id }),
  state: d => saveState(d.id, d.hold),
  release: () => { holding = false; },
  discard: d => discard(d.disk)
};

// These are ignored while no machine runs.
const RUNNING_RECEIVERS = {
  set(d) {
    core.ccall('webSetValue', null, ['string', 'number'], [d.name, d.value]);
    tellValues();
  },
  video(d) {
    core._webShowVideo(d.index);
    tellValues();
  },
  key: d => key(d.code, d.down),
  keysUp: () => allKeysUp(),
  disk: d => insert(d.drive, d.disk),
  tape: d => insertTape(d.tape),
  tapeWritable: d => core._webTapeWritable(+d.on),
  tapeSeek: d => core._webTapeSeek(d.pos),
  tapeFiles: () => tellTapeFiles(),
  language: d => setLanguage(d.lang),
  pause: () => pause(),
  step: d => step(d.way, d.change),
  hold: d => hold(d.which, d.on),
  measure: () => measure()
};

onmessage = ({ data }) => {
  RECEIVERS[data.do]?.(data);
  if (running) RUNNING_RECEIVERS[data.do]?.(data);
};
