// The performance meter, the speed measurement and the report that can be copied.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, say } from './common.js';
import { RUNNING, emu, send } from './emu.js';
import { toggle } from './rail.js';
import { ctx, via } from './sound.js';
import { contents, slots } from './slots.js';

let stats = null;               // latest figures from the worker
let fastest = null;             // result of the speed measurement, as a multiple of the speed of the MSX
let shortest = Infinity;        // least queued sound in ms since the start
let measuring = false;

const ms = value => value.toFixed(0) + ' ms';
const percent = share => (share * 100).toFixed(0);
const inMs = seconds => ((seconds || 0) * 1000).toFixed(1);

// Returns the delay of the sound as text. Some browsers do not report the latency of the output.
function delayText() {
  const total = +$('buffer').value + (ctx.baseLatency || 0) * 1000 + (ctx.outputLatency || 0) * 1000;
  return ctx.outputLatency > 0 ? ms(total) : T('{0} 以上', ms(total));
}

export function showFastest() {
  if (measuring) $('mMax').textContent = T('計測中…');
  else $('mMax').textContent = fastest ? T('実機の {0} 倍', fastest.toFixed(1)) : T('未計測');
}

export function showStats() {
  if (!stats || $('meter').hidden) return;
  $('mSpeed').textContent = percent(stats.speed) + ' %';
  $('mFps').textContent = stats.fps.toFixed(1) + ' fps';
  $('mLoad').textContent = percent(stats.load) + ' %';
  $('mTools').textContent = percent(stats.tools) + ' %';
  $('mGaps').textContent = T('{0} 回', stats.gaps);
  $('mQueue').textContent = ms(stats.queued);
  $('mDelay').textContent = delayText();
}

export function gotStats(now) {
  stats = now;
  shortest = Math.min(shortest, stats.queued);
  showStats();
}

export const clearStats = () => { stats = null; };
export const clearShortest = () => { shortest = Infinity; };

export function resetStats() {
  stats = null;
  fastest = null;
  measuring = false;
  $('measure').disabled = false;
  clearShortest();
  showFastest();
}

export function gotMeasurement(speed) {
  measuring = false;
  fastest = speed;
  showFastest();
  $('measure').disabled = false;
}

function reportText() {
  return [
    T('マシン構成: {0} / {1}', $('machine').selectedOptions[0].text, slots.map(contents).join(' / ')),
    T('速度: {0} % / フレームレート: {1} fps / 処理負荷: {2} % / ビューアとミキサー: {3} % / 最大処理時間: {4} ms',
      percent(stats.speed), stats.fps.toFixed(1), percent(stats.load), percent(stats.tools), stats.longest.toFixed(1)),
    T('最高速度: {0}', fastest ? T('{0} 倍', fastest.toFixed(1)) : T('未計測')),
    T('バッファ: {0} ms / 最小残量: {1} / 音切れ: {2} 回', $('buffer').value, ms(shortest), stats.gaps),
    T('音声の遅延（推定）: {0}（base {1}, output {2}）', delayText(), inMs(ctx.baseLatency), inMs(ctx.outputLatency)),
    T('音声出力: {0}, {1} Hz', via, ctx.sampleRate),
    navigator.userAgent
  ].join('\n');
}

$('measure').onclick = () => {
  if (!emu.worker || !stats) return;
  if (emu.state !== RUNNING) {
    say(T('一時停止中は計測できません'));
    return;
  }
  measuring = true;
  $('measure').disabled = true;
  showFastest();
  send({ do: 'measure' });
};

$('copy').onclick = async () => {
  if (!stats) return;
  const text = reportText();
  $('report').value = text;
  $('report').hidden = false;
  try {
    await navigator.clipboard.writeText(text);
    say(T('コピーしました'));
  } catch {
    $('report').select();
    say(T('下のテキストを選択してコピーしてください'));
  }
};

toggle('showMeter', 'meter', showStats);
