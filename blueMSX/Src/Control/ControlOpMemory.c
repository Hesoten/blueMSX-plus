/*****************************************************************************
**
** Memory op handlers.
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
#include "ControlOp.h"
#include "ControlAddress.h"
#include "ControlVram.h"
#include "ControlAddressArg.h"
#include "ControlClient.h"
#include "ControlCpu.h"
#include "ControlDasm.h"
#include "ControlMemory.h"
#include "ControlPath.h"
#include "ControlProtocol.h"
#include "ControlSnapshotArg.h"
#include "ControlMemorySource.h"
#include "Crc32Calc.h"
#include "Emulator.h"
#include "SlotManager.h"
#include "VDP.h"
#include "DebugDeviceManager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* Room for the largest read, and a write's bytes. */
static UInt8 dataBuffer[CTRL_MEM_READ_COUNT_MAX];

/* "48 65 6C 6C 6F", "0x12,0x34", or plain "4865". -1 when it holds more than max bytes. */
static int parseHexBytes(const char* text, UInt8* out, UInt32 max, UInt32* count)
{
    UInt32 written = 0;
    int    high = -1;

    *count = 0;
    while (*text != 0) {
        int digit;

        if (*text == ' ' || *text == ',' || *text == '\t' || *text == '_') {
            text++;
            continue;
        }
        if (text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
            text += 2;
            continue;
        }
        if (!isxdigit((unsigned char)*text)) {
            return 0;
        }
        digit = ctrlTextHexDigit((unsigned char)*text);
        text++;

        if (high < 0) {
            high = digit;
            continue;
        }
        if (written >= max) {
            return -1;
        }
        out[written++] = (UInt8)((high << 4) | digit);
        high = -1;
    }

    if (high >= 0) {
        /* Odd digit count: refuse rather than guess where the nibble goes. */
        return 0;
    }
    *count = written;
    return written > 0;
}

/* Whether the answer depends on what is paged in. It does not for video memory or for a
** segment past the end. */
static int answerFollowsPaging(const CtrlAddr* addr)
{
    CtrlAddrInfo info;

    return addr->space != CTRL_SPACE_VRAM && ctrlAddrResolve(addr, &info) &&
           !ctrlAddrPastEnd(&info);
}

/* In a VRAM layout that interleaves or wraps video memory, the line that says which byte of the
** chips a vram: address inside video memory is, as the debugger window shows them. */
static void describeVramByte(CtrlText* text, UInt32 address, int mode)
{
    char   screen[32];
    UInt32 size = 0;
    UInt32 index = (UInt32)debugDeviceVramIndex(mode, (int)address);

    if (!vdpVramInterleaved(mode) && index == address) {
        return;
    }
    vdpDebugGetVram(&size);
    if (index >= ctrlVramSpan(vdpDebugGetVramBanks(), size)) {
        ctrlTextAdd(text, "  ");
        ctrlVramDescribeUnbacked(text, address, mode);
        ctrlTextAdd(text, "\n");
        return;
    }
    ctrlVramModeShortName(screen, sizeof(screen), mode);
    ctrlTextAdd(text, "  video memory byte 0x%05X in the %s layout, where the debugger window's "
                "VRAM view shows it\n", (unsigned)index, screen);
}

int ctrlOpMemResolve(CtrlCall* call)
{
    int refused;
    CtrlAddr addr;
    CtrlAddrInfo info;

    if ((refused = ctrlAddrArgRead(call, CTRL_ADDR_ARG_NEEDS_MACHINE, &addr)) != 0) {
        return refused;
    }
    /* On a running machine, paging may change the answer a moment later. */
    if (call->atUnread || (call->view.held != DBG_ACCESS_VIEW && answerFollowsPaging(&addr))) {
        return ctrlRefuseUnlessViewed(call);
    }
    ctrlAddrDescribe(&call->text, &addr);
    /* The layout is known only while the machine is stopped, and past the end there is no byte. */
    if (addr.space == CTRL_SPACE_VRAM && call->view.held == DBG_ACCESS_VIEW &&
        ctrlAddrResolve(&addr, &info) && info.readable)
    {
        describeVramByte(&call->text, addr.offset, vdpDebugGetVramLayout());
    }
    return ctrlReplyDone(call);
}

/* A CPU read goes through the device, which may return other data. Compares with storage up
** to the end of the first window only, as the next may be another segment. Returns how many
** of the compared bytes differ; stored gets the storage address. */
static UInt32 countStorageDiffer(const CtrlAddr* addr, UInt32 count, CtrlAddrInfo* stored,
                                 UInt32* compared)
{
    UInt8* storage = NULL;
    UInt32 size = 0;
    UInt32 differ = 0;
    UInt32 at;
    UInt32 i;

    *compared = 0;
    if (addr->space != CTRL_SPACE_CPU || !ctrlAddrResolve(addr, stored) ||
        stored->canonical.segment < 0 || stored->segmentSize <= 0)
    {
        return 0;
    }
    at = (UInt32)stored->canonical.segment * (UInt32)stored->segmentSize +
         stored->canonical.offset;
    *compared = (UInt32)stored->segmentSize - stored->canonical.offset;
    if (*compared > count) {
        *compared = count;
    }
    if (slotDebugGetStorage(stored->canonical.slot, stored->canonical.subSlot,
                            &storage, &size, NULL) != SLOT_STORAGE_NONE &&
        storage != NULL && at + *compared <= size)
    {
        for (i = 0; i < *compared; i++) {
            differ += storage[at + i] != dataBuffer[i];
        }
    }
    return differ;
}

