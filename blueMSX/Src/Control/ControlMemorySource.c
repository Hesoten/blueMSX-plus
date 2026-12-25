/*****************************************************************************
**
** Reads RAM, video memory and ROM from the running machine or from a snapshot.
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
#include "ControlMemorySource.h"
#include "ControlAddress.h"
#include "ControlClient.h"
#include "ControlMemory.h"
#include "ControlVram.h"
#include "DebugDeviceManager.h"
#include "VDP.h"
#include <string.h>

#define WINDOW_SIZE 0x2000

void ctrlMemSourceFromMachine(CtrlMemSource* source)
{
    memset(source, 0, sizeof(*source));
    /* Runs the VDP's command engine up to now, so its writes are in the video memory. */
    vdpForceSync();
    slotDebugGetWindows(source->windows);
    source->vramLayout = vdpDebugGetVramLayout();
    source->vdpBusy    = vdpDebugCommandRunning();
}

int ctrlMemSourceFromSnapshot(CtrlMemSource* source, const char* name)
{
    int outcome = boardSnapshotRead(name, NULL, NULL, 0);

    memset(source, 0, sizeof(*source));
    if (outcome != BOARD_SNAPSHOT_OK || !boardSnapshotFind(name, &source->snapshot)) {
        return outcome;
    }
    source->isSnapshot = 1;
    source->vramLayout = source->snapshot.vramLayout;
    source->vdpBusy    = source->snapshot.vdpBusy;
    memcpy(source->windows, source->snapshot.windows, sizeof(source->windows));
    return BOARD_SNAPSHOT_OK;
}

/* A Z80 address, or an address in a slot without segments: both are read through a window. */
static int isWindowed(const CtrlAddr* addr)
{
    return addr->space == CTRL_SPACE_CPU ||
           (addr->space == CTRL_SPACE_SLOT && addr->segment < 0);
}

static const char* refuse(CtrlText* why, const char* code, int result)
{
    ctrlTextAdd(why, "%s", ctrlMemErrorText(result));
    return code;
}

/* Bytes in one device's storage; live is their address in the running machine. */
static const char* readStorage(const CtrlMemSource* source, const UInt8* live, UInt8* dst,
                               UInt32 size, CtrlText* why)
{
    const char* name = source->snapshot.name;
    int result;

    if (!source->isSnapshot) {
        memcpy(dst, live, size);
        return NULL;
    }
    result = boardSnapshotRead(name[0] != 0 ? name : NULL, live, dst, size);
    if (result == BOARD_SNAPSHOT_OK) {
        return NULL;
    }
    if (result == BOARD_SNAPSHOT_NOT_INCLUDED) {
        ctrlTextAdd(why, "the snapshot does not contain that memory. It contains RAM, video memory "
                    "and the memory of the chips, but no ROM");
        return "not_in_snapshot";
    }
    ctrlTextAdd(why, "the snapshot no longer exists");
    return "no_snapshot";
}

static void describeWindow(CtrlText* text, const SlotWindow* window)
{
    ctrlTextAdd(text, "slot%d.%d", window->slot, window->subSlot);
    if (window->segment >= 0) {
        ctrlTextAdd(text, ":seg%d", window->segment);
    }
}

