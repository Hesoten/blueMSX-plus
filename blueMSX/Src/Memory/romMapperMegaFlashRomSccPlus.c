/*****************************************************************************
**
** MegaFlashROM SCC+ cartridge (1 MB flash + SCC-I + PSG).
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
/* The flash is kept in the order the CPU sees it. The board wires CPU A12
** to the flash's lowest address line, which only changes the command
** addresses, and those decode the same either way. */

#include "romMapperMegaFlashRomSccPlus.h"
#include "AmdFlash.h"
#include "MediaDb.h"
#include "SlotManager.h"
#include "DeviceManager.h"
#include "DebugDeviceManager.h"
#include "IoPort.h"
#include "sramLoader.h"
#include "AY8910.h"
#include "SCC.h"
#include "Board.h"
#include "SaveState.h"
#include "MapperDebugBanks.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FLASH_SIZE     0x100000
#define SEG_SIZE       0x2000
#define SEGS           (FLASH_SIZE / SEG_SIZE)
#define SUBSLOT_SEGS   32          /* each subslot starts 256 kB further into the flash */
#define NO_FLASH       (-1)

/* Control byte at 7FFE/7FFF. Bits 7-5 pick the bank scheme. */
#define CTL_SCHEME     0xe0
#define CTL_SUBSLOTS   0x10        /* FFFF is a subslot register */
#define CTL_FIX_FIRST  0x08        /* Konami: 4000-5FFF does not switch */
#define CTL_LOCK       0x04        /* the control byte is locked until reset */
#define CTL_BANK_LOCK  0x02        /* the bank registers are locked */
#define CTL_NARROW     0x01        /* Konami SCC keeps 6 bits of a bank value, Konami 5 */

enum { KONAMI_SCC, KONAMI, LINEAR64, ASCII8, ASCII16 };

/* One address range that selects a bank. pair: the value n selects 2n and 2n+1
** for this 16 kB page. A table ends with an entry whose last is 0. */
typedef struct {
    UInt16 first;
    UInt16 last;
    UInt8  reg;
    UInt8  pair;
} BankSelect;

static const BankSelect konamiSccSelects[] = {
    { 0x5000, 0x57FF, 0, 0 }, { 0x7000, 0x77FF, 1, 0 },
    { 0x9000, 0x97FF, 2, 0 }, { 0xB000, 0xB7FF, 3, 0 }, { 0, 0, 0, 0 }
};
static const BankSelect konamiSelects[] = {
    { 0x5000, 0x57FF, 0, 0 }, { 0x6000, 0x7FFF, 1, 0 },
    { 0x8000, 0x9FFF, 2, 0 }, { 0xA000, 0xBFFF, 3, 0 }, { 0, 0, 0, 0 }
};
/* The 64 kB scheme's four 16 kB banks are written from 4000-BFFF in 8 kB steps. */
static const BankSelect linear64Selects[] = {
    { 0x4000, 0x5FFF, 0, 0 }, { 0x6000, 0x7FFF, 1, 0 },
    { 0x8000, 0x9FFF, 2, 0 }, { 0xA000, 0xBFFF, 3, 0 }, { 0, 0, 0, 0 }
};
static const BankSelect ascii8Selects[] = {
    { 0x6000, 0x67FF, 0, 0 }, { 0x6800, 0x6FFF, 1, 0 },
    { 0x7000, 0x77FF, 2, 0 }, { 0x7800, 0x7FFF, 3, 0 }, { 0, 0, 0, 0 }
};
static const BankSelect ascii16Selects[] = {
    { 0x6000, 0x67FF, 0, 1 }, { 0x7000, 0x77FF, 2, 1 }, { 0, 0, 0, 0 }
};

static const BankSelect* const schemeSelects[] = {
    konamiSccSelects, konamiSelects, linear64Selects, ascii8Selects, ascii16Selects
};

/* Scheme from control bits 7-5: Konami SCC, Konami, then 64 kB / ASCII8 / ASCII16 for bits 7-6. */
static const UInt8 schemeOfCtl[8] = {
    KONAMI_SCC, KONAMI, LINEAR64, LINEAR64, ASCII8, ASCII8, ASCII16, ASCII16
};

