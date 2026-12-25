/*****************************************************************************
**
** Memory and VRAM access by slot and segment.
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
#include "ControlMemory.h"
#include "ControlAddress.h"
#include "Debugger.h"
#include "ControlVram.h"
#include "ControlClient.h"
#include "ControlProtocol.h"
#include "DebugDeviceManager.h"
#include "SlotManager.h"
#include "VDP.h"
#include <string.h>

#define CTRL_MEM_MAX 0x10000

/* For a check made before the machine is stopped, when the screen mode is not known yet. */
#define ANY_MODE (-1)

const char* ctrlMemErrorText(int result)
{
    switch (result) {
    case CTRL_MEM_OK:         return "ok";
    case CTRL_MEM_BADADDR:    return "there is no such address on this machine";
    case CTRL_MEM_PASTEND:    return "the range runs past the end of the memory it starts in; use fewer bytes";
    case CTRL_MEM_NOTPRESENT: return "that address exists but nothing is connected there";
    case CTRL_MEM_PAGEDOUT:   return "the emulator cannot read the memory of that slot "
                                     "directly, so it can only be read while it is paged in";
    case CTRL_MEM_READONLY:   return "that memory is read only";
    case CTRL_MEM_NOVIEW:     return "the emulation thread could not be stopped in time";
    case CTRL_MEM_TOOBIG:     return "that is more than one request may read";
    case CTRL_MEM_DENIED:     return "the user turned Agent Control Off";
    case CTRL_MEM_NOVRAM:     return "there is no video memory behind that address in this screen mode";
    case CTRL_MEM_NOUNDO:     return "there is no write to undo";
    case CTRL_MEM_STALE:      return "those writes were made to a machine that has since been reset, replaced or put back to an earlier moment, so undoing them would overwrite what is in that segment now";
    case CTRL_MEM_REORDERED:  return "R#8 VR has changed since that write, which puts video memory in "
                                     "another order, so the old bytes were dropped, not put back";
    default:                  return "unknown";
    }
}

/* Offset of a slot address in the device's published storage, or -1 outside it. */
static Int32 storageOffset(const CtrlAddr* addr, UInt32 storageSize, int segmentSize)
{
    UInt32 offset;

    if (addr->segment < 0 || segmentSize <= 0) {
        return -1;
    }
    /* By count first: segment * size wraps for a large segment number. */
    if ((UInt32)addr->segment >= storageSize / (UInt32)segmentSize) {
        return -1;
    }
    offset = (UInt32)addr->segment * (UInt32)segmentSize + addr->offset;
    if (offset >= storageSize) {
        return -1;
    }
    return (Int32)offset;
}

UInt32 ctrlMemRemaining(const CtrlAddr* addr)
{
    CtrlAddrInfo info;

    switch (addr->space) {
    case CTRL_SPACE_CPU:
        return addr->offset <= 0xffff ? 0x10000 - addr->offset : 0;

    case CTRL_SPACE_VRAM:
    case CTRL_SPACE_SLOT:
        if (!ctrlAddrResolve(addr, &info)) {
            return 0;
        }
        if (addr->space == CTRL_SPACE_VRAM) {
            return info.spaceSize > 0 && addr->offset < info.spaceSize
                       ? info.spaceSize - addr->offset : 0;
        }
        if (info.canonical.segment < 0) {
            /* Unswitched slots are read through the Z80 window; test before spaceSize. */
            return info.z80Address >= 0 ? 0x10000 - (UInt32)info.z80Address : 0;
        }
        if (info.spaceSize == 0) {
            return 0;
        }
        {
            Int32 at = storageOffset(&info.canonical, info.spaceSize, info.segmentSize);
            /* To the end of the storage, not the segment; disassembly clamps itself. */
            return at < 0 ? 0 : info.spaceSize - (UInt32)at;
        }

    default:
        return 0;
    }
}

/* Copies between bytes and the Z80 bus from z80 on: what the CPU would read, or a write
** the device in the slot then handles. */
static void busCopy(UInt32 z80, UInt8* bytes, UInt32 size, int isWrite)
{
    UInt32 i;

    for (i = 0; i < size; i++) {
        if (isWrite) {
            slotWrite(NULL, (UInt16)(z80 + i), bytes[i]);
        }
        else {
            bytes[i] = slotPeek(NULL, (UInt16)(z80 + i));
        }
    }
}

