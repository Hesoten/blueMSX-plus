/*****************************************************************************
**
** Breakpoint op handlers.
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
#include "ControlAddressArg.h"
#include "ControlClient.h"
#include "ControlBreak.h"
#include "ControlBreakCond.h"
#include "ControlExpr.h"
#include "ControlProtocol.h"
#include "Debugger.h"
#include "DebugLogpoints.h"
#include "Emulator.h"
#include <stdio.h>
#include <string.h>

/* What the resolved address names: a segment one, or a plain one at its Z80 address. */
static void breakAtOf(const CtrlAddrInfo* info, CtrlBreakCondAt* at)
{
    at->slot    = info->canonical.slot;
    at->subSlot = info->canonical.subSlot;
    at->segment = info->canonical.segment >= 0 ? (int)info->canonical.segment : -1;
    at->at      = info->canonical.segment >= 0 ? info->canonical.offset
                                               : (UInt32)info->z80Address;
}

/* Sets, with cond, or clears the breakpoint the resolved address names. Returns 0, or the
** refusal. */
static int applyBreak(CtrlCall* call, const CtrlAddrInfo* info, int setting,
                      const DbgBreakCondition* cond, const char* when)
{
    CtrlBreakCondAt at;

    if (info->canonical.segment < 0 && info->z80Address < 0) {
        return ctrlReplyErrorf(call, "paged_out",
                               "no segment is known for that address and the slot is not "
                               "paged in there, so there is no address to put a breakpoint "
                               "at%s", !setting && emulatorGetState() == EMU_RUNNING
                               ? ". " CTRL_TEXT_RUNNING_LAYOUT : "");
    }
    breakAtOf(info, &at);
    /* A segment one stops only while that segment is paged in. */
    if (setting && !ctrlBreakCondSet(&at, cond, when, ctrlCallText(call, "log"))) {
        return ctrlReplyErrorf(call, "breakpoint_limit", at.segment >= 0
                               ? "no room for another segment breakpoint"
                               : "no room for another plain breakpoint with a condition, "
                                 "skip or log; %d can have one", DBG_COND_PLAIN_MAX);
    }
    if (!setting && !ctrlBreakCondClear(&at)) {
        return ctrlReplyError(call, "not_set",
                              at.segment >= 0
                              ? "no segment breakpoint is set there, so nothing was "
                                "cleared; listing the breakpoints shows what is set"
                              : dbgHasBreakpoint((UInt16)at.at)
                              ? "the plain breakpoint there is the debugger window's own, "
                                "so nothing was cleared; it is cleared in that window"
                              : "no plain breakpoint is set there, so nothing was "
                                "cleared; listing the breakpoints shows what is set");
    }
    return 0;
}

/* The refusal of text that did not compile, with a caret under the byte (the tabs before it
** kept so that it lines up). */
static int refuseExpression(CtrlCall* call, const char* code, const char* text,
                            const CtrlExprError* error)
{
    char message[CTRL_BREAK_WHEN_MAX * 2 + 256];
    char caret[CTRL_BREAK_WHEN_MAX + 2];
    int  i;

    for (i = 0; i < error->pos && i < (int)sizeof(caret) - 2; i++) {
        caret[i] = text[i] == '\t' ? '\t' : ' ';
    }
    caret[i] = '^';
    caret[i + 1] = 0;
    snprintf(message, sizeof(message), "%s at %d\n  %s\n  %s", error->message, error->pos,
             text, caret);
    return ctrlReplyErrorAt(call, code, message, error->pos);
}

/* Reads when, skip and log into cond; *given is 0 when none asks for anything. Returns 0, or
** the refusal. */
static int readCondition(CtrlCall* call, DbgBreakCondition* cond, int* given)
{
    const char*   when = ctrlCallText(call, "when");
    const char*   log  = ctrlCallText(call, "log");
    Int64         skip = 0;
    CtrlExprError error;

    cond->opCount    = 0;
    cond->logging    = log != NULL;
    cond->logOpCount = 0;
    cond->logValues  = 0;
    if (ctrlCallInt64(call, "skip", &skip) &&
        (skip < CTRL_BREAK_SKIP_MIN || skip > CTRL_BREAK_SKIP_MAX))
    {
        return ctrlReplyErrorf(call, "out_of_range", "skip must be between %d and %d",
                               CTRL_BREAK_SKIP_MIN, CTRL_BREAK_SKIP_MAX);
    }
    cond->skip = (UInt32)skip;
    if (when != NULL && !ctrlExprCompile(when, cond, &error)) {
        return refuseExpression(call, "bad_when", when, &error);
    }
    if (log != NULL && !ctrlExprCompileList(log, cond, &error)) {
        return refuseExpression(call, "bad_log", log, &error);
    }
    *given = when != NULL || skip > 0 || log != NULL;
    return 0;
}

