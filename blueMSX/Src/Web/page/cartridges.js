// The special cartridges, which need no file from the user except a ROM for some of them.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause

// Returns [name, label, size] for each size of a cartridge.
const sizes = (label, list) => list.map(([size, name]) => [name, label, size]);

// Groups of cartridges as [label, cartridges] and single cartridges as [label, name], in the order of the menu of the
// Windows version. name is the name in the core (CARTNAME_*). Game Reader, Nowind, SM-X WiFi and NMS1210 are omitted,
// because they use devices outside the machine.
export const CARTS = [         // T later
  ['音源カートリッジ', [
    ['Joyrex PSG', 'Joyrex PSG'],
    ['SCC Cartridge', 'SCC'],
    ['SCC-I Cartridge', 'SCC-I'],
    ['FM-PAC Cartridge', 'FM-PAC'],
    ['MSX-AUDIO', 'MSX-AUDIO'],
    ['MoonSound', 'MoonSound'],
    ['SFG-01', 'SFG-01'],
    ['SFG-05', 'SFG-05'],
    ['Makoto', 'Makoto'],
    ['Y8960 Cartridge', 'Y8960']]],
  ['VDP カートリッジ', [
    ['GFX9000', 'GFX9000'],
    ['Video9000', 'Video9000'],
    ['V9968Cartridge', 'V9968']]],
  ['IDE カートリッジ', [
    ['Sunrise IDE', 'Sunrise IDE'],
    ['Beer IDE', 'Beer IDE'],
    ['GIDE', 'GIDE']]],
  ['SCSI カートリッジ', [
    ...sizes('MEGA-SCSI', [
      ['128 KB', '128kB MEGA-SCSI'], ['256 KB', '256kB MEGA-SCSI'], ['512 KB', '512kB MEGA-SCSI'],
      ['1 MB', '1MB MEGA-SCSI']]),
    ...sizes('WAVE-SCSI', [
      ['128 KB', '128kB WAVE-SCSI'], ['256 KB', '256kB WAVE-SCSI'], ['512 KB', '512kB WAVE-SCSI'],
      ['1 MB', '1MB WAVE-SCSI']]),
    ['Gouda SCSI', 'Gouda SCSI']]],
  ['Rookie Drive NX', 'RookieDriveNX'],
  ['PAC カートリッジ', 'PAC Cartridge'],
  ['Sony HBI-55 カートリッジ', 'Sony HBI-55'],
  ['外部RAM カートリッジ', sizes('外部RAM', [
    ['16 KB', '16kB External RAM'], ['32 KB', '32kB External RAM'], ['48 KB', '48kB External RAM'],
    ['64 KB', '64kB External RAM'], ['512 KB', '512kB External RAM'], ['1 MB', '1MB External RAM'],
    ['2 MB', '2MB External RAM'], ['4 MB', '4MB External RAM']])],
  ['メガRAM カートリッジ', sizes('メガRAM', [
    ['128 KB', '128kB MegaRAM'], ['256 KB', '256kB MegaRAM'], ['512 KB', '512kB MegaRAM'],
    ['768 KB', '768kB MegaRAM'], ['2 MB', '2MB MegaRAM']])],
  ['似非RAM カートリッジ', sizes('似非RAM', [
    ['128 KB', '128kB Ese-RAM'], ['256 KB', '256kB Ese-RAM'], ['512 KB', '512kB Ese-RAM'], ['1 MB', '1MB Ese-RAM']])],
  ['似非SCC カートリッジ', sizes('似非SCC', [
    ['128 KB', '128kB Ese-SCC'], ['256 KB', '256kB Ese-SCC'], ['512 KB', '512kB Ese-SCC']])],
  ['MegaFlashROM', [
    ['MegaFlashRomScc', 'MegaFlashROM SCC'],
    ['MegaFlashRomSccPlus', 'MegaFlashROM SCC+'],
    ['MegaFlashRomSccPlusSD', 'MegaFlashROM SCC+ SD']]],
  ['Flash カートリッジ', [
    ['ASCII16X', 'ASCII16-X'],
    ['Yamanooto', 'Yamanooto'],
    ['FlashRomScc', 'Flash-ROM SCC']]]
];

export const cartText = ([, label, size]) => T(label) + (size ? ' ' + size : '');

// A save state may have a cartridge that is not in the list, for example "The Snatcher Cartridge".
export function cartLabel(name) {
  const all = CARTS.flatMap(([label, carts]) => Array.isArray(carts) ? carts : [[carts, label]]);
  const cart = all.find(([other]) => other === name);
  return cart ? cartText(cart) : name.replace(/ Cartridge$/, '');
}

// [ROM file, whether the cartridge does not work without it] of the cartridges that use one.
export const CART_ROMS = {
  'Sunrise IDE': ['SUNRISEIDE.rom', true],
  'Beer IDE': ['beeride.rom', true],
  'Gouda SCSI': ['novaxis.rom', true],
  'MegaFlashRomSccPlusSD': ['mfrsd.rom', true],
  'RookieDriveNX': ['RDFIRMWA.ROM', true],
  'FM-PAC Cartridge': ['FMPAC.rom', false],
  'MoonSound': ['MOONSOUND.rom', true],
  'SFG-01': ['SFG-01.rom', false],
  'SFG-05': ['SFG-05.rom', false],
  'Makoto': ['ym2608_rhythm.rom', false]
};

// Number of hard disks or SD cards that a cartridge can hold.
export function cartUnits(name) {
  if (/SCSI$|^Sunrise|SD$/.test(name)) return 2;
  return /IDE$|^Rookie/.test(name) ? 1 : 0;
}

// Groups of the ROM types, by the number that the worker sends.
export const TYPE_GROUPS = [   // T later
  '', '標準', '一般的なマッパー', '特定のソフト用', '複数ゲーム', 'フラッシュ', 'メモリ', '音源', 'ディスク',
  'ネットワーク', '漢字・辞書', 'その他', 'MSX 以外'
];