typedef struct {
    int deviceHandle;
    int debugHandle;
    int slot;
    int sslot;

    AmdFlash* flash;
    SCC*      scc;
    AY8910*   psg;

    /* What the program wrote. */
    UInt8 ctl;                  /* 7FFE/7FFF */
    UInt8 add;                  /* offset added to every bank value */
    UInt8 sub;                  /* FFFF, two bits per 16 kB page */
    UInt8 sccCfg;               /* BFFE/BFFF */
    UInt8 bank[4][4];           /* [subslot][register] */
    UInt8 konamiLatch[4];       /* raw values at the Konami bank addresses, for the SCC */
    UInt8 touched;              /* registers the current write selected, one bit each */

    /* Derived from the above by rebuildMap(). */
    int    seg[8];              /* flash segment of each 8 kB CPU page, or NO_FLASH */
    UInt16 sccFirst;            /* the SCC answers in sccFirst..sccLast */
    UInt16 sccLast;

    MapperBanks banks;
} RomMapperMfrSccPlus;

static int currentScheme(RomMapperMfrSccPlus* rm)
{
    return schemeOfCtl[rm->ctl >> 5];
}

static int isKonami(RomMapperMfrSccPlus* rm)
{
    return currentScheme(rm) == KONAMI_SCC || currentScheme(rm) == KONAMI;
}

static int subslotAt(RomMapperMfrSccPlus* rm, UInt16 addr)
{
    if (!(rm->ctl & CTL_SUBSLOTS)) {
        return 0;
    }
    return (rm->sub >> ((addr >> 14) * 2)) & 3;
}

/* Only in the Konami schemes; the mode byte picks SCC (9800) or SCC+ (B800). */
static void rebuildSccWindow(RomMapperMfrSccPlus* rm)
{
    int open = 0;

    if (isKonami(rm)) {
        open = (rm->sccCfg & 0x20) ? (rm->konamiLatch[3] & 0x80) != 0
                                   : (rm->konamiLatch[2] & 0x3F) == 0x3F;
    }
    rm->sccFirst = !open ? 0xFFFF : (rm->sccCfg & 0x20) ? 0xB800 : 0x9800;
    rm->sccLast  = !open ? 0x0000 : rm->sccFirst + 0x7FF;
}

/* Brings seg[] and the SCC window in line with the registers and tells the slot. */
static void rebuildMap(RomMapperMfrSccPlus* rm)
{
    int page;

    for (page = 0; page < 8; page++) {
        int s = subslotAt(rm, (UInt16)(page * SEG_SIZE));
        int seg;

        if (currentScheme(rm) == LINEAR64) {
            seg = (rm->bank[s][page >> 1] + rm->add) * 2 + (page & 1);
        }
        else if (page >= 2 && page < 6) {
            seg = rm->bank[s][page - 2] + rm->add;
        }
        else {
            rm->seg[page] = NO_FLASH;
            slotSetBankSegment(rm->slot, rm->sslot, page, NO_FLASH);
            continue;
        }
        rm->seg[page] = (s * SUBSLOT_SEGS + seg) & (SEGS - 1);
        slotSetBankSegment(rm->slot, rm->sslot, page, rm->seg[page]);
    }
    rebuildSccWindow(rm);
}

static int inScc(RomMapperMfrSccPlus* rm, UInt16 addr)
{
    return addr >= rm->sccFirst && addr <= rm->sccLast;
}

static UInt32 flashAt(int seg, UInt16 addr)
{
    return (UInt32)seg * SEG_SIZE + (addr & (SEG_SIZE - 1));
}

static int isSubslotReg(RomMapperMfrSccPlus* rm, UInt16 addr)
{
    return (rm->ctl & CTL_SUBSLOTS) && addr == 0xFFFF;
}

static UInt8 read(RomMapperMfrSccPlus* rm, UInt16 addr)
{
    int seg = rm->seg[addr >> 13];

    if (inScc(rm, addr)) {
        return sccRead(rm->scc, (UInt8)addr);
    }
    if (isSubslotReg(rm, addr)) {
        return ~rm->sub;
    }
    return seg == NO_FLASH ? 0xFF : amdFlashRead(rm->flash, flashAt(seg, addr));
}

static UInt8 peek(RomMapperMfrSccPlus* rm, UInt16 addr)
{
    int seg = rm->seg[addr >> 13];

    if (inScc(rm, addr)) {
        return sccPeek(rm->scc, (UInt8)addr);
    }
    if (isSubslotReg(rm, addr)) {
        return ~rm->sub;
    }
    return seg == NO_FLASH ? 0xFF : amdFlashPeek(rm->flash, flashAt(seg, addr));
}