/* Says how the condition and skip decide a stop or a log record, and that others there
** ignore them. */
static void reportCondition(CtrlCall* call, const CtrlAddrInfo* info,
                            const DbgBreakCondition* cond, const char* when)
{
    CtrlBreakCondAt at;
    UInt32 id = 0;
    const char* log = ctrlCallText(call, "log");

    breakAtOf(info, &at);
    if (cond->logging) {
        ctrlBreakCondId(&at, &id);
        ctrlTextAdd(&call->text, "It is logpoint #%u: it does not stop at a hit, and records the "
                    "time", (unsigned)id);
        if (cond->logValues > 0) {
            ctrlTextAdd(&call->text, ", the PC and %s, in that order as 16-bit values,", log);
        }
        else {
            ctrlTextAdd(&call->text, " and the PC");
        }
    }
    if (when != NULL) {
        ctrlTextAdd(&call->text, cond->logging ? " where %s is true (not 0)"
                                               : "It stops only where %s is true (not 0)", when);
    }
    else {
        ctrlTextAdd(&call->text, cond->logging ? " every time the CPU reaches it"
                                               : "It stops every time the CPU reaches it");
    }
    if (cond->skip > 0) {
        ctrlTextAdd(&call->text, ", except the first %u time%s",
                    (unsigned)cond->skip, cond->skip == 1 ? "" : "s");
    }
    ctrlTextAdd(&call->text, ". Its hits and matches count from 0 now; list shows them.\n");
    if (cond->logging) {
        ctrlTextAdd(&call->text, "bmsx_trace op=log reads the records. The record that fills "
                    "the log to %u stops the machine there. A step records too, but never "
                    "stops. It ends with this session, at session end or when the connection is "
                    "lost and the same server does not reconnect.\n", (unsigned)DBG_LOG_STOP_AT);
        if (dbgLogIsFull()) {
            ctrlTextAdd(&call->text, "The log is full now, so its records will be lost: read "
                        "bmsx_trace op=log with clear=true first.\n");
        }
        jsonOutUInt(&call->out, "log_id", id);
    }
    if (ctrlBreakCondOthersStop(&at)) {
        ctrlTextAdd(&call->text, "The debugger window's or a plugin's own breakpoint there still "
                    "stops every time.\n");
    }
}

static void reportSegmentBreak(CtrlCall* call, const CtrlAddr* addr, const CtrlAddrInfo* info,
                               int setting)
{
    ctrlTextAdd(&call->text, "%s segment breakpoint at ", setting ? "set a" : "cleared the");
    ctrlAddrDescribe(&call->text, addr);
    if (setting && addr->space == CTRL_SPACE_CPU) {
        ctrlTextAdd(&call->text,
                    "0x%04X was pinned to seg%d of slot%d.%d, the segment paged in "
                    "there now. It fires only while seg%d is paged in, in whichever "
                    "window it is (an 8 kB mapper can show it in two), not when "
                    "another segment runs at 0x%04X.\n",
                    (unsigned)addr->offset, (int)info->canonical.segment,
                    info->canonical.slot, info->canonical.subSlot,
                    (int)info->canonical.segment, (unsigned)addr->offset);
        if (emulatorGetState() == EMU_RUNNING) {
            ctrlTextAdd(&call->text, "%s%s\n", CTRL_TEXT_RUNNING_LAYOUT, CTRL_TEXT_SET_WHILE_RUNNING);
        }
    }
    else if (setting) {
        ctrlTextAdd(&call->text, "It fires only while seg%d of slot%d.%d is paged in, in "
                    "whichever window it is.\n",
                    (int)info->canonical.segment,
                    info->canonical.slot, info->canonical.subSlot);
    }
    else if (addr->space == CTRL_SPACE_CPU) {
        ctrlTextAdd(&call->text, "Only the one on seg%d, the segment paged in there now, "
                    "was cleared; any on another segment at 0x%04X stays.\n",
                    (int)info->canonical.segment, (unsigned)addr->offset);
        if (emulatorGetState() == EMU_RUNNING) {
            ctrlTextAdd(&call->text, "%s\n", CTRL_TEXT_RUNNING_LAYOUT);
        }
    }
    jsonOutString(&call->out, "kind", "segment");
}

