/*****************************************************************************
**
** 8MB flash cartridges with Konami SCC style banks.
** Copyright (C) 2026 Hesoten
** See https://github.com/Hesoten/blueMSX-plus for change history.
**
** This program is free software; you can redistribute it and/or modify
** it under the terms of the GNU General Public License as published by
** the Free Software Foundation; either version 2 of the License, or
** (at your option) any later version.
**
** This program is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
** GNU General Public License for more details.
**
** You should have received a copy of the GNU General Public License
** along with this program; if not, write to the Free Software
** Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
**
******************************************************************************
*/
#include "romMapperSccFlashCart.h"
#include "AmdFlash.h"
#include "AY8910.h"
#include "AudioMixer.h"
#include "DAC.h"
#include "MapperDebugBanks.h"
#include "MediaDb.h"
#include "SlotManager.h"
#include "DeviceManager.h"
#include "IoPort.h"
#include "sramLoader.h"
#include "SCC.h"
#include "Board.h"
#include "SaveState.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define FLASH_SIZE   0x800000
#define FLASH_SECTOR 0x10000
#define SEG_SIZE     0x2000

/* Konami Ultimate Collection control byte at 7FFF; bits 7-6 pick the 2MB block. */
#define KUC_KONAMI     0x20    /* Konami banks instead of Konami SCC */
#define KUC_FLASH_WE   0x10    /* writes also go to the flash */
#define KUC_DAC        0x08    /* 4000-5FFF drives the DAC and no longer switches */
#define KUC_REG_LOCK   0x04    /* 7FFE and 7FFF ignored until reset */
#define KUC_BANK_LOCK  0x02    /* bank and SCC mode registers ignored */

/* The Repro carts send every write to the flash after 7FFF = 50h. */
#define REPRO_TO_FLASH 0x50

/* One address range that selects a bank. pair: the value n selects 2n and 2n+1
** for this 16kB page. A table ends with an entry whose last is 0. */
typedef struct {
    UInt16 first;
    UInt16 last;
    UInt8  page;
    UInt8  pair;
} BankSelect;

static const BankSelect konamiSccSelects[] = {
    { 0x5000, 0x57ff, 0, 0 }, { 0x7000, 0x77ff, 1, 0 },
    { 0x9000, 0x97ff, 2, 0 }, { 0xb000, 0xb7ff, 3, 0 }, { 0, 0, 0, 0 }
};
static const BankSelect konamiSelects[] = {
    { 0x5000, 0x57ff, 0, 0 }, { 0x6000, 0x7fff, 1, 0 },
    { 0x8000, 0x9fff, 2, 0 }, { 0xa000, 0xbfff, 3, 0 }, { 0, 0, 0, 0 }
};
static const BankSelect ascii8Selects[] = {
    { 0x6000, 0x67ff, 0, 0 }, { 0x6800, 0x6fff, 1, 0 },
    { 0x7000, 0x77ff, 2, 0 }, { 0x7800, 0x7fff, 3, 0 }, { 0, 0, 0, 0 }
};
static const BankSelect ascii16Selects[] = {
    { 0x6000, 0x67ff, 0, 1 }, { 0x7000, 0x77ff, 2, 1 }, { 0, 0, 0, 0 }
};

/* A bank scheme: where the banks are selected, and the bits a bank value keeps. */
typedef struct {
    const BankSelect* selects;
    UInt8 valueMask;
} Scheme;

/* Repro V2 picks one with 7FFE; Repro V1 has only the first. */
static const Scheme reproSchemes[4] = {
    { konamiSccSelects, 0xff }, { konamiSelects, 0x7f },
    { ascii8Selects, 0xff },    { ascii16Selects, 0xff }
};
static const Scheme kucSchemes[2] = {
    { konamiSccSelects, 0xff }, { konamiSelects, 0xff }
};