/* Video memory from the vram: address at on, byte by byte as that VRAM layout puts it. */
static void vramCopy(UInt8* vram, UInt32 at, UInt8* bytes, UInt32 size, int isWrite, int vramMode)
{
    UInt32 i;

    for (i = 0; i < size; i++) {
        UInt8* byte = vram + debugDeviceVramIndex(vramMode, (int)(at + i));
        if (isWrite) {
            *byte = bytes[i];
        }
        else {
            bytes[i] = *byte;
        }
    }
}

static void storageCopy(UInt8* storage, UInt32 at, UInt8* bytes, UInt32 size, int isWrite)
{
    if (isWrite) {
        memcpy(storage + at, bytes, size);
    }
    else {
        memcpy(bytes, storage + at, size);
    }
}

/* Where a transfer goes: the Z80 bus from z80 on, or storage from at on. */
typedef struct {
    UInt8* storage;   /* NULL for the bus */
    UInt32 at;
    int    byPaging;  /* the answer follows what is paged in now */
} Place;

/* Where size bytes at addr are, from the layout alone. A write to read only is refused before
** its range. With no storage, a read of a paged out slot is NOTPRESENT, all else PAGEDOUT.
** Video memory is checked in the VRAM layout vramMode, unless that is ANY_MODE. */
static int locate(const CtrlAddr* addr, UInt32 size, int isWrite, int vramMode, Place* place)
{
    CtrlAddrInfo info;
    UInt32 storageSize = 0;
    int    writable = 0;
    Int32  at;

    place->storage = NULL;
    place->byPaging = 0;
    if (size > CTRL_MEM_MAX) {
        return CTRL_MEM_TOOBIG;
    }

    if (addr->space == CTRL_SPACE_CPU) {
        place->at = addr->offset;
        return addr->offset + size > 0x10000 ? CTRL_MEM_PASTEND : CTRL_MEM_OK;
    }

    if (addr->space == CTRL_SPACE_VRAM) {
        place->storage = vdpDebugGetVram(&storageSize);
        place->at = addr->offset;
        if (place->storage == NULL) {
            return CTRL_MEM_NOTPRESENT;
        }
        storageSize = ctrlVramSpan(vdpDebugGetVramBanks(), storageSize);
        /* Checked before the end, as any bytes with no memory come before it. */
        if (vramMode != ANY_MODE && addr->offset < storageSize && ctrlVramLacksBank(vramMode) &&
            ctrlVramUnbacked(addr->offset, size, vramMode) >= 0)
        {
            return CTRL_MEM_NOVRAM;
        }
        if (addr->offset + size > storageSize) {
            return addr->offset < storageSize ? CTRL_MEM_PASTEND : CTRL_MEM_BADADDR;
        }
        return CTRL_MEM_OK;
    }

    if (!ctrlAddrResolve(addr, &info)) {
        return CTRL_MEM_BADADDR;
    }

    if (info.canonical.segment < 0) {
        place->byPaging = 1;
        if (info.z80Address < 0) {
            return CTRL_MEM_PAGEDOUT;
        }
        if (isWrite && !info.writable) {
            return CTRL_MEM_READONLY;
        }
        place->at = (UInt32)info.z80Address;
        return place->at + size > 0x10000 ? CTRL_MEM_PASTEND : CTRL_MEM_OK;
    }

    if (slotDebugGetStorage(info.canonical.slot, info.canonical.subSlot,
                            &place->storage, &storageSize, &writable) == SLOT_STORAGE_NONE)
    {
        place->storage = NULL;
        return isWrite || info.z80Address >= 0 ? CTRL_MEM_PAGEDOUT : CTRL_MEM_NOTPRESENT;
    }
    if (isWrite && !writable) {
        return CTRL_MEM_READONLY;
    }

    at = storageOffset(&info.canonical, storageSize, info.segmentSize);
    if (at < 0) {
        return CTRL_MEM_BADADDR;
    }
    place->at = (UInt32)at;
    return (UInt32)at + size > storageSize ? CTRL_MEM_PASTEND : CTRL_MEM_OK;
}

int ctrlMemCheck(const CtrlAddr* addr, UInt32 size, int isWrite, int* byPaging)
{
    Place place;
    int   result = size == 0 ? CTRL_MEM_OK : locate(addr, size, isWrite, ANY_MODE, &place);

    *byPaging = size != 0 && place.byPaging;
    return result;
}

