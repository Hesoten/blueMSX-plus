// The sound output of the page. audio.js plays the samples that the worker sends.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $ } from './common.js';
import { RATE, PAUSED, emu } from './emu.js';
import { follow } from './power.js';
import { pause } from './controls.js';
import { asking } from './resume.js';

export let ctx = null;          // the AudioContext
export let via = '';            // audio API in use, for the performance report
let node = null;                // plays the samples of the current worker
let feed = null;                // the source of node when it is a ScriptProcessor
const FADE = 100;               // ms, longer than a fade in audio.js
const SILENCE = 1000;           // ms of silence before the audio output is suspended

// Safari can have sound queued that it does not report, and plays it later even if the context was suspended or closed.
// Contexts with the same sample rate share this queue. Therefore each start of a machine gets a new context there, with
// a slightly different rate. The change in pitch is too small to be heard.
const SEPARATE = !!navigator.audioSession;
const RATES = 32;               // number of rates, which differ by less than 1 Hz and are exact in a float
let opened = Math.floor(Math.random() * RATES);         // also differs from the rate before a reload
let used = false;               // ctx has played samples
let ready = null;               // resolves when connectAudio() can use ctx
let spare = null;               // context for the next start

function openContext() {
  // The playback type keeps the sound audible when the silent switch of an iPad is on.
  if (navigator.audioSession) navigator.audioSession.type = 'playback';
  const Context = window.AudioContext || window.webkitAudioContext;
  const sampleRate = RATE + (SEPARATE ? opened++ % RATES / RATES : 0);
  let context;
  try {
    context = new Context({ sampleRate, latencyHint: 'interactive' });
  } catch {
    context = new Context();
  }
  context.onstatechange = () => {
    if (context === ctx) $('cover').hidden = !emu.power || !$('off').hidden || audible();
  };
  return { context, loading: addWorklet(context) };
}

// A machine that starts after a file was picked may start too late to be in a user gesture. A context that was resumed
// in the click on the file input can be resumed again at any time.
if (SEPARATE) {
  addEventListener('click', e => {
    if (!emu.power || !used || spare || !e.target.matches?.('input[type=file]')) return;
    spare = openContext();
    spare.context.resume().catch(() => {});
    spare.context.suspend().catch(() => {});
  }, true);
}

// Prepares the AudioContext for a start. Must be called in a user gesture if possible, because browsers block the sound
// otherwise. again: opens a new one in any case. Resolves when connectAudio() can be called.
export function freshAudio(again = stuck) {
  if (!ctx || again || SEPARATE && used) {
    const old = ctx, { context, loading } = spare ?? openContext();
    spare = null;
    used = stuck = false;
    ctx = context;
    ready = loading.then(name => { if (context === ctx) via = name; });
    if (old) setTimeout(() => old.close().catch(() => {}), FADE);
    if (holds.has('closed')) suspendSoon();
  }
  if (!holds.has('closed')) ctx.resume().catch(() => {});
  return ready;
}

let copy = null;                // URL of a copy of audio.js, which every context after the first one uses

async function copyScript() {
  const response = await fetch('audio.js');
  if (!response.ok) throw new Error('audio.js');
  const text = await response.text();
  copy = URL.createObjectURL(new Blob([text], { type: 'text/javascript' }));
}

// Returns the API for the report.
async function addWorklet(context) {
  const worklet = context.audioWorklet;
  if (!worklet) return 'ScriptProcessor';
  try {
    if (!ctx) {
      await worklet.addModule('audio.js');
      return 'AudioWorklet';
    }
  } catch { /* tried again below */ }
  try {
    if (!copy) await copyScript();
    await worklet.addModule(copy);
    return 'AudioWorklet (blob)';
  } catch {
    return 'ScriptProcessor';
  }
}

// Returns the port on which the worker sends the samples.
export function connectAudio() {
  const { port1, port2 } = new MessageChannel();
  const near = Math.abs(ctx.sampleRate - RATE) < 1;
  const step = near ? 1 : RATE / ctx.sampleRate;
  used = true;
  endNode();
  if (via === 'ScriptProcessor') {
    const mine = feed = new Feed(port1, step);
    node = ctx.createScriptProcessor(512, 0, 2);
    node.onaudioprocess = e => mine.fill(e.outputBuffer.getChannelData(0), e.outputBuffer.getChannelData(1));
  } else {
    const options = { numberOfInputs: 0, outputChannelCount: [2], processorOptions: { step } };
    node = new AudioWorkletNode(ctx, 'feed', options);
    node.port.postMessage({ port: port1 }, [port1]);
  }
  node.connect(ctx.destination);
  changeFeed({ held: holds.size > 0 });
  return port2;
}

