/*****************************************************************************
**
** Breakpoint conditions: the breakpoints an agent sets, with their conditions' texts.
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
#include "ControlBreakCond.h"
#include "ControlAddress.h"
#include "ControlProtocol.h"
#include "DebugLogpoints.h"
#include <stdio.h>
#include <string.h>

/* Room for a when for each segment breakpoint and each plain one with a record. */
#define WHEN_TEXTS_MAX 128

/* The source text of each condition and log, which the debugger does not keep. */
typedef struct {
    int             used;
    CtrlBreakCondAt at;
    int             hasWhen;
    char            when[CTRL_BREAK_WHEN_MAX + 1];
    int             logging;
    char            log[CTRL_BREAK_WHEN_MAX + 1];
} WhenText;

static WhenText whenTexts[WHEN_TEXTS_MAX];

static int sameAt(const CtrlBreakCondAt* a, const CtrlBreakCondAt* b)
{
    return a->segment == b->segment && a->at == b->at &&
           (a->segment < 0 || (a->slot == b->slot && a->subSlot == b->subSlot));
}

static WhenText* findWhen(const CtrlBreakCondAt* at)
{
    int i;

    for (i = 0; i < WHEN_TEXTS_MAX; i++) {
        if (whenTexts[i].used && sameAt(&whenTexts[i].at, at)) {
            return &whenTexts[i];
        }
    }
    return NULL;
}

/* The counts of the breakpoint's record, if it still has one; a plugin may have cleared a
** segment one. */
static int countsOf(const CtrlBreakCondAt* at, DbgBreakCounts* counts)
{
    if (at->segment < 0) {
        return dbgGetKeptBreakpointCounts((UInt16)at->at, counts);
    }
    return dbgGetSegmentBreakpointCounts(dbgFindSegmentBreakpoint(at->slot, at->subSlot,
                                                                  at->segment, (int)at->at),
                                         counts);
}

static void keepText(char* to, const char* text)
{
    strncpy(to, text != NULL ? text : "", CTRL_BREAK_WHEN_MAX);
    to[CTRL_BREAK_WHEN_MAX] = 0;
}

static void keepWhen(const CtrlBreakCondAt* at, const char* when, const char* log)
{
    WhenText* kept = findWhen(at);
    DbgBreakCounts counts;
    int i;

    if (when == NULL && log == NULL) {
        if (kept != NULL) {
            kept->used = 0;
        }
        return;
    }
    for (i = 0; i < WHEN_TEXTS_MAX && kept == NULL; i++) {
        if (!whenTexts[i].used) {
            kept = &whenTexts[i];
        }
    }
    /* None is free: reuse one whose breakpoint was cleared elsewhere. */
    for (i = 0; i < WHEN_TEXTS_MAX && kept == NULL; i++) {
        if (!countsOf(&whenTexts[i].at, &counts)) {
            kept = &whenTexts[i];
        }
    }
    if (kept != NULL) {
        kept->used    = 1;
        kept->at      = *at;
        kept->hasWhen = when != NULL;
        kept->logging = log != NULL;
        keepText(kept->when, when);
        keepText(kept->log, log);
    }
}

void ctrlBreakCondClearPlain(void)
{
    int i;

    dbgClearKeptBreakpoints();
    for (i = 0; i < WHEN_TEXTS_MAX; i++) {
        if (whenTexts[i].at.segment < 0) {
            whenTexts[i].used = 0;
        }
    }
}

void ctrlBreakCondClearSegmentLogs(void)
{
    int i;

    dbgClearSegmentLogpoints();
    for (i = 0; i < WHEN_TEXTS_MAX; i++) {
        if (whenTexts[i].logging && whenTexts[i].at.segment >= 0) {
            whenTexts[i].used = 0;
        }
    }
}

int ctrlBreakCondId(const CtrlBreakCondAt* at, UInt32* id)
{
    DbgBreakCounts counts;

    if (!countsOf(at, &counts)) {
        return 0;
    }
    *id = counts.stamp;
    return 1;
}

int ctrlBreakCondSet(const CtrlBreakCondAt* at, const DbgBreakCondition* cond, const char* when,
                     const char* log)
{
    int set;

    if (at->segment >= 0) {
        set = dbgSetSegmentBreakpointIf(at->slot, at->subSlot, at->segment, (int)at->at, cond);
    }
    else {
        set = dbgSetKeptBreakpoint((UInt16)at->at, cond);
    }
    if (set) {
        keepWhen(at, when, log);
    }
    return set;
}

int ctrlBreakCondClear(const CtrlBreakCondAt* at)
{
    keepWhen(at, NULL, NULL);
    if (at->segment >= 0) {
        return dbgClearSegmentBreakpoint(at->slot, at->subSlot, at->segment, (int)at->at);
    }
    return dbgClearKeptBreakpoint((UInt16)at->at);
}

int ctrlBreakCondOthersStop(const CtrlBreakCondAt* at)
{
    if (at->segment < 0) {
        return dbgOtherBreakpointAt((UInt16)at->at);
    }
    return dbgSegmentBreakpointAlwaysStops(at->slot, at->subSlot, at->segment, (int)at->at);
}

void ctrlBreakCondClearAll(void)
{
    dbgClearAllSegmentBreakpoints();
    dbgClearKeptBreakpoints();
    memset(whenTexts, 0, sizeof(whenTexts));
}