/* Stores a bank value for the subslot the address is in. In Konami SCC a value
** with bit 7 at 5000-57FF sets the offset instead. */
static void selectBank(RomMapperMfrSccPlus* rm, UInt16 addr, UInt8 value)
{
    int sch = currentScheme(rm);
    const BankSelect* sel;
    UInt8* bank = rm->bank[subslotAt(rm, addr)];

    for (sel = schemeSelects[sch]; sel->last != 0; sel++) {
        if (addr >= sel->first && addr <= sel->last) {
            break;
        }
    }
    if (sel->last == 0) {
        return;
    }

    switch (sch) {
    case KONAMI_SCC:
        rm->konamiLatch[sel->reg] = value;
        if (sel->reg == 0 && (value & 0x80)) {
            rm->add = value & 0x7F;
            rm->touched = 0x0F;
            return;
        }
        bank[sel->reg] = value & ((rm->ctl & CTL_NARROW) ? 0x3F : 0x7F);
        break;
    case KONAMI:
        if (sel->reg == 0 && (rm->ctl & CTL_FIX_FIRST)) {
            return;
        }
        rm->konamiLatch[sel->reg] = value;
        bank[sel->reg] = value & ((rm->ctl & CTL_NARROW) ? 0x1F : 0x7F);
        break;
    case LINEAR64:
        /* 16 kB bank 1 shows at 4000-7FFF, bank 2 at 8000-BFFF: two registers each. */
        bank[sel->reg] = value;
        rm->touched |= sel->reg == 1 ? 0x03 : sel->reg == 2 ? 0x0C : 0;
        return;
    default:
        if (sel->pair) {
            bank[sel->reg]     = (UInt8)(2 * value);
            bank[sel->reg + 1] = (UInt8)(2 * value + 1);
            rm->touched |= 2 << sel->reg;
        }
        else {
            bank[sel->reg] = value;
        }
        break;
    }
    rm->touched |= 1 << sel->reg;
}

/* One write can reach the subslot and control bytes, the SCC mode, a bank and
** the flash. The flash gets the address the page had before the write; a write
** to the SCC registers reaches nothing else. */
static void write(RomMapperMfrSccPlus* rm, UInt16 addr, UInt8 value)
{
    int seg = rm->seg[addr >> 13];
    int reg;

    rm->touched = 0;
    if (isSubslotReg(rm, addr)) {
        rm->sub = value;
        rm->touched = 0x0F;
    }
    if ((addr | 1) == 0x7FFF && !(rm->ctl & CTL_LOCK)) {
        rm->ctl = value;
        rm->touched = 0x0F;
    }
    if ((addr | 1) == 0xBFFF && isKonami(rm)) {
        rm->sccCfg = value;
        sccSetMode(rm->scc, (value & 0x20) ? SCC_PLUS : SCC_COMPATIBLE);
    }
    rebuildSccWindow(rm);

    /* With mode bit 4 the SCC pages take writes as memory, so they go on
    ** to the banks and the flash. */
    if (inScc(rm, addr) && !(rm->sccCfg & 0x10)) {
        sccWrite(rm->scc, (UInt8)addr, value);
    }
    else {
        if (seg != NO_FLASH) {
            amdFlashWrite(rm->flash, flashAt(seg, addr), value);
        }
        if (!(rm->ctl & CTL_BANK_LOCK)) {
            selectBank(rm, addr, value);
        }
    }

    rebuildMap(rm);
    for (reg = 0; reg < 4; reg++) {
        if (rm->touched & (1 << reg)) {
            mapperBanksProgramWrote(&rm->banks, reg);
        }
    }
}

static void ioWrite(RomMapperMfrSccPlus* rm, UInt16 port, UInt8 value)
{
    if (port & 1) {
        ay8910WriteData(rm->psg, port, value);
    }
    else {
        ay8910WriteAddress(rm->psg, port, value);
    }
}

static int getBank(void* ref, int reg)
{
    return ((RomMapperMfrSccPlus*)ref)->seg[reg + 2];
}

/* Stores the value the program would write: the offset and subslot are added to it. */
static void setBank(void* ref, int reg, int segment)
{
    RomMapperMfrSccPlus* rm = (RomMapperMfrSccPlus*)ref;
    int s = subslotAt(rm, (UInt16)(0x4000 + reg * SEG_SIZE));
    int value = (segment - SUBSLOT_SEGS * s - rm->add) & 0x7F;

    if (currentScheme(rm) == ASCII16) {
        int even = reg & ~1;
        int base = value - (reg & 1);

        rm->bank[s][even]     = (UInt8)base;
        rm->bank[s][even + 1] = (UInt8)(base + 1);
    }
    else {
        rm->bank[s][reg] = (UInt8)value;
    }
    rebuildMap(rm);
}

