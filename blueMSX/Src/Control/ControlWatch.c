/*****************************************************************************
**
** Agent watchpoints.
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
#include "ControlWatch.h"
#include "ControlVram.h"
#include "Debugger.h"
#include "DebugDeviceManager.h"
#include "DebugLogpoints.h"
#include "VDP.h"
#include <string.h>

typedef struct {
    int    inUse;
    int    devType;
    int    where;
    int    access;   /* a DBG_WATCH_ON_ value */
    int    size;
    char   condition[4];
    Int64  value;
    char   printed[64];
    int    vramMode;   /* the VRAM layout a VRAM watch was set in, -1 when not read */
    UInt32 logId;      /* the id it logs as, or 0 for one that stops */
} KeptWatch;

/* What this socket set, for listing: the engine's own list is freed from other threads
** without a lock this one could take. Only a clear reads that list, once, to tell a watch
** the debugger window removed; that window removing one at the same moment can race it. */
static KeptWatch setWatches[CTRL_WATCH_LIST_MAX];

static int keptAt(const KeptWatch* watch, int devType, int where, int access)
{
    return watch->inUse && watch->devType == devType && watch->where == where &&
           watch->access == access;
}

/* Removes a logging watch from the list if the debugger window has cleared it or set a
** stopping watch over it. Returns non-zero if the entry is free. */
static int forgetIfGone(KeptWatch* watch)
{
    if (watch->inUse && watch->logId != 0 &&
        !debugDeviceWatchpointLogsAs((DbgDeviceType)watch->devType, watch->where, watch->logId)) {
        watch->inUse = 0;
    }
    return !watch->inUse;
}

int ctrlWatchIsListed(int devType, int where, int access)
{
    int i;

    for (i = 0; i < CTRL_WATCH_LIST_MAX; i++) {
        if (keptAt(&setWatches[i], devType, where, access) && !forgetIfGone(&setWatches[i])) {
            return 1;
        }
    }
    return 0;
}

int ctrlWatchRemember(int devType, int where, int access, int size, const char* condition,
                      Int64 value, const char* printed, int vramMode, UInt32 logId)
{
    KeptWatch* slot = NULL;
    int i;

    for (i = 0; i < CTRL_WATCH_LIST_MAX; i++) {
        if (keptAt(&setWatches[i], devType, where, access)) {
            slot = &setWatches[i];
            break;
        }
        if (slot == NULL && !setWatches[i].inUse) {
            slot = &setWatches[i];
        }
    }
    if (slot == NULL) {
        return 0;
    }
    slot->inUse    = 1;
    slot->devType  = devType;
    slot->where    = where;
    slot->access   = access;
    slot->size     = size;
    slot->value    = value;
    slot->vramMode = vramMode;
    slot->logId    = logId;
    strncpy(slot->condition, condition, sizeof(slot->condition) - 1);
    slot->condition[sizeof(slot->condition) - 1] = 0;
    strncpy(slot->printed, printed, sizeof(slot->printed) - 1);
    slot->printed[sizeof(slot->printed) - 1] = 0;
    return 1;
}

int ctrlWatchForget(int devType, int where, int access)
{
    int found = 0;
    int i;

    for (i = 0; i < CTRL_WATCH_LIST_MAX; i++) {
        if (keptAt(&setWatches[i], devType, where, access)) {
            setWatches[i].inUse = 0;
            found = 1;
        }
    }
    return found;
}

void ctrlWatchDropLogs(void)
{
    int i;

    for (i = 0; i < CTRL_WATCH_LIST_MAX; i++) {
        if (setWatches[i].logId != 0 && !forgetIfGone(&setWatches[i])) {
            dbgClearWatchpointLog((DbgDeviceType)setWatches[i].devType, setWatches[i].where,
                                  setWatches[i].logId);
            setWatches[i].inUse = 0;
        }
    }
}

int ctrlWatchDescribeList(CtrlText* text)
{
    int listed = 0;
    int i;

    for (i = 0; i < CTRL_WATCH_LIST_MAX; i++) {
        if (forgetIfGone(&setWatches[i])) {
            continue;
        }
        ctrlTextAdd(text, "watch  %s%s  %d byte%s",
                    setWatches[i].access == DBG_WATCH_ON_READ ? "read  " : "",
                    setWatches[i].printed, setWatches[i].size,
                    setWatches[i].size == 1 ? "" : "s");
        if (setWatches[i].condition[0] != 0) {
            ctrlTextAdd(text, "  %s %lld", setWatches[i].condition,
                        (long long)setWatches[i].value);
        }
        if (setWatches[i].logId != 0) {
            ctrlTextAdd(text, "  log #%u", (unsigned)setWatches[i].logId);
        }
        ctrlTextAdd(text, "\n");
        listed++;
    }
    return listed;
}

