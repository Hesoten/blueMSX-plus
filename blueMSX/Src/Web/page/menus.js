// The menus of the power button and the themes, and what the buttons of a theme do.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, say, store } from './common.js';
import { emu, send } from './emu.js';
import { Panel, peek } from './rail.js';
import { powerOff } from './power.js';
import { boot } from './boot.js';
import { screen, takeScreenshot } from './picture.js';
import { mixer, showTool } from './toolwindows.js';
import {
  LANGUAGE_TAB, continueLabel, openSettings, pause, setState, severalChips, videoMenu
} from './controls.js';
import { nextTheme, themeMenu, themePageShown } from './themes.js';
import { cartMenu, eject, pickRom, slots, specialMenu } from './slots.js';
import { changeDisk, diskMenu, floppies, pickDisk } from './floppies.js';
import { hardDiskMenu } from './harddisks.js';
import {
  changeTape, chooseTapePosition, exportTape, newTape, pickTape, tape, tapeMenu, tapeReadOnlyChanged
} from './tapes.js';

const click = id => () => $(id).click();
const missing = () => say(T('Web 版では未対応の機能です'));

/* ---- menus ---- */
// Restarts the machine from any state, like the reset button of the Windows version.
function reset() {
  if (!emu.power) return;
  boot();
  say(T('リセットしました'));
}
const resetItem = () => ({
  label: T('リセット'),
  off: !emu.ready,
  act() {
    reset();
    peek(false);
  }
});

export const startMenu = () => [
  { label: T('前回の続きから再開'), act: click('lastRun') },
  { label: T('最初から起動'), act: click('fresh') }
];

export const runMenu = () => [
  {
    label: emu.state ? continueLabel() : T('一時停止'),
    off: !emu.ready,
    act() {
      pause();
      peek(false);
    }
  },
  resetItem(),
  null,
  { label: T('電源を切る'), act: () => powerOff() }
];

const fileMenu = () => [
  { label: T('カートリッジスロット 1'), sub: cartMenu(0) },
  { label: T('カートリッジスロット 2'), sub: cartMenu(1) },
  null,
  { label: T('ディスクドライブ A'), off: !emu.drives, sub: diskMenu(0) },
  { label: T('ディスクドライブ B'), off: emu.drives < 2, sub: diskMenu(1) },
  { label: T('ハードディスク / SD カード'), sub: hardDiskMenu() },
  { label: T('カセットテープ'), off: emu.cassette === false, sub: tapeMenu() },
  null,
  { label: T('クイックロード'), act: click('quickLoad') },
  { label: T('クイックセーブ'), act: click('quickSave') },
  { label: T('ステート…'), act: () => Panel.open('state') },
  null,
  { label: T('スクリーンショット'), act: takeScreenshot }
];

const windowMenu = () => [
  { label: T('フルスクリーン'), off: $('full').hidden, act: click('full') },
  { label: T('テーマ'), sub: themeMenu() }
];

const optionsMenu = () => [
  ...severalChips() ? [{ label: T('ビデオ出力'), sub: videoMenu() }, null] : [],
  ...SETTINGS.map(([label], i) => ({ label: T(label), act: () => openSettings(i) })),
  null,
  { label: T('言語 (Language)…'), act: () => openSettings(LANGUAGE_TAB) }
];

const toggled = (label, id) => ({ label, on: $(id).getAttribute('aria-pressed') === 'true', act: click(id) });
const toolsMenu = () => [
  toggled(T('オーディオビューア'), 'showViewer'),
  toggled(T('詳細ミキサー'), 'showMixer'),
  toggled(T('コントロールデッキ'), 'showDeck'),
  null,
  toggled(T('キーボード'), 'showKeys'),
  toggled(T('パッド'), 'showPads'),
  toggled(T('パフォーマンス'), 'showMeter'),
  null,
  { label: T('マシン…'), act: () => Panel.open('unit') }
];

const helpMenu = () => [{ label: T('使い方とライセンス'), act: click('about') }];

function cassetteMenu() {
  if (emu.cassette !== false) return tapeMenu();
  return [{ label: T('この機種ではカセットテープを使用できません'), off: true, act() {} }];
}