/* A result that depends on the paging is not reliable while the machine runs: without a view
** of the stopped machine, the request is refused as not paused. */
static int refuseLayoutUnsettled(CtrlCall* call, int result, int byPaging)
{
    if (!byPaging && result != CTRL_MEM_PAGEDOUT && result != CTRL_MEM_NOTPRESENT) {
        return 0;
    }
    return ctrlRefuseUnlessViewed(call);
}

/* A read that failed, or would: why, with how many bytes are left past the end. That count
** is left out where every other byte of video memory may be missing; the VRAM layout that
** says so is read only under a view. */
static int refuseUnread(CtrlCall* call, int result, const CtrlAddr* addr)
{
    int    mode = call->view.held == DBG_ACCESS_VIEW ? vdpDebugGetVramLayout() : -1;
    UInt32 left;

    if (result == CTRL_MEM_PASTEND &&
        (addr->space != CTRL_SPACE_VRAM || !ctrlVramLacksBank(mode)))
    {
        left = ctrlMemRemaining(addr);
        return ctrlReplyErrorf(call, "unreadable", "%s. %u byte%s left from there",
                               ctrlMemErrorText(result), (unsigned)left,
                               left == 1 ? " is" : "s are");
    }
    return ctrlReplyError(call, result == CTRL_MEM_DENIED ? "revoked" : "unreadable",
                          ctrlMemErrorText(result));
}

static void describeHexDump(CtrlText* text, const CtrlAddr* addr,
                            const UInt8* data, UInt32 size)
{
    ctrlAddrDescribe(text, addr);
    ctrlTextHexDump(text, addr->offset, data, size);
}

int ctrlOpMemRead(CtrlCall* call)
{
    int refused;
    CtrlAddr addr;
    Int32    count = CTRL_MEM_READ_COUNT_DEFAULT;
    UInt32   compared = 0;
    UInt32   differ = 0;
    CtrlAddrInfo stored;
    char     at[64];
    int      result;
    int      byPaging;

    if ((refused = ctrlAddrArgRead(call, CTRL_ADDR_ARG_NEEDS_MACHINE, &addr)) != 0) {
        return refused;
    }
    count = ctrlCallInt(call, "count", count);
    if (count < CTRL_MEM_READ_COUNT_MIN || count > CTRL_MEM_READ_COUNT_MAX) {
        return ctrlReplyErrorf(call, "out_of_range", "count must be between %d and %d",
                               CTRL_MEM_READ_COUNT_MIN, CTRL_MEM_READ_COUNT_MAX);
    }
    if ((refused = ctrlAddrArgRefusePastEnd(call, &addr)) != 0) {
        return refused;
    }
    if ((result = ctrlMemCheck(&addr, (UInt32)count, 0, &byPaging)) != CTRL_MEM_OK) {
        refused = refuseLayoutUnsettled(call, result, byPaging);
        return refused != 0 ? refused : refuseUnread(call, result, &addr);
    }
    if ((refused = ctrlRefuseUnlessViewed(call)) != 0) {
        return refused;
    }
    result = ctrlMemRead(&call->view, &addr, dataBuffer, (UInt32)count);
    if (result == CTRL_MEM_NOVRAM) {
        return ctrlAddrArgRefuseNoVram(call, addr.offset, (UInt32)count, vdpDebugGetVramLayout());
    }
    if (result != CTRL_MEM_OK) {
        return refuseUnread(call, result, &addr);
    }
    differ = countStorageDiffer(&addr, (UInt32)count, &stored, &compared);
    describeHexDump(&call->text, &addr, dataBuffer, (UInt32)count);
    ctrlAddrPrint(&addr, at, sizeof(at));
    jsonOutString(&call->out, "at", at);
    jsonOutInt(&call->out, "count", count);
    jsonOutHex(&call->out, "data", dataBuffer, (UInt32)count);
    if (differ > 0) {
        char printed[48];
        ctrlAddrPrint(&stored.canonical, printed, sizeof(printed));
        ctrlTextAdd(&call->text, "%u of the first %u bytes are not what %s holds: the "
                    "cartridge answers CPU reads there itself (e.g. SCC registers or "
                    "flash status). Read %s for the stored bytes.\n",
                    (unsigned)differ, (unsigned)compared, printed, printed);
    }
    return ctrlReplyDone(call);
}