typedef struct {
    int       deviceHandle;
    RomType   kind;
    AmdFlash* flash;
    SCC*      scc;
    AY8910*   psg10;          /* Repro: PSG at ports 10h/11h */
    AY8910*   psgA0;          /* Repro V2: a copy of the machine PSG at ports A0h/A1h */
    DAC*      dac;            /* KUC */
    int       slot;
    int       sslot;
    int       startPage;

    /* What the program wrote. */
    UInt8     latch[4];       /* one bank value per 8kB page at 4000-BFFF */
    UInt8     sccCfg;         /* BFFE/BFFF */
    UInt8     block;          /* Repro: port 13h (2MB) or 33h (1MB) */
    UInt8     scheme;         /* Repro V2: 7FFE, an index into reproSchemes */
    UInt8     toFlash;        /* Repro: 7FFF held 50h */
    UInt8     kucCtl;         /* KUC: 7FFF */
    UInt8     add;            /* KUC: 7FFE, added to every bank value; Repro: 0 */
    UInt8     mix;            /* Repro V2: port 31h */
    UInt8     dacLevel;
    UInt8     touched;        /* pages whose bank the current write selected, one bit each */

    /* Derived from the above by rebuildMap(). */
    int       blockStart;     /* first 8kB flash segment the bank values reach */
    int       blockSegs;      /* and how many */
    int       seg[4];         /* flash segment each page shows */
    UInt16    sccFirst;       /* the SCC answers in sccFirst..sccLast where A8 is 0 */
    UInt16    sccLast;

    MapperBanks banks;
} RomMapperSccFlashCart;

static int hasScc(RomMapperSccFlashCart* rm)
{
    return !(rm->kind == ROM_REPRO2 && rm->scheme != 0);
}

static const Scheme* currentScheme(RomMapperSccFlashCart* rm)
{
    if (rm->kind == ROM_KONAMIUC) {
        return &kucSchemes[(rm->kucCtl & KUC_KONAMI) ? 1 : 0];
    }
    return &reproSchemes[rm->kind == ROM_REPRO2 ? rm->scheme : 0];
}

/* Brings seg[], the block and the SCC window in line with the registers and
** points the slot at the pages. Reads still go through read(), for the SCC and the flash ID. */
static void rebuildMap(RomMapperSccFlashCart* rm)
{
    int page;

    switch (rm->kind) {
    case ROM_REPRO1:
        rm->blockSegs  = 256;
        rm->blockStart = rm->block * 256;
        break;
    case ROM_REPRO2:
        rm->blockSegs  = 128;
        rm->blockStart = rm->block * 128;
        break;
    default:
        rm->blockSegs  = 256;
        rm->blockStart = (rm->kucCtl >> 6) * 256;
        break;
    }

    for (page = 0; page < 4; page++) {
        rm->seg[page] = rm->blockStart + ((rm->latch[page] + rm->add) & (rm->blockSegs - 1));
        slotMapPage(rm->slot, rm->sslot, rm->startPage + page,
                    amdFlashGetPage(rm->flash, (UInt32)rm->seg[page] * SEG_SIZE), 0, 0);
        slotSetBankSegment(rm->slot, rm->sslot, rm->startPage + page, rm->seg[page]);
    }

    /* Empty unless opened below. */
    rm->sccFirst = 0xffff;
    rm->sccLast  = 0;
    if (hasScc(rm) && !(rm->sccCfg & 0x10)) {
        if (rm->sccCfg & 0x20) {
            if (rm->latch[3] & 0x80) {
                rm->sccFirst = 0xb800;
            }
        }
        else if ((rm->latch[2] & 0x3f) == 0x3f) {
            rm->sccFirst = 0x9800;
        }
        if (rm->sccFirst != 0xffff) {
            rm->sccLast = rm->sccFirst + 0x7ff;
        }
    }
}

/* Unlike a plain SCC, address bit 8 must be 0; that also leaves out the mode register. */
static int inScc(RomMapperSccFlashCart* rm, UInt16 addr)
{
    return addr >= rm->sccFirst && addr <= rm->sccLast && !(addr & 0x0100);
}

static UInt32 flashOffset(RomMapperSccFlashCart* rm, UInt16 addr)
{
    return (UInt32)rm->seg[(addr >> 13) - 2] * SEG_SIZE + (addr & (SEG_SIZE - 1));
}

static void setSccCfg(RomMapperSccFlashCart* rm, UInt8 value)
{
    rm->sccCfg = value;
    sccSetMode(rm->scc, (value & 0x20) ? SCC_PLUS : SCC_COMPATIBLE);
}

/* A PSG field of 2 gives the level of the machine PSG (9000/21000 of full scale). */
static int psgGain(int field)
{
    return field * 2048 * 9000 / 21000;
}