/* Reads size bytes at addr into bytes, or writes them there, holding a view: a hold of a
** running machine reads none of its memory. A vram: address is laid out as in vramMode. */
static int transfer(CtrlView* view, const CtrlAddr* addr, UInt8* bytes, UInt32 size, int isWrite,
                    int vramMode)
{
    Place place;
    int   result;

    if (view == NULL || view->held != DBG_ACCESS_VIEW) {
        return CTRL_MEM_NOVIEW;
    }
    if (size == 0) {
        return CTRL_MEM_OK;
    }
    /* Bring video memory up to date with the VDP's command engine. */
    if (addr->space == CTRL_SPACE_VRAM) {
        vdpForceSync();
    }
    result = locate(addr, size, isWrite, vramMode, &place);
    if (result != CTRL_MEM_OK) {
        return result;
    }
    if (isWrite && addr->space == CTRL_SPACE_VRAM) {
        vdpDebugNoteVramWrite(place.at, size);
    }
    if (place.storage == NULL) {
        busCopy(place.at, bytes, size, isWrite);
    }
    else if (addr->space == CTRL_SPACE_VRAM) {
        vramCopy(place.storage, place.at, bytes, size, isWrite, vramMode);
    }
    else {
        storageCopy(place.storage, place.at, bytes, size, isWrite);
    }
    return CTRL_MEM_OK;
}

/* The address for the activity log as resolved now, or as given when it cannot be. */
static void placeForLog(const CtrlAddr* addr, CtrlAddrInfo* where)
{
    if (!ctrlAddrResolve(addr, where)) {
        memset(where, 0, sizeof(CtrlAddrInfo));
        where->canonical  = *addr;
        where->z80Address = -1;
    }
}

void ctrlMemNoteRead(const CtrlAddr* addr, UInt32 size)
{
    CtrlAddrInfo where;

    placeForLog(addr, &where);
    ctrlActivityNoteAt(CTRL_ACT_READ, &where, size, NULL, CTRL_ACT_DONE);
}

static int readMemory(CtrlView* view, const CtrlAddr* addr, UInt8* dst, UInt32 size, int logged)
{
    int result;

    if (!ctrlClientAllowed(ctrlClientCurrent())) {
        if (logged) {
            ctrlActivityNoteDenied(CTRL_ACT_READ, NULL, addr, NULL, CTRL_ACT_CUT_OFF);
        }
        return CTRL_MEM_DENIED;
    }

    result = transfer(view, addr, dst, size, 0, vdpDebugGetVramLayout());
    if (result == CTRL_MEM_OK && logged) {
        ctrlMemNoteRead(addr, size);
    }
    return result;
}

int ctrlMemRead(CtrlView* view, const CtrlAddr* addr, UInt8* dst, UInt32 size)
{
    return readMemory(view, addr, dst, size, 1);
}

int ctrlMemPeek(CtrlView* view, const CtrlAddr* addr, UInt8* dst, UInt32 size)
{
    return readMemory(view, addr, dst, size, 0);
}

/* JOURNAL_SPAN covers the largest mem.write, so a write to RAM can always be taken back. */
#define JOURNAL_DEPTH 32
#define JOURNAL_SPAN  CTRL_MEM_WRITE_MAX

typedef struct {
    CtrlAddr addr;         /* the canonical address, in storage */
    UInt32   size;
    UInt32   generation;
    int      vramMode;     /* the VRAM layout a vram: address was written in */
    UInt8    bytes[JOURNAL_SPAN];
} JournalEntry;

static JournalEntry journal[JOURNAL_DEPTH];
static int          journalDepth;   /* newest at journalDepth - 1 */
static const char*  journalWhyNot;