/* What was written, so a wrong parse shows: one byte in hex and decimal, else the first 16. */
static void echoWritten(char* echo, int echoLen, UInt32 count)
{
    if (count == 1) {
        snprintf(echo, (size_t)echoLen, "1 byte, 0x%02X (%u),", dataBuffer[0],
                 (unsigned)dataBuffer[0]);
    }
    else {
        UInt32 i;
        int    at = snprintf(echo, (size_t)echoLen, "%u bytes,", (unsigned)count);

        for (i = 0; i < count && i < 16; i++) {
            at += snprintf(echo + at, (size_t)echoLen - (size_t)at, " %02X", dataBuffer[i]);
        }
        snprintf(echo + at, (size_t)echoLen - (size_t)at, "%s", count > 16 ? " ...," : ",");
    }
}

/* A CPU-address write always reaches the bus (it may be a bank select), but onto
** read-only storage it must not be reported as written. */
static void reportBusWrite(CtrlCall* call, const char* echo, const CtrlAddr* addr)
{
    ctrlTextAdd(&call->text, "put %s on the bus at ", echo);
    ctrlAddrDescribe(&call->text, addr);
    ctrlTextAdd(&call->text,
                "That is not RAM the emulator can write directly, so the effect depends on the "
                "device in that slot: often none on plain ROM; on a mapper or flash cartridge, a "
                "bank switch, a register write or flash programming (a flash cartridge may keep "
                "that in its save file). Read the address back, and the slot map, to see what "
                "changed. A write that goes to the bus cannot be undone. A bank it "
                "selects shows as switched by the debugger: see bmsx_bank.\n");
}

int ctrlOpMemWrite(CtrlCall* call)
{
    int refused;
    CtrlAddr     addr;
    CtrlAddrInfo info;
    const char* hex;
    UInt32   count = 0;
    int      parsed;
    int      result;
    int      wentToStorage;
    int      byPaging;
    char     echo[80];

    if ((refused = ctrlAddrArgRead(call, CTRL_ADDR_ARG_NEEDS_MACHINE, &addr)) != 0) {
        return refused;
    }
    if ((hex = ctrlCallText(call, "data")) == NULL) {
        return ctrlReplyError(call, "missing_data",
                              "a memory write needs \"data\" as hex, for example \"3E 01 C9\"");
    }
    parsed = parseHexBytes(hex, dataBuffer, CTRL_MEM_WRITE_MAX, &count);
    if (parsed < 0) {
        return ctrlReplyErrorf(call, "arg_too_long",
                               "\"data\" holds more than %d bytes, the most one "
                               "write takes in any form. Split it into several writes",
                               CTRL_MEM_WRITE_MAX);
    }
    if (!parsed) {
        return ctrlReplyError(call, "bad_data",
                              "\"data\" must be whole hex bytes, for example \"3E 01 C9\"");
    }
    if ((refused = ctrlAddrArgRefusePastEnd(call, &addr)) != 0) {
        return refused;
    }
    if ((result = ctrlMemCheck(&addr, count, 1, &byPaging)) != CTRL_MEM_OK) {
        refused = refuseLayoutUnsettled(call, result, byPaging);
        return refused != 0 ? refused
                            : ctrlReplyError(call, "unwritable", ctrlMemErrorText(result));
    }
    if ((refused = ctrlRefuseUnlessViewed(call)) != 0) {
        return refused;
    }
    result = ctrlMemWrite(&call->view, &addr, dataBuffer, count);
    /* Resolve while the view is held: a page switch would change the answer. */
    wentToStorage = ctrlAddrResolve(&addr, &info) && info.writable;

    if (result == CTRL_MEM_NOVRAM) {
        return ctrlAddrArgRefuseNoVram(call, addr.offset, count, vdpDebugGetVramLayout());
    }
    if (result != CTRL_MEM_OK) {
        return ctrlReplyError(call,
                              result == CTRL_MEM_DENIED ? "revoked" : "unwritable",
                              ctrlMemErrorText(result));
    }
    echoWritten(echo, sizeof(echo), count);
    if (!wentToStorage) {
        reportBusWrite(call, echo, &addr);
    }
    else {
        ctrlTextAdd(&call->text, "wrote %s to ", echo);
        ctrlAddrDescribe(&call->text, &addr);
        if (ctrlMemUndoWhyNot() != NULL) {
            ctrlTextAdd(&call->text, "no undo: %s.\n", ctrlMemUndoWhyNot());
        }
    }
    jsonOutUInt(&call->out, "written", count);
    jsonOutBool(&call->out, "undoable", ctrlMemUndoWhyNot() == NULL);
    jsonOutInt(&call->out, "undo_depth", ctrlMemUndoDepth());
    return ctrlReplyDone(call);
}

/* Nothing was put back: the reason, naming the write when undone says which. */
static int refuseNothingUndone(CtrlCall* call, int result, const CtrlAddr* undone)
{
    char where[64] = "";

    if (result != CTRL_MEM_NOUNDO && result != CTRL_MEM_STALE &&
        result != CTRL_MEM_DENIED)
    {
        ctrlAddrPrint(undone, where, sizeof(where));
    }
    if (where[0] != 0) {
        return ctrlReplyErrorf(call, "unwritable", "%s at %s",
                               ctrlMemErrorText(result), where);
    }
    return ctrlReplyError(call,
                          result == CTRL_MEM_NOUNDO ? "nothing_to_undo" :
                          result == CTRL_MEM_STALE   ? "stale_undo" :
                          result == CTRL_MEM_DENIED  ? "revoked" : "unwritable",
                          ctrlMemErrorText(result));
}