/* Port 31h on Repro V2: each field times 0.5 is a gain, SCC in bits 0-2,
** PSG A0h in bits 3-5, PSG 10h in bits 6-7. */
static void setMix(RomMapperSccFlashCart* rm, UInt8 value)
{
    rm->mix = value;
    sccSetOutputGain(rm->scc, (value & 7) * 2048);
    ay8910SetOutputGain(rm->psgA0, psgGain((value >> 3) & 7));
    ay8910SetOutputGain(rm->psg10, psgGain(value >> 6));
}

/* Repro: 7FFF turns flash writing on and off, 7FFE (V2) picks the scheme. */
static void reproControl(RomMapperSccFlashCart* rm, UInt16 addr, UInt8 value)
{
    if (addr == 0x7fff) {
        rm->toFlash = value == REPRO_TO_FLASH;
    }
    else if (addr == 0x7ffe && rm->kind == ROM_REPRO2) {
        rm->scheme = value & 3;
    }
}

/* KUC: 7FFF and 7FFE until they are locked, and the DAC on 4000-5FFF. */
static void kucControl(RomMapperSccFlashCart* rm, UInt16 addr, UInt8 value)
{
    if (!(rm->kucCtl & KUC_REG_LOCK)) {
        if (addr == 0x7ffe) {
            rm->add = value;
            rm->touched = 0x0f;
        }
        else if (addr == 0x7fff) {
            if ((rm->kucCtl ^ value) & 0xc0) {
                rm->touched = 0x0f;
            }
            rm->kucCtl = value;
        }
    }
    if ((rm->kucCtl & KUC_DAC) && addr < 0x6000 && !(addr & 0x0010)) {
        rm->dacLevel = value;
        dacWrite(rm->dac, DAC_CH_MONO, value);
    }
}

static int banksLocked(RomMapperSccFlashCart* rm)
{
    if (rm->kind == ROM_KONAMIUC) {
        return (rm->kucCtl & KUC_BANK_LOCK) != 0;
    }
    return rm->toFlash;
}

static int writesFlash(RomMapperSccFlashCart* rm)
{
    if (rm->kind == ROM_KONAMIUC) {
        return (rm->kucCtl & KUC_FLASH_WE) != 0;
    }
    return rm->toFlash;
}

/* KUC in its Konami scheme with the DAC on: 4000-5FFF keeps its bank. */
static int firstPageFixed(RomMapperSccFlashCart* rm)
{
    return rm->kind == ROM_KONAMIUC && (rm->kucCtl & KUC_KONAMI) && (rm->kucCtl & KUC_DAC);
}

static void selectBank(RomMapperSccFlashCart* rm, UInt16 addr, UInt8 value)
{
    const Scheme* scheme = currentScheme(rm);
    const BankSelect* sel;

    for (sel = scheme->selects; sel->last != 0; sel++) {
        if (addr < sel->first || addr > sel->last) {
            continue;
        }
        if (sel->page == 0 && firstPageFixed(rm)) {
            return;
        }
        if (sel->pair) {
            rm->latch[sel->page]     = (UInt8)(2 * value);
            rm->latch[sel->page + 1] = (UInt8)(2 * value + 1);
            rm->touched |= 3 << sel->page;
        }
        else {
            rm->latch[sel->page] = value & scheme->valueMask;
            rm->touched |= 1 << sel->page;
        }
        return;
    }
}

static UInt8 read(RomMapperSccFlashCart* rm, UInt16 address)
{
    UInt16 addr = address + 0x4000;

    return inScc(rm, addr) ? sccRead(rm->scc, (UInt8)addr)
                           : amdFlashRead(rm->flash, flashOffset(rm, addr));
}

static UInt8 peek(RomMapperSccFlashCart* rm, UInt16 address)
{
    UInt16 addr = address + 0x4000;

    return inScc(rm, addr) ? sccPeek(rm->scc, (UInt8)addr)
                           : amdFlashPeek(rm->flash, flashOffset(rm, addr));
}