static const char* readWindows(const CtrlMemSource* source, const CtrlAddr* addr, UInt32 count,
                               UInt8* dst, CtrlText* why)
{
    UInt32 done = 0;

    while (done < count) {
        UInt32 z80    = addr->offset + done;
        UInt32 at     = z80 % WINDOW_SIZE;
        UInt32 length = WINDOW_SIZE - at < count - done ? WINDOW_SIZE - at : count - done;
        const SlotWindow* window = &source->windows[z80 / WINDOW_SIZE];
        const char* code;

        if (addr->space == CTRL_SPACE_SLOT &&
            (window->slot != addr->slot || window->subSlot != addr->subSlot))
        {
            ctrlTextAdd(why, "slot%d.%d %s paged in at 0x%04X (", addr->slot, addr->subSlot,
                        source->isSnapshot ? "was not" : "is not", (unsigned)z80);
            describeWindow(why, window);
            ctrlTextAdd(why, "%s", source->isSnapshot ? " was) when the snapshot was taken"
                                                      : " is)");
            return "unreadable";
        }
        if (window->data == NULL) {
            ctrlTextAdd(why, "there is no memory to read at 0x%04X%s (", (unsigned)z80,
                        source->isSnapshot ? " in the snapshot" : "");
            describeWindow(why, window);
            ctrlTextAdd(why, "): either nothing is connected there or a device answers with its "
                        "registers. To read a mapper's memory, give the segment, as in "
                        "slot1.0:seg5+0x100");
            return "unreadable";
        }
        if ((code = readStorage(source, window->data + at, dst + done, length, why)) != NULL) {
            ctrlTextAdd(why, " (0x%04X is in ", (unsigned)z80);
            describeWindow(why, window);
            ctrlTextAdd(why, ")");
            return code;
        }
        done += length;
    }
    return NULL;
}

/* Reads video memory in blocks of 32 kB of addresses. In a block the layout either keeps the
** addresses in order (step 1), or puts the even and the odd ones each in a run of their own,
** which are then read one after the other (step 2). */
static const char* readVram(const CtrlMemSource* source, UInt32 address, UInt32 count,
                            UInt8* dst, CtrlText* why)
{
    static UInt8 run[0x4000];
    const UInt8* vram   = vdpDebugGetVram(NULL);
    int          layout = source->vramLayout;
    UInt32       done   = 0;

    if (ctrlVramLacksBank(layout)) {
        Int32 unbacked = ctrlVramUnbacked(address, count, layout);

        if (unbacked >= 0) {
            ctrlVramDescribeUnbacked(why, (UInt32)unbacked, layout);
            return "out_of_range";
        }
    }
    while (done < count) {
        UInt32 block = (address + done) & ~(UInt32)0x7fff;
        UInt32 end   = block + 0x8000 - address < count ? block + 0x8000 - address : count;
        UInt32 step  = debugDeviceVramIndex(layout, (int)block + 1) ==
                       debugDeviceVramIndex(layout, (int)block) + 1 ? 1 : 2;
        UInt32 start;

        for (start = done; start < done + step && start < end; start++) {
            UInt32 i = start;

            while (i < end) {
                UInt32      length = (end - i + step - 1) / step;
                const char* code;
                UInt32      k;

                if (length > sizeof(run)) {
                    length = sizeof(run);
                }
                code = readStorage(source, vram + debugDeviceVramIndex(layout, (int)(address + i)),
                                   run, length, why);
                if (code != NULL) {
                    return code;
                }
                for (k = 0; k < length; k++) {
                    dst[i + k * step] = run[k];
                }
                i += length * step;
            }
        }
        done = end;
    }
    return NULL;
}