/* Where an undo put video memory back, when the VRAM layout now puts it otherwise. */
static void tellUndoLayout(CtrlCall* call, const CtrlAddr* undone, int vramMode)
{
    char screen[32];

    if (undone->space != CTRL_SPACE_VRAM || vdpVramSameLayout(vramMode, vdpDebugGetVramLayout())) {
        return;
    }
    ctrlVramModeShortName(screen, sizeof(screen), vramMode);
    ctrlTextAdd(&call->text, "  (addresses as %s laid out video memory at the write)\n", screen);
}

int ctrlOpUndo(CtrlCall* call)
{
    int refused;
    CtrlAddr undone;
    UInt32   size = 0;
    int      vramMode = 0;
    Int32    count = CTRL_UNDO_COUNT_DEFAULT;
    Int32    done = 0;
    int      result = CTRL_MEM_OK;

    /* ctrlMemUndo may leave this untouched, and it is printed on failure. */
    memset(&undone, 0, sizeof(undone));

    count = ctrlCallInt(call, "count", count);
    if (count < CTRL_UNDO_COUNT_MIN || count > CTRL_UNDO_COUNT_MAX) {
        return ctrlReplyErrorf(call, "out_of_range", "count must be between %d and %d writes",
                               CTRL_UNDO_COUNT_MIN, CTRL_UNDO_COUNT_MAX);
    }
    if ((refused = ctrlRefuseWithoutMachine(call, NULL)) != 0) {
        return refused;
    }
    /* An empty journal needs no view to report, like a bad argument. */
    if (ctrlMemUndoDepth() == 0) {
        return refuseNothingUndone(call, CTRL_MEM_NOUNDO, &undone);
    }
    if ((refused = ctrlRefuseUnlessViewed(call)) != 0) {
        return refused;
    }
    while (done < count) {
        result = ctrlMemUndo(&call->view, &undone, &size, &vramMode);
        if (result != CTRL_MEM_OK) {
            break;
        }
        done++;
        ctrlTextAdd(&call->text, "put %u byte%s back at ", (unsigned)size,
                    size == 1 ? "" : "s");
        ctrlAddrDescribe(&call->text, &undone);
        tellUndoLayout(call, &undone, vramMode);
    }

    if (done == 0) {
        return refuseNothingUndone(call, result, &undone);
    }
    ctrlTextAdd(&call->text,
                "The bytes are restored. What the program did after reading them is not undone.\n");
    if (result != CTRL_MEM_OK && result != CTRL_MEM_NOUNDO) {
        ctrlTextAdd(&call->text, "stopped after %d: %s\n", (int)done,
                    ctrlMemErrorText(result));
    }
    else if (done < count) {
        ctrlTextAdd(&call->text, "undid %d of the %d asked for; there were no more writes "
                    "to undo\n", (int)done, (int)count);
    }
    jsonOutInt(&call->out, "undone", done);
    jsonOutInt(&call->out, "undo_depth", ctrlMemUndoDepth());
    return ctrlReplyDone(call);
}

int ctrlOpDasm(CtrlCall* call)
{
    int refused;
    CtrlAddr addr;
    CtrlAddrInfo info;
    Int32    count = CTRL_DASM_COUNT_DEFAULT;

    if ((refused = ctrlAddrArgRead(call, CTRL_ADDR_ARG_NEEDS_MACHINE, &addr)) != 0) {
        return refused;
    }
    count = ctrlCallInt(call, "count", count);
    if (count < CTRL_DASM_COUNT_MIN || count > CTRL_DASM_COUNT_MAX) {
        return ctrlReplyErrorf(call, "out_of_range", "count must be between %d and %d instructions",
                               CTRL_DASM_COUNT_MIN, CTRL_DASM_COUNT_MAX);
    }
    if ((refused = ctrlAddrArgResolve(call, &addr, &info)) != 0) {
        return refused;
    }
    if ((refused = ctrlAddrArgRefusePastEnd(call, &addr)) != 0) {
        return refused;
    }
    if ((refused = ctrlRefuseUnlessViewed(call)) != 0) {
        return refused;
    }
    ctrlDasmList(&call->text, &call->view, &addr, (int)count, ctrlCpuPc());
    return ctrlReplyDone(call);
}

/* One of "ranges": at/count. */
typedef struct {
    char     text[CTRL_AT_MAX + 1];   /* as given, for the reply */
    CtrlAddr addr;
    UInt32   count;
} RangeArg;

static int refuseRange(CtrlCall* call, const char* code, int index, const char* text,
                       const char* why)
{
    return ctrlReplyErrorf(call, code, "range %d (%s): %s. Nothing was read", index + 1, text, why);
}