/* A write to the SCC reaches nothing else. Otherwise one write can reach the
** control registers, a bank, the SCC mode and the flash; the flash gets the
** address the page had before the write. */
static void write(RomMapperSccFlashCart* rm, UInt16 address, UInt8 value)
{
    UInt16 addr = address + 0x4000;
    UInt32 target;
    int page;

    if (inScc(rm, addr)) {
        sccWrite(rm->scc, (UInt8)addr, value);
        return;
    }
    target = flashOffset(rm, addr);
    rm->touched = 0;

    if (rm->kind == ROM_KONAMIUC) {
        kucControl(rm, addr, value);
    }
    else {
        reproControl(rm, addr, value);
    }
    if (!banksLocked(rm)) {
        selectBank(rm, addr, value);
        if ((addr | 1) == 0xbfff && hasScc(rm)) {
            setSccCfg(rm, value);
        }
    }
    if (writesFlash(rm)) {
        amdFlashWrite(rm->flash, target, value);
    }

    rebuildMap(rm);
    for (page = 0; page < 4; page++) {
        if (rm->touched & (1 << page)) {
            mapperBanksProgramWrote(&rm->banks, page);
        }
    }
}

static void ioWrite(RomMapperSccFlashCart* rm, UInt16 ioPort, UInt8 value)
{
    int page;

    switch (ioPort & 0xff) {
    case 0x10:
        ay8910WriteAddress(rm->psg10, ioPort, value);
        break;
    case 0x11:
        ay8910WriteData(rm->psg10, ioPort, value);
        break;
    case 0xa0:
        ay8910WriteAddress(rm->psgA0, ioPort, value);
        break;
    case 0xa1:
        ay8910WriteData(rm->psgA0, ioPort, value);
        break;
    case 0x31:
        setMix(rm, value);
        break;
    case 0x13:
    case 0x33:
        /* A new block moves every page. */
        rm->block = value & (rm->kind == ROM_REPRO1 ? 3 : 7);
        rebuildMap(rm);
        for (page = 0; page < 4; page++) {
            mapperBanksProgramWrote(&rm->banks, page);
        }
        break;
    }
}

static int getBank(void* ref, int reg)
{
    return ((RomMapperSccFlashCart*)ref)->seg[reg];
}

/* Stores the value the program would write: the KUC adds its offset to it,
** and on Repro V2 bit 7 is not part of the bank (A000-BFFF: the SCC+ enable). */
static void setBank(void* ref, int reg, int segment)
{
    RomMapperSccFlashCart* rm = (RomMapperSccFlashCart*)ref;
    int value = segment - rm->blockStart - rm->add;

    if (rm->kind != ROM_REPRO2) {
        rm->latch[reg] = (UInt8)value;
    }
    else if (rm->scheme == 3) {
        int even = reg & ~1;
        int base = value - (reg & 1);

        rm->latch[even]     = (UInt8)((rm->latch[even]     & 0x80) | (base & 0x7f));
        rm->latch[even + 1] = (UInt8)((rm->latch[even + 1] & 0x80) | ((base + 1) & 0x7f));
    }
    else {
        rm->latch[reg] = (UInt8)((rm->latch[reg] & 0x80) | (value & 0x7f));
    }
    rebuildMap(rm);
}

static const char* neverSelected(void* ref, int segment)
{
    static char why[96];
    RomMapperSccFlashCart* rm = (RomMapperSccFlashCart*)ref;

    if (segment >= rm->blockStart && segment < rm->blockStart + rm->blockSegs) {
        return NULL;
    }
    snprintf(why, sizeof(why), "the banks reach only segments %d-%d until the program "
             "selects another block", rm->blockStart, rm->blockStart + rm->blockSegs - 1);
    return why;
}

static const char* switchBlocked(void* ref, int reg)
{
    RomMapperSccFlashCart* rm = (RomMapperSccFlashCart*)ref;

    if (rm->kind != ROM_KONAMIUC && rm->toFlash) {
        return "7FFF holds 50h, which sends writes to the flash instead of the bank registers";
    }
    if (rm->kind != ROM_KONAMIUC) {
        return NULL;
    }
    if (rm->kucCtl & KUC_BANK_LOCK) {
        return "bit 1 of 7FFF locks the bank registers";
    }
    if (reg == 0 && firstPageFixed(rm)) {
        return "bit 3 of 7FFF makes 4000-5FFF drive the DAC instead of switching";
    }
    return NULL;
}