/* Non-zero when the write can be journalled, with undoAt set to its canonical
** address so a later bank switch cannot redirect the undo. Otherwise sets
** journalWhyNot. */
static int undoable(const CtrlAddr* addr, UInt32 size, CtrlAddr* undoAt)
{
    CtrlAddrInfo info;
    UInt8* storage = NULL;
    UInt32 storageSize = 0;
    int    writable = 0;

    if (size == 0 || size > JOURNAL_SPAN) {
        journalWhyNot = size == 0 ? NULL
            : "that write is larger than the undo journal holds, so it cannot be undone. Read "
              "the range first if you need to restore it";
        return 0;
    }

    if (addr->space == CTRL_SPACE_VRAM) {
        *undoAt = *addr;
        return 1;
    }

    if (!ctrlAddrResolve(addr, &info)) {
        journalWhyNot = "that address could not be resolved to storage, so the write cannot be "
                        "undone";
        return 0;
    }

    if (slotDebugGetStorage(info.canonical.slot, info.canonical.subSlot,
                            &storage, &storageSize, &writable) != SLOT_STORAGE_RAM ||
        !writable)
    {
        /* A bus write may hit a bank selector, which cannot be read back. */
        journalWhyNot =
            "that write went through the Z80's bus, not directly into memory the emulator can "
            "restore, so it cannot be undone. On a mapper the same address can be a bank "
            "selector. To be able to undo it, give the address of the memory itself, as in "
            "ram:seg12+0x1A30 or slot1.0:seg5+0x100";
        return 0;
    }

    /* A write may run past its segment, so its tail may be in another segment
    ** than the one this entry would restore it to. */
    if (info.segmentSize > 0) {
        if (info.canonical.offset + size > (UInt32)info.segmentSize) {
            journalWhyNot =
                "that write crosses out of one segment into the next, so it cannot be undone as "
                "one write. Split it at the segment boundary; each part can then be undone";
            return 0;
        }
    }
    else if (info.z80Address >= 0 &&
             ((UInt32)(info.z80Address & 0x3fff) + size > 0x4000))
    {
        /* Unswitched slot: past the Z80 page, the bytes belong to another slot. */
        journalWhyNot =
            "that write crosses out of one Z80 page into the next, where the "
            "bytes belong to a different slot, so it cannot be undone as one write. Split it at "
            "the page boundary";
        return 0;
    }

    *undoAt = info.canonical;
    return 1;
}

static void journalPush(const CtrlAddr* at, const UInt8* before, UInt32 size, int vramMode)
{
    JournalEntry* entry;
    int i;

    if (journalDepth == JOURNAL_DEPTH) {
        for (i = 1; i < JOURNAL_DEPTH; i++) {
            journal[i - 1] = journal[i];
        }
        journalDepth--;
    }
    entry = &journal[journalDepth++];
    entry->addr       = *at;
    entry->size       = size;
    entry->generation = dbgMachineGeneration();
    entry->vramMode   = vramMode;
    memcpy(entry->bytes, before, size);
}

int ctrlMemUndoDepth(void)
{
    return journalDepth;
}

const char* ctrlMemUndoWhyNot(void)
{
    return journalWhyNot;
}

int ctrlMemUndo(CtrlView* view, CtrlAddr* undone, UInt32* size, int* vramMode)
{
    JournalEntry* entry;
    CtrlAddrInfo  where;
    UInt8 before[CTRL_ACT_PEEK];
    int   peek;
    int   result;

    if (!ctrlClientAllowed(ctrlClientCurrent())) {
        ctrlActivityNoteDenied(CTRL_ACT_UNDO, NULL, NULL, NULL, CTRL_ACT_CUT_OFF);
        return CTRL_MEM_DENIED;
    }
    if (journalDepth == 0) {
        return CTRL_MEM_NOUNDO;
    }

    entry = &journal[journalDepth - 1];
    if (entry->generation != dbgMachineGeneration()) {
        journalDepth = 0;
        return CTRL_MEM_STALE;
    }

    /* Set before the attempt so a failure can still name the write. */
    *undone   = entry->addr;
    *size     = entry->size;
    *vramMode = entry->vramMode;

    if (view == NULL || view->held != DBG_ACCESS_VIEW) {
        return CTRL_MEM_NOVIEW;
    }
    if (entry->addr.space == CTRL_SPACE_VRAM &&
        vdpVramIsVr0(entry->vramMode) != vdpVramIsVr0(vdpDebugGetVramLayout()))
    {
        /* Dropped, or a program that never sets VR back would block every entry beneath it. */
        journalDepth--;
        return CTRL_MEM_REORDERED;
    }

    peek = (int)(entry->size < CTRL_ACT_PEEK ? entry->size : CTRL_ACT_PEEK);
    if (transfer(view, &entry->addr, before, (UInt32)peek, 0, entry->vramMode) != CTRL_MEM_OK) {
        peek = 0;
    }

    /* Not ctrlMemWrite: the undo must not journal itself. */
    result = transfer(view, &entry->addr, entry->bytes, entry->size, 1, entry->vramMode);

    if (result != CTRL_MEM_OK) {
        /* Keep the entry only for transient failures; a permanent one would
        ** block every entry beneath it. */
        if (result != CTRL_MEM_PAGEDOUT && result != CTRL_MEM_NOVIEW) {
            journalDepth--;
        }
        return result;
    }

    placeForLog(&entry->addr, &where);
    ctrlActivityNoteWrite(CTRL_ACT_UNDO, &where, entry->size,
                          peek > 0 ? before : NULL, entry->bytes, peek, CTRL_ACT_DONE);
    journalDepth--;
    return CTRL_MEM_OK;
}