const printerMenu = () => [T('なし'), 'SiMPL / Covox DAC'].map((label, value) => ({
  label,
  on: screen.values.printer === value,
  act: () => send({ do: 'set', name: 'printer', value })
}));

const padMenu = () => [...$('padMode').options].map(({ text, selected, value }) => ({
  label: text,
  on: selected,
  act() {
    $('padMode').value = value;
    store.set('padMode', value);
  }
}));

// The menus by the names that the themes use.
const MENUS = {
  file: fileMenu,
  run: runMenu,
  reset: () => [resetItem()],
  zoom: windowMenu,
  options: optionsMenu,
  tools: toolsMenu,
  help: helpMenu,
  cart1: () => cartMenu(0),
  cart2: () => cartMenu(1),
  special1: () => specialMenu(0),
  special2: () => specialMenu(1),
  diskA: () => diskMenu(0),
  diskB: () => diskMenu(1),
  harddisk: hardDiskMenu,
  cassette: cassetteMenu,
  printer: printerMenu,
  joy1: padMenu
};

const MENU_BAR = [       // T later
  ['ファイル', fileMenu],
  ['実行|menu', runMenu],
  ['ウィンドウ', windowMenu],
  ['オプション', optionsMenu],
  ['ツール', toolsMenu],
  ['ヘルプ', helpMenu]
];
export const theme = new Theme($('frame'), MENU_BAR, (x, y, button) => send({ do: 'point', x, y, button }));
theme.set(null);

/* ---- events of a theme ---- */
// Tab of the settings panel for each settings page of the core (PropPage).
const SETTINGS_TABS = { 0: 2, 1: 0, 2: 1, 4: 0, 5: 3, 6: 3, 8: 3 };
const APPEARANCE_PAGE = 7;

// x, y: position on the picture of the theme.
function openThemeMenu(name, x, y) {
  const menu = MENUS[name];
  if (!menu) {
    missing();
    return;
  }
  const box = theme.skin.getBoundingClientRect(), scale = theme.now ? box.width / theme.now.w : 1;
  Menu.open(menu(), box.left + x * scale, box.top + y * scale);
}

// Opens a file picker. The browser allows this only shortly after a tap, so a menu is opened if it is too late.
function pickOrMenu(pick, menu) {
  if (navigator.userActivation?.isActive ?? true) pick();
  else Menu.open(menu(), innerWidth / 2 - 90, innerHeight / 2);
}

function openSettingsPage(page) {
  if (page === APPEARANCE_PAGE) Panel.open('look');
  else if (page in SETTINGS_TABS) openSettings(SETTINGS_TABS[page]);
  else missing();
}

// The events by name. The arguments are the two values of the event.
const EVENTS = {
  openCart: i => pickOrMenu(() => pickRom(i), () => cartMenu(i)),
  openDisk: drive => pickOrMenu(() => pickDisk(drive), () => diskMenu(drive)),
  openTape: () => pickOrMenu(pickTape, tapeMenu),
  newTape,
  saveTape: () => { if (tape) exportTape(); },
  ejectTape: () => { if (tape) changeTape(null); },
  tapePosition: chooseTapePosition,
  tapeReadOnly: on => tapeReadOnlyChanged(!!on),
  ejectCart: i => { if (slots[i].cart || slots[i].rom) eject(i); },
  ejectDisk: drive => { if (floppies[drive]) changeDisk(drive, null); },
  settings: openSettingsPage,
  themePage: themePageShown,
  nextTheme,
  mixer: () => showTool(mixer, !mixer.on),
  machines: () => Panel.open('unit'),
  help: click('about'),
  fullscreen() {
    if ($('full').hidden) say(T('この環境ではフルスクリーン表示を使用できません'));
    else $('full').click();
  },
  screenshot: takeScreenshot,
  state: setState,
  start: () => boot(),
  language: () => openSettings(LANGUAGE_TAB),
  missing,
  states: () => Panel.open('state'),
  quickSave: click('quickSave'),
  quickLoad: click('quickLoad')
};

export function onTheme(event, a, b) {
  if (event.startsWith('menu.')) openThemeMenu(event.slice(5), a, b);
  else if (event in EVENTS) EVENTS[event](a, b);
}