static void reportPlainBreak(CtrlCall* call, const CtrlAddr* addr, const CtrlAddrInfo* info,
                             int setting)
{
    ctrlTextAdd(&call->text, "%s plain breakpoint at ", setting ? "set a" : "cleared the");
    ctrlAddrDescribe(&call->text, addr);
    if (setting) {
        /* No reported segment does not prove the slot never switches, so do not claim it. */
        ctrlTextAdd(&call->text,
                    "slot%d.%d reports no segment at 0x%04X, so this is a plain "
                    "breakpoint: it fires whenever the CPU runs 0x%04X, whatever is "
                    "paged in there. It stays set after resets, state loads and cancelled calls, "
                    "until op=clear or clear_all clears it. It is also cleared when this MCP "
                    "server ends (with the conversation) or Agent Control is turned Off: at once "
                    "on a normal exit or Off, and about 5 s after a killed server or a lost "
                    "connection unless the same server reconnects.\n",
                    info->canonical.slot, info->canonical.subSlot,
                    (unsigned)info->z80Address, (unsigned)info->z80Address);
    }
    else {
        ctrlTextAdd(&call->text, "The debugger window's own breakpoint at 0x%04X, if "
                    "any, stays.\n", (unsigned)info->z80Address);
    }
    jsonOutString(&call->out, "kind", "plain");
}

static int breakOp(CtrlCall* call, int setting)
{
    int refused;
    int conditional = 0;
    CtrlAddr     addr;
    CtrlAddrInfo info;
    DbgBreakCondition cond;

    /* The next start arms the ones set here again. */
    if (!setting &&
        (refused = ctrlRefuseWithoutMachine(call, "; the breakpoints set here stay and are armed "
                                            "again when the machine starts, so clear them then, "
                                            "or use clear_all, which clears them all now")) != 0)
    {
        return refused;
    }
    if ((refused = ctrlAddrArgRead(call, CTRL_ADDR_ARG_NEEDS_MACHINE |
                                       (setting ? 0 : CTRL_ADDR_ARG_TELLS_KEPT), &addr)) != 0) {
        return refused;
    }
    if ((refused = ctrlAddrArgResolve(call, &addr, &info)) != 0) {
        return refused;
    }
    if (info.canonical.space != CTRL_SPACE_SLOT) {
        return ctrlReplyError(call, "bad_address",
                              "a breakpoint needs an address in a slot, where code can run");
    }
    if (setting && (refused = ctrlAddrArgRefusePastEnd(call, &addr)) != 0) {
        return refused;
    }
    if (setting && (refused = readCondition(call, &cond, &conditional)) != 0) {
        return refused;
    }

    refused = applyBreak(call, &info, setting, conditional ? &cond : NULL,
                         setting ? ctrlCallText(call, "when") : NULL);
    ctrlActivityNoteAt(setting ? CTRL_ACT_BREAK_SET : CTRL_ACT_BREAK_CLEAR, &info, 0, NULL,
                       refused != 0 ? CTRL_ACT_FAILED : CTRL_ACT_DONE);
    if (refused != 0) {
        return refused;
    }
    dbgLogCancelStopIfUnused();

    /* A Z80 address or a label with no bank arrives as CPU space; say what it was pinned to. */
    if (info.canonical.segment >= 0) {
        reportSegmentBreak(call, &addr, &info, setting);
    }
    else {
        reportPlainBreak(call, &addr, &info, setting);
    }
    if (conditional) {
        reportCondition(call, &info, &cond, ctrlCallText(call, "when"));
    }
    if (setting) {
        ctrlNoteSetWhileRunning(call);
    }
    return ctrlReplyDone(call);
}

int ctrlOpBpSet(CtrlCall* call)
{
    return breakOp(call, 1);
}

int ctrlOpBpClear(CtrlCall* call)
{
    return breakOp(call, 0);
}