/* One range from its text, which is cut at the '/'. */
static int readRange(CtrlCall* call, int index, RangeArg* range)
{
    char  at[CTRL_AT_MAX + 1];
    char  err[CTRL_ADDR_ERR_MAX];
    char* slash;

    strcpy(at, range->text);
    slash = strrchr(at, '/');
    if (slash == NULL || slash == at || !ctrlAddrReadNumber(slash + 1, &range->count)) {
        return refuseRange(call, "bad_ranges", index, range->text,
                           "a range is an address and a number of bytes, as in 0xC000/0x1000");
    }
    *slash = 0;
    if (range->count < 1 || range->count > CTRL_RANGE_BYTES_MAX) {
        snprintf(err, sizeof(err), "a range is 1 to %d bytes", CTRL_RANGE_BYTES_MAX);
        return refuseRange(call, "out_of_range", index, range->text, err);
    }
    if (!ctrlAddrArgReadText(call, at, 0, &range->addr, err, sizeof(err))) {
        return refuseRange(call, "bad_address", index, range->text, err);
    }
    return 0;
}

/* Reads "ranges"; returns 0 with how many in *count, else the refusal. */
static int readRanges(CtrlCall* call, RangeArg ranges[CTRL_RANGES_MAX], int* count)
{
    const char* text = ctrlCallText(call, "ranges");
    int refused;

    if (text == NULL || text[0] == 0) {
        return ctrlReplyErrorf(call, "missing_ranges",
                               "\"ranges\" is needed: up to %d of at/count joined with commas, as "
                               "in 0xC000/0x1000,vram:0/0x8000", CTRL_RANGES_MAX);
    }
    for (*count = 0; ; (*count)++) {
        size_t length;

        text += strspn(text, " ");
        length = strcspn(text, ",");
        if (*count == CTRL_RANGES_MAX) {
            return ctrlReplyErrorf(call, "bad_ranges", "at most %d ranges in one call; split it",
                                   CTRL_RANGES_MAX);
        }
        if (length > CTRL_AT_MAX) {
            return ctrlReplyErrorf(call, "bad_ranges", "range %d is longer than %d bytes",
                                   *count + 1, CTRL_AT_MAX);
        }
        snprintf(ranges[*count].text, sizeof(ranges[*count].text), "%.*s", (int)length, text);
        while (length > 0 && ranges[*count].text[length - 1] == ' ') {
            ranges[*count].text[--length] = 0;
        }
        if ((refused = readRange(call, *count, &ranges[*count])) != 0) {
            return refused;
        }
        text += strcspn(text, ",");
        if (*text++ == 0) {
            (*count)++;
            return 0;
        }
    }
}

/* The snapshot "snapshot" names; "" is the one with no name. Needs a view, as the emulation
** thread saves its rewind states to the same memory store. */
static int readSnapshotArg(CtrlCall* call, const char* verb, const char* done,
                           CtrlMemSource* source)
{
    const char* name = ctrlCallText(call, "snapshot");

    if (name != NULL && name[0] == 0) {
        name = NULL;
    }
    return ctrlSnapshotArgRefuse(call, ctrlMemSourceFromSnapshot(source, name), name, verb, done);
}

/* Whether a range includes 0xFFFF where the Z80 reads the subslot register, not the byte
** stored there. */
static int hasSubslotRegister(const CtrlMemSource* source, const RangeArg* ranges, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        if (ctrlMemSourceHasSubslotRegister(source, &ranges[i].addr, ranges[i].count)) {
            return 1;
        }
    }
    return 0;
}

#define SUBSLOT_REGISTER_NOTE \
    "the byte of 0xFFFF is from the RAM, not from the subslot register the Z80 reads there.\n"

/* Logs the ranges, once all of them are read. */
static void noteRanges(const RangeArg* ranges, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        ctrlMemNoteRead(&ranges[i].addr, ranges[i].count);
    }
}

static int hasVram(const RangeArg* ranges, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        if (ranges[i].addr.space == CTRL_SPACE_VRAM) {
            return 1;
        }
    }
    return 0;
}

#define RUN_PEEK 16   /* bytes of a run the reply shows */

typedef struct {
    UInt32 offset;
    UInt32 count;
    UInt8  live[RUN_PEEK];
    UInt8  saved[RUN_PEEK];
} DiffRun;

typedef struct {
    UInt32 diffBytes;
    UInt32 diffRuns;
    UInt32 firstDiff;
    UInt32 lastDiff;
    UInt32 crc;
    UInt32 savedCrc;
    int    listed;      /* how many of its runs are in the reply */
} RangeDiff;

static void compareBytes(const UInt8* live, const UInt8* saved, UInt32 count, RangeDiff* diff,
                         DiffRun* runs, int room)
{
    UInt32 i;

    memset(diff, 0, sizeof(*diff));
    diff->crc      = calcCrc32(live, (int)count);
    diff->savedCrc = calcCrc32(saved, (int)count);
    for (i = 0; i < count; i++) {
        UInt32 start = i;

        while (i < count && live[i] != saved[i]) {
            i++;
        }
        if (i == start) {
            continue;
        }
        if (diff->diffRuns++ == 0) {
            diff->firstDiff = start;
        }
        diff->lastDiff   = i - 1;
        diff->diffBytes += i - start;
        if (diff->listed < room) {
            DiffRun* run  = &runs[diff->listed++];
            UInt32   peek = i - start < RUN_PEEK ? i - start : RUN_PEEK;

            run->offset = start;
            run->count  = i - start;
            memcpy(run->live, live + start, peek);
            memcpy(run->saved, saved + start, peek);
        }
    }
}