/* Plain ROM: read only, in one 8 kB bank the Z80 sees, and no device takes writes there. */
static int plainRom(const CtrlAddr* addr, const CtrlAddrInfo* where, UInt32 size)
{
    const CtrlAddr* place = &where->canonical;
    Int32 z80 = addr->space == CTRL_SPACE_CPU ? (Int32)addr->offset : where->z80Address;

    return where->readable && !where->writable && place->space == CTRL_SPACE_SLOT &&
           z80 >= 0 && (UInt32)(z80 & 0x1fff) + size <= 0x2000 &&
           !(slotDebugGetBankState(place->slot, place->subSlot, z80 >> 13) & SLOT_DEBUG_REGISTERED);
}

/* Logs what the memory holds after the write, which ROM or a bank register does not keep.
** Read back from the segment the row names: a bus write may have switched the bank since. */
static void noteWrite(CtrlView* view, const CtrlAddr* addr, const CtrlAddrInfo* where,
                      const UInt8* src, UInt32 size, const UInt8* before, int vramMode)
{
    const CtrlAddr* from = where->canonical.space == CTRL_SPACE_SLOT &&
                           where->canonical.segment >= 0 ? &where->canonical : addr;
    UInt8 after[CTRL_ACT_PEEK];
    int   peek = (int)(size < CTRL_ACT_PEEK ? size : CTRL_ACT_PEEK);
    int   readBack = transfer(view, from, after, (UInt32)peek, 0, vramMode) == CTRL_MEM_OK;
    int   outcome = CTRL_ACT_DONE;

    if (readBack && memcmp(after, src, (size_t)peek) != 0) {
        outcome = plainRom(addr, where, size) && before != NULL &&
                  memcmp(after, before, (size_t)peek) == 0 ? CTRL_ACT_NOT_KEPT_ROM : CTRL_ACT_NOT_KEPT;
    }

    ctrlActivityNoteWrite(CTRL_ACT_WRITE, where, size, before, readBack ? after : NULL, peek,
                          outcome);
}

int ctrlMemWrite(CtrlView* view, const CtrlAddr* addr, const UInt8* src, UInt32 size)
{
    CtrlAddrInfo where;
    UInt8    before[CTRL_ACT_PEEK];
    UInt8    kept[JOURNAL_SPAN];
    CtrlAddr undoAt;
    int      keeping;
    int      placed;
    int      peek = (int)(size < CTRL_ACT_PEEK ? size : CTRL_ACT_PEEK);
    /* One layout for all three transfers, so the undo puts back the bytes this write replaces. */
    int      vramMode = vdpDebugGetVramLayout();
    int      result;

    /* Clear before any early return, or a refused write reports the last one's reason. */
    journalWhyNot = NULL;

    if (!ctrlClientAllowed(ctrlClientCurrent())) {
        ctrlActivityNoteDenied(CTRL_ACT_WRITE, NULL, addr, NULL, CTRL_ACT_CUT_OFF);
        return CTRL_MEM_DENIED;
    }

    memset(before, 0, sizeof(before));
    placed = transfer(view, addr, before, (UInt32)peek, 0, vramMode) == CTRL_MEM_OK;
    if (!placed) {
        peek = 0;
    }
    else {
        /* Resolve before the write, as writing a bank register can switch the page. */
        placeForLog(addr, &where);
    }

    /* Read from undoAt, where the undo will write, not from addr. */
    keeping = 0;
    if (undoable(addr, size, &undoAt)) {
        if (transfer(view, &undoAt, kept, size, 0, vramMode) == CTRL_MEM_OK) {
            keeping = 1;
        }
        else {
            journalWhyNot = "what was there could not be read back, so this write cannot be "
                            "undone";
        }
    }

    /* transfer changes bytes only when it reads, so the caller's stay as they are. */
    result = transfer(view, addr, (UInt8*)src, size, 1, vramMode);
    if (result == CTRL_MEM_OK) {
        if (keeping) {
            journalPush(&undoAt, kept, size, vramMode);
        }
        if (!placed) {
            placeForLog(addr, &where);
        }
        noteWrite(view, addr, &where, src, size, peek > 0 ? before : NULL, vramMode);
    }
    return result;
}