static const char* switchNote(void* ref, int reg)
{
    static char note[800];
    RomMapperSccFlashCart* rm = (RomMapperSccFlashCart*)ref;
    const char* scc = "";

    if (reg == 2 && inScc(rm, 0x9800)) {
        scc = "9800-9FFF still answers with the SCC registers";
    }
    if (reg == 3 && inScc(rm, 0xb800)) {
        scc = "B800-BFFD still answers with the SCC+ registers";
    }
    if (rm->kind == ROM_KONAMIUC && (rm->kucCtl & KUC_FLASH_WE)) {
        snprintf(note, sizeof(note), "%s%s%s", scc, scc[0] ? "; " : "",
                 mapperBanksFlashNote(&rm->banks, reg, amdFlashPersistFile(rm->flash)));
        return note;
    }
    return scc[0] ? scc : NULL;
}

static const MapperBanksType bankType = {
    4, 1, FLASH_SIZE / SEG_SIZE, 0, getBank, setBank, switchBlocked, switchNote, neverSelected
};

static void reset(RomMapperSccFlashCart* rm)
{
    int page;

    for (page = 0; page < 4; page++) {
        rm->latch[page] = (UInt8)page;
    }
    rm->block   = 0;
    rm->scheme  = 0;
    rm->toFlash = 0;
    rm->kucCtl  = 0;
    rm->add     = 0;
    sccReset(rm->scc);
    setSccCfg(rm, 0);
    if (rm->psg10) {
        ay8910Reset(rm->psg10);
    }
    if (rm->psgA0) {
        ay8910Reset(rm->psgA0);
        setMix(rm, 0x82);
    }
    if (rm->dac) {
        rm->dacLevel = 0x80;
        dacReset(rm->dac);
    }
    /* The KUC leaves a flash command in progress as it was. */
    if (rm->kind != ROM_KONAMIUC) {
        amdFlashReset(rm->flash);
    }
    rebuildMap(rm);
    mapperBanksSync(&rm->banks);
}

/* The tags keep their earlier names so that existing states still load. */
static void saveState(RomMapperSccFlashCart* rm)
{
    SaveState* state = saveStateOpenForWrite("mapperSccFlashCart");
    char tag[16];
    int page;

    for (page = 0; page < 4; page++) {
        sprintf(tag, "bankReg%d", page);
        saveStateSet(state, tag, rm->latch[page]);
    }
    saveStateSet(state, "sccMode",    rm->sccCfg);
    saveStateSet(state, "mainBank",   rm->block);
    saveStateSet(state, "mapperType", rm->scheme);
    saveStateSet(state, "flashWrite", rm->toFlash);
    saveStateSet(state, "mapperReg",  rm->kucCtl);
    saveStateSet(state, "offsetReg",  rm->add);
    saveStateSet(state, "volumeReg",  rm->mix);
    saveStateSet(state, "dacValue",   rm->dacLevel);
    saveStateClose(state);

    sccSaveState(rm->scc);
    if (rm->psg10) {
        ay8910SaveStateWithTag(rm->psg10, "reproPsg10");
    }
    if (rm->psgA0) {
        ay8910SaveStateWithTag(rm->psgA0, "reproPsgA0");
    }
    amdFlashSaveState(rm->flash);
}

static void loadState(RomMapperSccFlashCart* rm)
{
    SaveState* state = saveStateOpenForRead("mapperSccFlashCart");
    char tag[16];
    int page;

    for (page = 0; page < 4; page++) {
        sprintf(tag, "bankReg%d", page);
        rm->latch[page] = (UInt8)saveStateGet(state, tag, page);
    }
    rm->sccCfg   = (UInt8)saveStateGet(state, "sccMode",    0);
    rm->block    = (UInt8)saveStateGet(state, "mainBank",   0) & (rm->kind == ROM_REPRO1 ? 3 : 7);
    rm->scheme   = (UInt8)saveStateGet(state, "mapperType", 0) & 3;
    rm->toFlash  = (UInt8)saveStateGet(state, "flashWrite", 0);
    rm->kucCtl   = (UInt8)saveStateGet(state, "mapperReg",  0);
    rm->add      = rm->kind == ROM_KONAMIUC ? (UInt8)saveStateGet(state, "offsetReg", 0) : 0;
    rm->mix      = (UInt8)saveStateGet(state, "volumeReg",  0x82);
    rm->dacLevel = (UInt8)saveStateGet(state, "dacValue",   0x80);
    saveStateClose(state);

    sccLoadState(rm->scc);
    if (rm->psg10) {
        ay8910LoadStateWithTag(rm->psg10, "reproPsg10");
    }
    if (rm->psgA0) {
        ay8910LoadStateWithTag(rm->psgA0, "reproPsgA0");
        setMix(rm, rm->mix);
    }
    amdFlashLoadState(rm->flash);
    if (rm->dac) {
        dacRestore(rm->dac, DAC_CH_MONO, rm->dacLevel);
    }
    setSccCfg(rm, rm->sccCfg);
    rebuildMap(rm);
    mapperBanksSync(&rm->banks);
}