static void describeAt(CtrlText* text, const CtrlBreakCondAt* at)
{
    char printed[64];

    if (at->segment < 0) {
        ctrlTextAdd(text, "0x%04X", (unsigned)at->at);
        return;
    }
    ctrlAddrPrintSegment(printed, sizeof(printed), 1, at->slot, at->subSlot, at->segment, at->at);
    ctrlTextAdd(text, "%s", printed);
}

void ctrlBreakCondDescribeCounts(CtrlText* text, const CtrlBreakCondAt* at,
                                 const DbgBreakCounts* counts)
{
    const WhenText* kept = findWhen(at);

    if (kept != NULL && kept->hasWhen) {
        ctrlTextAdd(text, "  when %s", kept->when);
    }
    if (kept != NULL && kept->logging) {
        ctrlTextAdd(text, "  log #%u: %s", (unsigned)counts->stamp,
                    kept->log[0] != 0 ? kept->log : "(no values)");
    }
    ctrlTextAdd(text, "  hits %u  matched %u  skip %u", (unsigned)counts->hits,
                (unsigned)counts->matched, (unsigned)counts->skip);
}

#define SKIPS_NAMED 4

/* Adds one whose skip has counted hits, by name for the first SKIPS_NAMED of them. */
static void addSkipUsed(CtrlText* names, const char* at, const DbgBreakCounts* counts, int* used)
{
    if (counts->skip == 0 || counts->matched == 0) {
        return;
    }
    if (*used < SKIPS_NAMED) {
        ctrlTextAdd(names, "%s%s (matched %u, skip %u)", *used > 0 ? ", " : "", at,
                    (unsigned)counts->matched, (unsigned)counts->skip);
    }
    (*used)++;
}

void ctrlBreakCondDescribeSkipsUsed(CtrlText* text, JsonOut* out)
{
    UInt16   plain[CTRL_PLAIN_LIST_MAX];
    int      plainCount = dbgListKeptBreakpoints(plain, CTRL_PLAIN_LIST_MAX);
    DbgBreakCounts counts;
    CtrlText names;
    char     nameBuffer[SKIPS_NAMED * 96];
    char     at[64];
    int      slot, subSlot, segment, offset;
    int      used = 0;
    int      i;

    ctrlTextInit(&names, nameBuffer, sizeof(nameBuffer));
    for (i = 0; i < dbgSegmentBreakpointCapacity(); i++) {
        if (dbgGetSegmentBreakpoint(i, &slot, &subSlot, &segment, &offset) &&
            dbgGetSegmentBreakpointCounts(i, &counts))
        {
            ctrlAddrPrintSegment(at, sizeof(at), 1, slot, subSlot, segment, (UInt32)offset);
            addSkipUsed(&names, at, &counts, &used);
        }
    }
    for (i = 0; i < plainCount; i++) {
        if (dbgGetKeptBreakpointCounts(plain[i], &counts)) {
            snprintf(at, sizeof(at), "0x%04X", plain[i]);
            addSkipUsed(&names, at, &counts, &used);
        }
    }
    if (used > 0) {
        ctrlTextAdd(text, "%d breakpoint%s with skip still count%s the hits from before the restore: "
                    "%s", used, used == 1 ? "" : "s", used == 1 ? "s" : "", nameBuffer);
        if (used > SKIPS_NAMED) {
            ctrlTextAdd(text, " and %d more", used - SKIPS_NAMED);
        }
        ctrlTextAdd(text, ". To count from here, set %s again.\n", used == 1 ? "it" : "them");
    }
    jsonOutInt(out, "skips_used", used);
}

void ctrlBreakCondDescribeStop(CtrlText* text, JsonOut* out, const CtrlStop* stop)
{
    const DbgBreakHit* hit = &stop->breakHit;
    const WhenText* kept;
    CtrlBreakCondAt at;
    DbgBreakCounts counts;

    if ((stop->reason != CTRL_STOP_BREAKPOINT && stop->reason != CTRL_STOP_STEP) ||
        !hit->counted)
    {
        return;
    }
    at.slot    = hit->slot;
    at.subSlot = hit->subSlot;
    at.segment = hit->segment;
    at.at      = hit->segment < 0 ? hit->address : (UInt32)hit->offset;
    /* Show the when only if the condition was not replaced since the stop. */
    kept = countsOf(&at, &counts) && counts.stamp == hit->stamp ? findWhen(&at) : NULL;

    ctrlTextAdd(text, "%sbreakpoint at ", stop->reason == CTRL_STOP_STEP ? "the step ended at the "
                                                                         : "");
    describeAt(text, &at);
    if (kept != NULL && kept->hasWhen) {
        ctrlTextAdd(text, " when %s", kept->when);
    }
    ctrlTextAdd(text, ": reached %u time%s, condition true %u time%s\n", (unsigned)hit->hits,
                hit->hits == 1 ? "" : "s", (unsigned)hit->matched, hit->matched == 1 ? "" : "s");
    if (hit->logFull) {
        ctrlTextAdd(text, "logpoint #%u filled the log to %u records, which stopped the machine "
                    "before the instruction: read bmsx_trace op=log with clear=true until more "
                    "is false, then resume\n", (unsigned)hit->logFullId,
                    (unsigned)DBG_LOG_STOP_AT);
    }
    jsonOutUInt(out, "hits", hit->hits);
    jsonOutUInt(out, "matched", hit->matched);
    if (hit->logFull) {
        jsonOutBool(out, "log_full", 1);
        jsonOutUInt(out, "log_id", hit->logFullId);
    }
}