const char* ctrlMemSourceRead(const CtrlMemSource* source, const CtrlAddr* addr, UInt32 count,
                              UInt8* dst, CtrlText* why)
{
    UInt8*      storage = NULL;
    UInt32      size = 0;
    UInt32      left = isWindowed(addr) ? 0x10000 - addr->offset : ctrlMemRemaining(addr);

    if (!ctrlClientAllowed(ctrlClientCurrent())) {
        ctrlActivityNoteDenied(CTRL_ACT_READ, NULL, addr, NULL, CTRL_ACT_CUT_OFF);
        return refuse(why, "revoked", CTRL_MEM_DENIED);
    }
    if (!isWindowed(addr) && addr->space == CTRL_SPACE_SLOT) {
        CtrlAddrInfo info;

        if (slotDebugGetStorage(addr->slot, addr->subSlot, &storage, &size, NULL) ==
            SLOT_STORAGE_NONE || storage == NULL)
        {
            return refuse(why, "unreadable", CTRL_MEM_PAGEDOUT);
        }
        if (ctrlAddrResolve(addr, &info) && ctrlAddrPastEnd(&info)) {
            ctrlAddrDescribePastEnd(why, &info);
            return "out_of_range";
        }
    }
    if ((isWindowed(addr) && addr->offset > 0xffff) || left == 0) {
        return refuse(why, "out_of_range", CTRL_MEM_BADADDR);
    }
    if (count > left) {
        ctrlTextAdd(why, "%s. %u byte%s left from there", ctrlMemErrorText(CTRL_MEM_PASTEND),
                    (unsigned)left, left == 1 ? " is" : "s are");
        return "out_of_range";
    }

    if (isWindowed(addr)) {
        return readWindows(source, addr, count, dst, why);
    }
    if (addr->space == CTRL_SPACE_VRAM) {
        return readVram(source, addr->offset, count, dst, why);
    }
    return readStorage(source, storage + (size - left), dst, count, why);
}

int ctrlMemSourceHasSubslotRegister(const CtrlMemSource* source, const CtrlAddr* addr,
                                    UInt32 count)
{
    return isWindowed(addr) && addr->offset + count == 0x10000 &&
           slotDebugGetSubslotted(source->windows[7].slot);
}

int ctrlMemSourceSameMapping(const CtrlMemSource* live, const CtrlMemSource* saved,
                             const CtrlAddr* addr, UInt32 count, CtrlText* why)
{
    UInt32 bank;

    if (addr->space == CTRL_SPACE_VRAM) {
        char savedMode[32];
        char liveMode[32];

        if (vdpVramSameLayout(live->vramLayout, saved->vramLayout)) {
            return 1;
        }
        ctrlVramModeShortName(savedMode, sizeof(savedMode), saved->vramLayout);
        ctrlVramModeShortName(liveMode, sizeof(liveMode), live->vramLayout);
        ctrlTextAdd(why, "the VDP was in %s when the snapshot was taken and is in %s now, and the "
                    "two store vram: addresses in different places", savedMode, liveMode);
        return 0;
    }
    if (!isWindowed(addr)) {
        return 1;
    }
    for (bank = addr->offset / WINDOW_SIZE; bank <= (addr->offset + count - 1) / WINDOW_SIZE; bank++) {
        const SlotWindow* liveWindow = &live->windows[bank];
        const SlotWindow* savedWindow = &saved->windows[bank];

        if (liveWindow->data == savedWindow->data) {
            continue;
        }
        ctrlTextAdd(why, "0x%04X-0x%04X ", (unsigned)(bank * WINDOW_SIZE),
                    (unsigned)(bank * WINDOW_SIZE + WINDOW_SIZE - 1));
        if (liveWindow->slot == savedWindow->slot && liveWindow->subSlot == savedWindow->subSlot &&
            liveWindow->segment == savedWindow->segment)
        {
            ctrlTextAdd(why, "is in ");
            describeWindow(why, liveWindow);
            ctrlTextAdd(why, ", as when the snapshot was taken, but the device there now uses "
                        "other memory");
            return 0;
        }
        ctrlTextAdd(why, "was in ");
        describeWindow(why, savedWindow);
        ctrlTextAdd(why, " when the snapshot was taken and is in ");
        describeWindow(why, liveWindow);
        ctrlTextAdd(why, " now");
        if (liveWindow->segment >= 0 || savedWindow->segment >= 0) {
            ctrlTextAdd(why, ". Give the segment, as in slot%d.%d:seg%d+0x100, to compare that "
                        "memory", savedWindow->segment >= 0 ? savedWindow->slot : liveWindow->slot,
                        savedWindow->segment >= 0 ? savedWindow->subSlot : liveWindow->subSlot,
                        savedWindow->segment >= 0 ? savedWindow->segment : liveWindow->segment);
        }
        return 0;
    }
    return 1;
}