/* Two digits a byte, the first RUN_PEEK of them. */
static void hexOf(char out[RUN_PEEK * 2 + 1], const UInt8* bytes, UInt32 count)
{
    UInt32 i;

    out[0] = 0;
    for (i = 0; i < count && i < RUN_PEEK; i++) {
        sprintf(out + i * 2, "%02X", bytes[i]);
    }
}

/* Prints the address at that offset in the range, with the segment it is in. */
static void printInRange(const RangeArg* range, UInt32 offset, char* out, int outLen)
{
    CtrlAddr addr = range->addr;

    ctrlAddrAdvance(&addr, offset);
    ctrlAddrPrint(&addr, out, outLen);
}

static void replyRun(CtrlCall* call, const RangeArg* range, const DiffRun* run)
{
    char     at[64];
    char     live[RUN_PEEK * 2 + 1];
    char     saved[RUN_PEEK * 2 + 1];

    printInRange(range, run->offset, at, sizeof(at));
    hexOf(live, run->live, run->count);
    hexOf(saved, run->saved, run->count);
    ctrlTextAdd(&call->text, "  +0x%04X  %s  %u byte%s  now %s  was %s%s\n", (unsigned)run->offset,
                at, (unsigned)run->count, run->count == 1 ? "" : "s", live, saved,
                run->count > RUN_PEEK ? "  (the first 16)" : "");
    jsonOutBeginObject(&call->out);
    jsonOutUInt(&call->out, "offset", run->offset);
    jsonOutString(&call->out, "at", at);
    jsonOutUInt(&call->out, "count", run->count);
    jsonOutString(&call->out, "live", live);
    jsonOutString(&call->out, "saved", saved);
    jsonOutEndObject(&call->out);
}

static void replyRange(CtrlCall* call, const RangeArg* range, const RangeDiff* diff,
                       const DiffRun* runs, int vdpBusy, int savedVdpBusy)
{
    int i;

    jsonOutBeginObject(&call->out);
    jsonOutString(&call->out, "at", range->text);
    jsonOutUInt(&call->out, "count", range->count);
    jsonOutBool(&call->out, "equal", diff->diffRuns == 0);
    if (range->addr.space == CTRL_SPACE_VRAM) {
        jsonOutBool(&call->out, "vdp_busy", vdpBusy);
        jsonOutBool(&call->out, "saved_vdp_busy", savedVdpBusy);
    }
    jsonOutUInt(&call->out, "diff_bytes", diff->diffBytes);
    jsonOutUInt(&call->out, "diff_runs", diff->diffRuns);
    if (diff->diffRuns == 0) {
        ctrlTextAdd(&call->text, "%s: equal (crc32 %08X)\n", range->text, (unsigned)diff->crc);
    }
    else {
        char first[64];
        char last[64];

        printInRange(range, diff->firstDiff, first, sizeof(first));
        printInRange(range, diff->lastDiff, last, sizeof(last));
        ctrlTextAdd(&call->text, "%s: %u byte%s in %u run%s, from %s to %s\n", range->text,
                    (unsigned)diff->diffBytes, diff->diffBytes == 1 ? " differs" : "s differ",
                    (unsigned)diff->diffRuns, diff->diffRuns == 1 ? "" : "s", first, last);
        jsonOutUInt(&call->out, "first_diff", diff->firstDiff);
        jsonOutUInt(&call->out, "last_diff", diff->lastDiff);
    }
    jsonOutUInt(&call->out, "crc32", diff->crc);
    jsonOutUInt(&call->out, "saved_crc32", diff->savedCrc);
    jsonOutBeginArray(&call->out, "diffs");
    for (i = 0; i < diff->listed; i++) {
        replyRun(call, range, &runs[i]);
    }
    jsonOutEndArray(&call->out);
    jsonOutEndObject(&call->out);
    if (diff->diffRuns > (UInt32)diff->listed) {
        ctrlTextAdd(&call->text, "  %u more run%s not listed; to list more, set list (at most "
                    "%d)\n", (unsigned)(diff->diffRuns - diff->listed),
                    diff->diffRuns - diff->listed == 1 ? "" : "s", CTRL_COMPARE_LIST_MAX);
    }
}