/* ---- stopping the sound ---- */
// Every stop fades out in audio.js. The machine waits while the sound is held, because its samples are not played.
const holds = new Set();        // 'load' while a state is loaded, 'closed' while the audio output is not needed
let closing;                    // timer

function changeFeed(values) {
  if (feed) Object.assign(feed, values);
  else node?.port.postMessage(values);
}

export function holdSound(why, on) {
  if (on) holds.add(why);
  else holds.delete(why);
  changeFeed({ held: holds.size > 0 });
}

function endNode() {
  if (!node) return;
  const old = node;
  changeFeed({ over: true });
  node = feed = null;
  setTimeout(() => old.disconnect(), FADE);
}

// Ends the sound of the current worker.
export function stopSound() {
  endNode();
  holds.delete('load');
}

// A hidden page can be frozen before the output is suspended. The machine waits in this case too.
export function closeSound() {
  if (holds.has('closed')) return;
  holdSound('closed', true);
  suspendSoon();
}

function suspendSoon() {
  clearTimeout(closing);
  closing = setTimeout(() => ctx?.suspend().catch(() => {}), SILENCE);
}

export function openSound() {
  clearTimeout(closing);
  holdSound('closed', false);
  ctx?.resume().catch(() => {});
}

/* ---- sound that stops permanently ---- */
// Safari can stop the sound permanently after a call or a locked screen, and may still report it as running.
// The sound output is the clock of the emulator, so the picture also stops until a new AudioContext is created.
export let stuck = false;
let lastTime = -1, stillFor = 0;        // stillFor: number of checks since the time of ctx advanced

export const audible = () => ctx.state === 'running' && !stuck;

setInterval(() => {
  if (!emu.power || !emu.ready || document.hidden || !ctx) {
    stillFor = 0;
    return;
  }
  if (ctx.currentTime === lastTime) {
    if (++stillFor < 2) return;
    stuck = true;
    $('cover').hidden = false;
    return;
  }
  lastTime = ctx.currentTime;
  stillFor = 0;
  if (!stuck) return;
  stuck = false;
  $('cover').hidden = ctx.state === 'running';
}, 700);

export async function renewAudio() {
  await freshAudio(true);
  if (!emu.worker) return;
  const port = connectAudio();
  emu.worker.postMessage({ do: 'port', port, buffer: +$('buffer').value }, [port]);
}

/* ---- playing in the background ---- */
const WAV_HEADER = 44;          // bytes

// Returns the header of a mono WAV file with 8-bit samples.
export function emptyWav() {
  const bytes = new Uint8Array(WAV_HEADER), view = new DataView(bytes.buffer);
  const text = (at, value) => bytes.set(new TextEncoder().encode(value), at);
  text(0, 'RIFF');
  view.setUint32(4, WAV_HEADER - 8, true);
  text(8, 'WAVEfmt ');
  view.setUint32(16, 16, true);         // size of the format chunk
  view.setUint16(20, 1, true);          // PCM
  view.setUint16(22, 1, true);          // channels
  view.setUint32(24, RATE, true);
  view.setUint32(28, RATE, true);       // bytes per second
  view.setUint16(32, 1, true);          // bytes per frame
  view.setUint16(34, 8, true);          // bits per sample
  text(36, 'data');
  return bytes.buffer;
}

// Android keeps a page in the background running for longer if it has a media notification, which needs an audio
// element that plays for more than 5 seconds. The element is silent. It is not used in Safari, where it is not needed
// and can silence the sound over AirPlay.
let silence = null, prepared = false;

function makeSilence() {
  const wav = new Uint8Array(WAV_HEADER + 10 * RATE).fill(128), view = new DataView(wav.buffer);
  wav.set(new Uint8Array(emptyWav()));
  view.setUint32(4, wav.length - 8, true);
  view.setUint32(40, wav.length - WAV_HEADER, true);
  const audio = new Audio(URL.createObjectURL(new Blob([wav], { type: 'audio/wav' })));
  audio.loop = true;
  return audio;
}

export function playBehind(on) {
  if (!on) {
    silence?.pause();
    return;
  }
  if (!prepared) {
    prepared = true;
    if (!navigator.audioSession) silence = makeSilence();
    const session = navigator.mediaSession;
    if (session) {
      session.metadata = new MediaMetadata({ title: 'blueMSX+' });
      session.setActionHandler('play', () => {
        if (asking) return;
        if (emu.state === PAUSED) pause();
        else follow();
      });
      session.setActionHandler('pause', () => { if (!emu.state && !asking) pause(); });
    }
  }
  silence?.play().catch(() => {});
}