static const char* switchBlocked(void* ref, int reg)
{
    RomMapperMfrSccPlus* rm = (RomMapperMfrSccPlus*)ref;

    if (currentScheme(rm) == LINEAR64) {
        return "the 64K mode switches 16 kB banks over 0000-FFFF";
    }
    if (rm->ctl & CTL_BANK_LOCK) {
        return "bit 1 of 7FFE locks the bank registers";
    }
    if (reg == 0 && currentScheme(rm) == KONAMI && (rm->ctl & CTL_FIX_FIRST)) {
        return "bit 3 of 7FFE fixes 4000-5FFF in the Konami mode";
    }
    if (amdFlashCmdInProgress(rm->flash)) {
        return "the program is in the middle of a flash command";
    }
    return NULL;
}

/* In the Konami schemes bit 0 of 7FFE narrows the bank values the program can write. */
static const char* neverSelected(void* ref, int segment)
{
    static char why[96];
    RomMapperMfrSccPlus* rm = (RomMapperMfrSccPlus*)ref;
    int limit;
    int reg;

    if (!(rm->ctl & CTL_NARROW) || !isKonami(rm)) {
        return NULL;
    }
    limit = currentScheme(rm) == KONAMI ? 0x1F : 0x3F;
    for (reg = 0; reg < 4; reg++) {
        int s = subslotAt(rm, (UInt16)(0x4000 + reg * SEG_SIZE));

        if (((segment - SUBSLOT_SEGS * s - rm->add) & 0x7F) <= limit) {
            return NULL;
        }
    }
    snprintf(why, sizeof(why), "bit 0 of 7FFE limits the bank registers to %d segments "
             "past the offset", limit + 1);
    return why;
}

/* Every write outside the SCC registers to a page the flash shows in also reaches the flash. */
static const char* switchNote(void* ref, int reg)
{
    static char note[800];
    RomMapperMfrSccPlus* rm = (RomMapperMfrSccPlus*)ref;
    const char* scc = "";

    if (reg == 2 && inScc(rm, 0x9800)) {
        scc = "9800-9FFF still answers with the SCC registers; ";
    }
    if (reg == 3 && inScc(rm, 0xB800)) {
        scc = "B800-BFFF still answers with the SCC+ registers; ";
    }
    snprintf(note, sizeof(note), "%s%s", scc,
             mapperBanksFlashNote(&rm->banks, reg, amdFlashPersistFile(rm->flash)));
    return note;
}

static const MapperBanksType bankType = {
    4, 1, SEGS, 0, getBank, setBank, switchBlocked, switchNote, neverSelected
};

static void reset(RomMapperMfrSccPlus* rm)
{
    int s;
    int reg;

    rm->ctl    = 0;
    rm->add    = 0;
    rm->sub    = 0;
    rm->sccCfg = 0;
    for (reg = 0; reg < 4; reg++) {
        for (s = 0; s < 4; s++) {
            rm->bank[s][reg] = (UInt8)reg;
        }
        rm->konamiLatch[reg] = (UInt8)reg;
    }
    sccReset(rm->scc);
    sccSetMode(rm->scc, SCC_COMPATIBLE);
    ay8910Reset(rm->psg);
    amdFlashReset(rm->flash);
    rebuildMap(rm);
    mapperBanksSync(&rm->banks);
}

/* The tags keep their earlier names so that existing states still load. */
static void saveState(RomMapperMfrSccPlus* rm)
{
    SaveState* state = saveStateOpenForWrite("mfrSccPlusMapper");

    saveStateSet(state, "configReg",  rm->ctl);
    saveStateSet(state, "offsetReg",  rm->add);
    saveStateSet(state, "subslotReg", rm->sub);
    saveStateSet(state, "sccMode",    rm->sccCfg);
    saveStateSetBuffer(state, "sccBanks", rm->konamiLatch, sizeof(rm->konamiLatch));
    saveStateSetBuffer(state, "bankRegs", rm->bank, sizeof(rm->bank));
    saveStateClose(state);

    sccSaveState(rm->scc);
    ay8910SaveStateWithTag(rm->psg, "mfrSccPlusPsg");
    amdFlashSaveState(rm->flash);
}

/* A state saved while this cartridge ran on the plain MegaFlashROM SCC mapper.
** Its SCC, PSG and flash sections are opened too, which keeps the count of
** each section name in step for the devices loaded after it. */
static void loadMegaFlashRomSccState(RomMapperMfrSccPlus* rm)
{
    SaveState* state = saveStateOpenForRead("mapperMegaFlashRomScc");
    char tag[16];
    int reg;

    reset(rm);
    for (reg = 0; reg < 4; reg++) {
        sprintf(tag, "romMapper%d", reg);
        rm->bank[0][reg] = (UInt8)(saveStateGet(state, tag, reg) & 0x7F);
        rm->konamiLatch[reg] = rm->bank[0][reg];
    }
    if (saveStateGet(state, "sccEnable", 0)) {
        rm->konamiLatch[2] = 0x3F;
    }
    saveStateClose(state);

    sccLoadState(rm->scc);
    sccSetMode(rm->scc, SCC_COMPATIBLE);
    ay8910LoadState(rm->psg);
    amdFlashLoadState(rm->flash);
}