static void destroy(RomMapperSccFlashCart* rm)
{
    if (rm->psg10) {
        ioPortUnregister(0x10, rm);
        ioPortUnregister(0x11, rm);
        ay8910Destroy(rm->psg10);
    }
    if (rm->kind == ROM_REPRO1) {
        ioPortUnregister(0x13, rm);
    }
    if (rm->kind == ROM_REPRO2) {
        ioPortUnregister(0x31, rm);
        ioPortUnregister(0x33, rm);
        ioPortUnregister(0xa0, rm);
        ioPortUnregister(0xa1, rm);
        ay8910Destroy(rm->psgA0);
    }
    if (rm->dac) {
        dacDestroy(rm->dac);
    }
    amdFlashDestroy(rm->flash);
    sccDestroy(rm->scc);
    slotUnregister(rm->slot, rm->sslot, rm->startPage);
    deviceManagerUnregister(rm->deviceHandle);
    free(rm);
}

static AY8910* createPsg(const char* name)
{
    AY8910* psg;

    mixerSetCreateName(boardGetMixer(), name);
    psg = ay8910Create(boardGetMixer(), AY8910_NONE, PSGTYPE_AY8910, 0, NULL);
    mixerSetCreateName(boardGetMixer(), NULL);
    ay8910SetDebugName(psg, name);
    return psg;
}

int romMapperSccFlashCartCreate(RomType romType, const char* filename, UInt8* romData,
                                int size, int slot, int sslot, int startPage)
{
    DeviceCallbacks callbacks = { destroy, reset, saveState, loadState };
    RomMapperSccFlashCart* rm;

    if (size < 0 || startPage != 2) {
        return 0;
    }
    if (size > FLASH_SIZE) {
        size = FLASH_SIZE;
    }

    rm = calloc(1, sizeof(RomMapperSccFlashCart));
    rm->kind      = romType;
    rm->slot      = slot;
    rm->sslot     = sslot;
    rm->startPage = startPage;

    rm->deviceHandle = deviceManagerRegister(romType, &callbacks, rm);
    slotSetSegmentSize(slot, sslot, SEG_SIZE);
    slotRegister(slot, sslot, startPage, 4, read, peek, write, destroy, rm);

    rm->flash = amdFlashCreate(AMD_TYPE_5, FLASH_SIZE, FLASH_SECTOR, 0, romData, size,
                               sramCreateFilenameWithSuffix(filename, "", ".sram"),
                               AMDFLASH_PERSIST_OVERLAY);
    amdFlashEnableFastCommands(rm->flash);
    slotSetStorage(slot, sslot, amdFlashGetPage(rm->flash, 0), FLASH_SIZE, 0, SLOT_STORAGE_ROM);

    rm->scc = sccCreate(boardGetMixer());
    if (romType == ROM_KONAMIUC) {
        rm->dac = dacCreate(boardGetMixer(), DAC_MONO);
        dacSetEndsBoost(rm->dac, 1);
    }
    else {
        rm->psg10 = createPsg("PSG 10h");
        ioPortRegister(0x10, NULL, ioWrite, rm);
        ioPortRegister(0x11, NULL, ioWrite, rm);
        ioPortRegister(romType == ROM_REPRO1 ? 0x13 : 0x33, NULL, ioWrite, rm);
    }
    if (romType == ROM_REPRO2) {
        /* It answers beside the machine PSG, which keeps playing too. */
        rm->psgA0 = createPsg("PSG A0h");
        ioPortRegister(0x31, NULL, ioWrite, rm);
        ioPortRegister(0xa0, NULL, ioWrite, rm);
        ioPortRegister(0xa1, NULL, ioWrite, rm);
    }

    mapperBanksInit(&rm->banks, &bankType, rm, slot, sslot, startPage);
    reset(rm);
    amdFlashReset(rm->flash);

    return 1;
}