int ctrlOpBpClearAll(CtrlCall* call)
{
    /* One more than is told, to tell whether there were more. */
    UInt16 kept[CTRL_PLAIN_LIST_MAX + 1];
    int cleared = dbgSegmentBreakpointCount();
    int plainCleared = dbgListKeptBreakpoints(kept, CTRL_PLAIN_LIST_MAX + 1);

    ctrlBreakCondClearAll();
    dbgLogCancelStopIfUnused();
    ctrlActivityNoteOn(CTRL_ACT_BREAK_CLEAR_ALL, NULL, NULL, CTRL_ACT_DONE);
    ctrlTextAdd(&call->text, "cleared %d segment breakpoint%s and ", cleared, cleared == 1 ? "" : "s");
    if (plainCleared > CTRL_PLAIN_LIST_MAX) {
        ctrlTextAdd(&call->text, "more than %d plain ones", CTRL_PLAIN_LIST_MAX);
    }
    else {
        ctrlTextAdd(&call->text, "%d plain one%s", plainCleared, plainCleared == 1 ? "" : "s");
    }
    ctrlTextAdd(&call->text, " set with bmsx_break. Plain breakpoints set in the debugger window "
                "stay.\n");
    jsonOutInt(&call->out, "cleared", cleared);
    jsonOutInt(&call->out, "plain_cleared",
               plainCleared > CTRL_PLAIN_LIST_MAX ? CTRL_PLAIN_LIST_MAX : plainCleared);
    return ctrlReplyDone(call);
}

int ctrlOpBpList(CtrlCall* call)
{
    /* One more than is printed, to tell whether there were more. */
    UInt16 plain[CTRL_PLAIN_LIST_MAX + 1];
    int plainCount = dbgListBreakpoints(plain, CTRL_PLAIN_LIST_MAX + 1);
    int segmentCount = 0;
    int i;

    for (i = 0; i < dbgSegmentBreakpointCapacity(); i++) {
        CtrlAddr     at;
        CtrlAddrInfo info;
        CtrlBreakCondAt  breakAt;
        DbgBreakCounts counts;
        int slot, subSlot, segment, offset;
        char printed[64];

        if (!dbgGetSegmentBreakpoint(i, &slot, &subSlot, &segment, &offset)) {
            continue;
        }
        memset(&at, 0, sizeof(at));
        at.space   = CTRL_SPACE_SLOT;
        at.slot    = (UInt8)slot;
        at.subSlot = (UInt8)subSlot;
        at.segment = segment;
        at.offset  = (UInt32)offset;
        ctrlAddrPrint(&at, printed, sizeof(printed));
        if (ctrlAddrResolve(&at, &info) && info.z80Address >= 0) {
            ctrlTextAdd(&call->text, "segment  %s  (paged in at z80 0x%04X now)",
                        printed, (unsigned)info.z80Address);
        }
        else {
            ctrlTextAdd(&call->text, "segment  %s  (not paged in now)", printed);
        }
        if (dbgGetSegmentBreakpointCounts(i, &counts)) {
            breakAt.slot    = slot;
            breakAt.subSlot = subSlot;
            breakAt.segment = segment;
            breakAt.at      = (UInt32)offset;
            ctrlBreakCondDescribeCounts(&call->text, &breakAt, &counts);
        }
        ctrlTextAdd(&call->text, "\n");
        segmentCount++;
    }
    for (i = 0; i < plainCount && i < CTRL_PLAIN_LIST_MAX; i++) {
        DbgBreakCounts counts;

        ctrlTextAdd(&call->text, "plain    z80 0x%04X  (whatever is paged in)", plain[i]);
        if (dbgGetKeptBreakpointCounts(plain[i], &counts)) {
            CtrlBreakCondAt breakAt;

            breakAt.slot    = 0;
            breakAt.subSlot = 0;
            breakAt.segment = -1;
            breakAt.at      = plain[i];
            ctrlBreakCondDescribeCounts(&call->text, &breakAt, &counts);
        }
        ctrlTextAdd(&call->text, "\n");
    }
    if (plainCount > CTRL_PLAIN_LIST_MAX) {
        ctrlTextAdd(&call->text, "(more than %d plain breakpoints are set; only the first %d "
                    "are listed)\n", CTRL_PLAIN_LIST_MAX, CTRL_PLAIN_LIST_MAX);
        plainCount = CTRL_PLAIN_LIST_MAX;
    }
    if (segmentCount == 0 && plainCount == 0) {
        ctrlTextAdd(&call->text, "(none)\n");
    }
    else if (plainCount > 0) {
        ctrlTextAdd(&call->text, "plain ones include the debugger window's\n");
    }
    jsonOutInt(&call->out, "segment", segmentCount);
    jsonOutInt(&call->out, "plain", plainCount);
    return ctrlReplyDone(call);
}

/* Unlike a cancelled call, which reconnects and finds them still set. */
int ctrlOpSessionEnd(CtrlCall* call)
{
    ctrlBreakDropSession();
    ctrlTextAdd(&call->text, "session ended: the plain breakpoints set with bp.set and every "
                "logpoint were cleared. Other segment breakpoints and watches stay until "
                "cleared; the log's records stay until cleared.\n");
    return ctrlReplyDone(call);
}