static void loadState(RomMapperMfrSccPlus* rm)
{
    SaveState* state = saveStateOpenForRead("mfrSccPlusMapper");
    UInt32 ctl = saveStateGet(state, "configReg", 0xFFFFFFFF);

    if (ctl > 0xFF) {
        saveStateClose(state);
        loadMegaFlashRomSccState(rm);
    }
    else {
        rm->ctl    = (UInt8)ctl;
        rm->add    = (UInt8)saveStateGet(state, "offsetReg",  0);
        rm->sub    = (UInt8)saveStateGet(state, "subslotReg", 0);
        rm->sccCfg = (UInt8)saveStateGet(state, "sccMode",    0);
        saveStateGetBuffer(state, "sccBanks", rm->konamiLatch, sizeof(rm->konamiLatch));
        saveStateGetBuffer(state, "bankRegs", rm->bank, sizeof(rm->bank));
        saveStateClose(state);

        sccLoadState(rm->scc);
        sccSetMode(rm->scc, (rm->sccCfg & 0x20) ? SCC_PLUS : SCC_COMPATIBLE);
        ay8910LoadStateWithTag(rm->psg, "mfrSccPlusPsg");
        amdFlashLoadState(rm->flash);
    }
    rebuildMap(rm);
    mapperBanksSync(&rm->banks);
}

static void destroy(RomMapperMfrSccPlus* rm)
{
    amdFlashDestroy(rm->flash);
    slotUnregister(rm->slot, rm->sslot, 0);
    deviceManagerUnregister(rm->deviceHandle);
    debugDeviceUnregister(rm->debugHandle);
    ioPortUnregister(0x10, rm);
    ioPortUnregister(0x11, rm);
    ay8910Destroy(rm->psg);
    sccDestroy(rm->scc);
    free(rm);
}

static void getDebugInfo(RomMapperMfrSccPlus* rm, DbgDevice* dbgDevice)
{
    DbgIoPorts* ioPorts = dbgDeviceAddIoPorts(dbgDevice, "MFR SCC+ PSG", 2);

    dbgIoPortsAddPort(ioPorts, 0, 0x10, DBG_IO_WRITE, 0xff);
    dbgIoPortsAddPort(ioPorts, 1, 0x11, DBG_IO_WRITE, 0xff);
}

int romMapperMegaFlashRomSccPlusCreate(const char* filename, UInt8* romData,
                                       int size, int slot, int sslot)
{
    DeviceCallbacks callbacks    = { destroy, reset, saveState, loadState };
    DebugCallbacks  dbgCallbacks = { getDebugInfo, NULL, NULL, NULL };
    RomMapperMfrSccPlus* rm = calloc(1, sizeof(RomMapperMfrSccPlus));

    rm->slot  = slot;
    rm->sslot = sslot;

    rm->deviceHandle = deviceManagerRegister(ROM_MEGAFLSHSCCPLUS, &callbacks, rm);
    rm->debugHandle  = debugDeviceRegister(DBGTYPE_AUDIO, "MFR SCC+ PSG", &dbgCallbacks, rm);

    /* The cartridge decodes the whole 64 kB (the 64K mode and FFFF). */
    slotRegister(slot, sslot, 0, 8, read, peek, write, destroy, rm);

    rm->scc = sccCreate(boardGetMixer());
    rm->psg = ay8910Create(boardGetMixer(), AY8910_NONE, PSGTYPE_AY8910, 0, NULL);

    rm->flash = amdFlashCreate(AMD_TYPE_4, FLASH_SIZE, 0x10000, 0, romData, size,
                               sramCreateFilenameWithSuffix(filename, "", ".sram"),
                               AMDFLASH_PERSIST_FULL);

    slotSetSegmentSize(slot, sslot, SEG_SIZE);
    slotSetStorage(slot, sslot, amdFlashGetPage(rm->flash, 0), FLASH_SIZE, 0, SLOT_STORAGE_ROM);
    mapperBanksInit(&rm->banks, &bankType, rm, slot, sslot, 2);

    ioPortRegister(0x10, NULL, ioWrite, rm);
    ioPortRegister(0x11, NULL, ioWrite, rm);

    reset(rm);

    return 1;
}