int ctrlOpMemCompare(CtrlCall* call)
{
    static RangeArg  ranges[CTRL_RANGES_MAX];
    static RangeDiff diffs[CTRL_RANGES_MAX];
    static DiffRun   runs[CTRL_COMPARE_LIST_MAX];
    CtrlMemSource liveSource;
    CtrlMemSource savedSource;
    const char* code = NULL;
    char     message[CTRL_ADDR_ERR_MAX];
    CtrlText why;
    UInt8*   bytes;
    Int32    list = ctrlCallInt(call, "list", CTRL_COMPARE_LIST_DEFAULT);
    int      count;
    int      listed = 0;
    int      equal = 1;
    int      refused;
    int      i;

    if ((refused = ctrlRefuseWithoutMachine(call, NULL)) != 0) {
        return refused;
    }
    if (!ctrlCallGiven(call, "snapshot")) {
        return ctrlReplyError(call, "missing_snapshot",
                              "\"snapshot\" is needed: the name of the snapshot to compare with, "
                              "or \"\" for the one with no name");
    }
    if (list < CTRL_COMPARE_LIST_MIN || list > CTRL_COMPARE_LIST_MAX) {
        return ctrlReplyErrorf(call, "out_of_range", "list must be between %d and %d",
                               CTRL_COMPARE_LIST_MIN, CTRL_COMPARE_LIST_MAX);
    }
    if ((refused = readRanges(call, ranges, &count)) != 0 ||
        (refused = ctrlRefuseUnlessViewed(call)) != 0 ||
        (refused = readSnapshotArg(call, "compare with", "compared", &savedSource)) != 0)
    {
        return refused;
    }
    ctrlMemSourceFromMachine(&liveSource);

    if ((bytes = (UInt8*)malloc(2 * CTRL_RANGE_BYTES_MAX)) == NULL) {
        return ctrlReplyError(call, "no_memory", "the emulator is out of memory");
    }
    ctrlTextInit(&why, message, sizeof(message));
    for (i = 0; i < count; i++) {
        UInt8* saved = bytes + CTRL_RANGE_BYTES_MAX;

        if ((code = ctrlMemSourceRead(&liveSource, &ranges[i].addr, ranges[i].count, bytes,
                                      &why)) != NULL) {
            break;
        }
        if (!ctrlMemSourceSameMapping(&liveSource, &savedSource, &ranges[i].addr, ranges[i].count,
                                      &why)) {
            code = "layout_differs";
            break;
        }
        if ((code = ctrlMemSourceRead(&savedSource, &ranges[i].addr, ranges[i].count, saved,
                                      &why)) != NULL) {
            break;
        }
        compareBytes(bytes, saved, ranges[i].count, &diffs[i], runs + listed, list - listed);
        listed += diffs[i].listed;
        equal  &= diffs[i].diffRuns == 0;
    }
    free(bytes);
    if (code != NULL) {
        return refuseRange(call, code, i, ranges[i].text, message);
    }
    noteRanges(ranges, count);

    jsonOutBool(&call->out, "equal", equal);
    jsonOutString(&call->out, "snapshot", savedSource.snapshot.name);
    jsonOutUInt(&call->out, "saved_tick", savedSource.snapshot.tick);
    jsonOutInt(&call->out, "saved_pc", savedSource.snapshot.pc);
    ctrlTextAdd(&call->text, "memory %s the snapshot%s%s taken at tick %u, PC=0x%04X:\n",
                equal ? "is equal to" : "differs from",
                savedSource.snapshot.name[0] != 0 ? " " : "", savedSource.snapshot.name,
                (unsigned)savedSource.snapshot.tick,
                (unsigned)(savedSource.snapshot.pc & 0xffff));
    jsonOutBeginArray(&call->out, "ranges");
    listed = 0;
    for (i = 0; i < count; i++) {
        replyRange(call, &ranges[i], &diffs[i], runs + listed, liveSource.vdpBusy,
                   savedSource.vdpBusy);
        listed += diffs[i].listed;
    }
    jsonOutEndArray(&call->out);
    if ((liveSource.vdpBusy || savedSource.vdpBusy) && hasVram(ranges, count)) {
        ctrlTextAdd(&call->text, "a VDP command %s, so the picture is unfinished there and can "
                    "differ for that reason alone. The steps to let it finish are in "
                    "bmsx_reference topic=mem_compare.\n",
                    !savedSource.vdpBusy ? "is running now" :
                    !liveSource.vdpBusy ? "was running when the snapshot was taken" :
                    "was running when the snapshot was taken, and one is running now");
    }
    if (hasSubslotRegister(&liveSource, ranges, count)) {
        ctrlTextAdd(&call->text, SUBSLOT_REGISTER_NOTE);
    }
    return ctrlReplyDone(call);
}

static int writeDump(CtrlCall* call, const char* path, int replace, const UInt8* bytes,
                     UInt32 size)
{
    char err[CTRL_FILE_ERROR_MAX];
    int  result = ctrlFileWrite(path, replace, bytes, size, err, sizeof(err));

    if (result == CTRL_FILE_EXISTS) {
        return ctrlReplyErrorf(call, "file_exists",
                               "%s already exists. Give a new file name, or replace=true to "
                               "overwrite it. Nothing was written", path);
    }
    if (result != CTRL_FILE_WRITTEN) {
        return ctrlReplyErrorf(call, "write_failed", "could not write %s (%s)%s", path, err,
                               result == CTRL_FILE_FAILED ? ". No file was created or changed"
                                                          : "");
    }
    return 0;
}