/* For a stop at a VRAM watch set over this socket, the VRAM layout the first one covering
** the byte hit was set in; else -1. *address is the byte's address, the watched one if any. */
static int watchModeAtStop(const CtrlStop* stop, UInt32* address)
{
    int at;
    int i;
    int n;

    *address = (UInt32)debugDeviceVramAddress(stop->watchMode, (int)stop->watchAddress);
    if (stop->watchKind != DBG_WATCH_PROGRAM) {
        return -1;
    }
    for (i = 0; i < CTRL_WATCH_LIST_MAX; i++) {
        const KeptWatch* watch = &setWatches[i];
        if (!watch->inUse || watch->devType != DBGTYPE_VIDEO) {
            continue;
        }
        for (n = 0; (at = debugDeviceVramAlias(stop->watchMode, (int)stop->watchAddress, n)) >= 0; n++) {
            if (at >= watch->where && at < watch->where + watch->size) {
                *address = (UInt32)at;
                return watch->vramMode;
            }
        }
    }
    return -1;
}

/* A VRAM hit at the program's address in the VRAM layout of the write, with the chips' byte
** where it is another number, and a word when the agent's watch was set in another layout. */
static void describeVramWatchStop(CtrlText* text, const CtrlStop* stop)
{
    UInt32 address;
    int    setMode = watchModeAtStop(stop, &address);
    char   hit[32];
    char   set[32];

    ctrlTextAdd(text, "watch:   a write to vram:0x%04X; PC is past the instruction "
                "that wrote it, or anywhere if a VDP command did\n", (unsigned)address);
    ctrlVramModeShortName(hit, sizeof(hit), stop->watchMode);
    if (vdpVramInterleaved(stop->watchMode) || address != stop->watchAddress) {
        ctrlTextAdd(text, "         %s %s: that is byte 0x%05X in the debugger window's VRAM view\n",
                    hit, vdpVramInterleaved(stop->watchMode) ? "interleaves video memory" :
                                                               "wraps video memory at 32 kB",
                    (unsigned)stop->watchAddress);
    }
    if (stop->watchKind != DBG_WATCH_PROGRAM) {
        return;
    }
    if (setMode >= 0 && !vdpVramSameLayout(setMode, stop->watchMode)) {
        ctrlVramModeShortName(set, sizeof(set), setMode);
        ctrlTextAdd(text, "         this watch was set while video memory had the %s layout; in "
                    "%s vram:0x%04X is another byte of video memory than it was then\n",
                    set, hit, (unsigned)address);
    }
}

/* A read stops inside the instruction, which runs on when the machine does. */
static void describeReadWatchStop(CtrlText* text, const CtrlStop* stop)
{
    if (stop->watchType == DBGTYPE_PORT) {
        ctrlTextAdd(text, "watch:   an IN from I/O port 0x%02X", (unsigned)stop->watchAddress);
    }
    else {
        ctrlTextAdd(text, "watch:   a read of 0x%04X", (unsigned)stop->watchAddress);
    }
    if (stop->watchPc < 0) {
        ctrlTextAdd(text, "; the instruction that read it is not known\n");
        return;
    }
    ctrlTextAdd(text, " by the instruction at 0x%04X; the CPU stopped during the read, so "
                "that instruction has not finished and its registers may be partly updated; "
                "PC is already past it\n", (unsigned)stop->watchPc);
}

void ctrlWatchDescribeStop(CtrlText* text, JsonOut* out, const CtrlStop* stop)
{
    if (stop->reason != CTRL_STOP_WATCH) {
        return;
    }
    if (stop->watchAccess == DBG_WATCH_ON_READ) {
        describeReadWatchStop(text, stop);
    }
    else if (stop->watchType == DBGTYPE_VIDEO) {
        describeVramWatchStop(text, stop);
    }
    else if (stop->watchType == DBGTYPE_PORT) {
        ctrlTextAdd(text, "watch:   an OUT to I/O port 0x%02X; PC is already past the "
                    "instruction\n", (unsigned)stop->watchAddress);
    }
    else {
        ctrlTextAdd(text, "watch:   a write to 0x%04X; the CPU stopped during the "
                    "write, so PC is already past the instruction\n",
                    (unsigned)stop->watchAddress);
    }
    if (stop->watchLogFullId != 0) {
        ctrlTextAdd(text, "         logging watch #%u filled the log to %u records, which stopped "
                    "the machine: read bmsx_trace op=log with clear=true until more is false, "
                    "then resume\n", (unsigned)stop->watchLogFullId, (unsigned)DBG_LOG_STOP_AT);
        jsonOutBool(out, "log_full", 1);
        jsonOutUInt(out, "log_id", stop->watchLogFullId);
    }
}