static int refuseDumpPath(CtrlCall* call, const char* path)
{
    if (path == NULL || path[0] == 0) {
        return ctrlReplyError(call, "missing_path",
                              "\"path\" is needed: the full path of the file to write");
    }
    if (!ctrlPathIsFull(path)) {
        return ctrlReplyErrorf(call, "bad_path",
                               "%s is not a full Windows path (C:\\... or \\\\server\\...; "
                               "\\\\?\\ and \\\\.\\ paths are not accepted). Give the full path.",
                               path);
    }
    return 0;
}

int ctrlOpMemDump(CtrlCall* call)
{
    static RangeArg  ranges[CTRL_RANGES_MAX];
    CtrlMemSource source;
    const char* path = ctrlCallText(call, "path");
    const char* code = NULL;
    char     message[CTRL_ADDR_ERR_MAX];
    CtrlText why;
    UInt8*   bytes;
    UInt32   size = 0;
    UInt32   at = 0;
    int      fromSnapshot = ctrlCallGiven(call, "snapshot");
    int      subslot;
    int      count;
    int      refused;
    int      i;

    if ((refused = ctrlRefuseWithoutMachine(call, NULL)) != 0 ||
        (refused = refuseDumpPath(call, path)) != 0 ||
        (refused = readRanges(call, ranges, &count)) != 0 ||
        (refused = ctrlRefuseUnlessViewed(call)) != 0 ||
        (fromSnapshot && (refused = readSnapshotArg(call, "read", "written", &source)) != 0))
    {
        return refused;
    }
    if (!fromSnapshot) {
        ctrlMemSourceFromMachine(&source);
    }
    for (i = 0; i < count; i++) {
        size += ranges[i].count;
    }

    /* All ranges are read first, so a refusal creates no file. */
    if ((bytes = (UInt8*)malloc(size)) == NULL) {
        return ctrlReplyError(call, "no_memory", "the emulator is out of memory");
    }
    ctrlTextInit(&why, message, sizeof(message));
    for (i = 0; i < count; i++) {
        code = ctrlMemSourceRead(&source, &ranges[i].addr, ranges[i].count, bytes + at, &why);
        if (code != NULL) {
            free(bytes);
            return refuseRange(call, code, i, ranges[i].text, message);
        }
        at += ranges[i].count;
    }
    noteRanges(ranges, count);
    subslot = hasSubslotRegister(&source, ranges, count);
    /* A slow drive or server must not keep the machine held. */
    ctrlCallReleaseView(call);
    refused = writeDump(call, path, ctrlCallBool(call, "replace", 0), bytes, size);
    ctrlActivityNoteFile(CTRL_ACT_MEMORY_SAVE, path,
                         refused == 0 ? CTRL_ACT_DONE : CTRL_ACT_FAILED);
    if (refused != 0) {
        free(bytes);
        return refused;
    }

    ctrlTextAdd(&call->text, "wrote %u bytes to %s", (unsigned)size, path);
    if (fromSnapshot) {
        ctrlTextAdd(&call->text, ", from the snapshot%s%s taken at tick %u",
                    source.snapshot.name[0] != 0 ? " " : "", source.snapshot.name,
                    (unsigned)source.snapshot.tick);
        jsonOutString(&call->out, "snapshot", source.snapshot.name);
        jsonOutUInt(&call->out, "saved_tick", source.snapshot.tick);
        jsonOutInt(&call->out, "saved_pc", source.snapshot.pc);
    }
    ctrlTextAdd(&call->text, "\n");
    jsonOutString(&call->out, "path", path);
    jsonOutUInt(&call->out, "bytes", size);
    jsonOutBeginArray(&call->out, "ranges");
    for (at = 0, i = 0; i < count; at += ranges[i].count, i++) {
        UInt32 crc = calcCrc32(bytes + at, (int)ranges[i].count);

        ctrlTextAdd(&call->text, "  file offset 0x%05X  %s  crc32 %08X\n", (unsigned)at,
                    ranges[i].text, (unsigned)crc);
        jsonOutBeginObject(&call->out);
        jsonOutString(&call->out, "at", ranges[i].text);
        jsonOutUInt(&call->out, "file_offset", at);
        jsonOutUInt(&call->out, "count", ranges[i].count);
        jsonOutUInt(&call->out, "crc32", crc);
        if (ranges[i].addr.space == CTRL_SPACE_VRAM) {
            jsonOutBool(&call->out, "vdp_busy", source.vdpBusy);
        }
        jsonOutEndObject(&call->out);
    }
    jsonOutEndArray(&call->out);
    free(bytes);
    if (source.vdpBusy && hasVram(ranges, count)) {
        ctrlTextAdd(&call->text, "a VDP command %s, so the picture written is unfinished. "
                    "The steps to let it finish are in bmsx_reference topic=mem_compare.\n",
                    fromSnapshot ? "was running when the snapshot was taken" : "is running now");
    }
    if (subslot) {
        ctrlTextAdd(&call->text, SUBSLOT_REGISTER_NOTE);
    }
    return ctrlReplyDone(call);
}
