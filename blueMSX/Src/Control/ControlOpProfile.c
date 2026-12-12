/*****************************************************************************
**
** Profile op handlers.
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
#include "ControlProtocol.h"
#include "ControlSymbol.h"
#include "DebugProfile.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SORT_EXCL  0
#define SORT_INCL  1
#define SORT_CALLS 2

#define IRQ_SEPARATE 0
#define IRQ_MERGED   1
#define IRQ_HIDE     2

#define ROWS_FUNC 1
#define ROWS_PC   2
#define ROWS_OCC  4
#define ROWS_LOST 8

static const struct { const char* name; const char* cause; } lostKinds[DBG_PROFILE_LOST_KINDS] = {
    { "ret_redirected", "a RET to another address than its CALL left, as a BIOS inter-slot call" },
    { "unwound",        "a return address popped, not returned to" },
    { "ret_as_jump",    "a RET used as a jump, as in PUSH / RET or a BIOS inter-slot call" },
    { "ret_above_root", "the routine at \"from\" returned before \"to\" was reached" },
    { "sp_load",        "a call left by loading SP" },
    { "handler_left",   "an interrupt handler left without a return" },
    { "depth_overflow", "a call, jump or stack too deep to follow" },
    { "edited",         "PC or SP written at a stop" },
};

/* One of names, by its index; fallback when it is left out. */
static int readChoice(CtrlCall* call, const char* key, const char* const* names, int fallback,
                      int* out)
{
    const char* text = ctrlCallText(call, key);
    int i;

    *out = fallback;
    if (text == NULL) {
        return 0;
    }
    for (i = 0; names[i] != NULL; i++) {
        if (strcmp(names[i], text) == 0) {
            *out = i;
            return 0;
        }
    }
    ctrlTextAdd(&call->text, "\"%s\" takes ", key);
    for (i = 0; names[i] != NULL; i++) {
        ctrlTextAdd(&call->text, "%s%s", i == 0 ? "" : names[i + 1] == NULL ? " or " : ", ",
                    names[i]);
    }
    return ctrlReplyTextAsError(call, "bad_arg");
}

/* A bare Z80 address, as a number or as text such as 0xC000; -1 when left out. */
static int readAddress(CtrlCall* call, const char* key, int* out)
{
    const char* text = ctrlCallText(call, key);
    Int64  number = 0;
    UInt32 value  = 0;
    int    ok;

    *out = -1;
    if (!ctrlCallGiven(call, key)) {
        return 0;
    }
    if (text != NULL) {
        ok = ctrlAddrReadNumber(text, &value) && value <= 0xFFFF;
    }
    else {
        ctrlCallInt64(call, key, &number);
        ok = number >= 0 && number <= 0xFFFF;
        value = (UInt32)number;
    }
    if (!ok) {
        return ctrlReplyErrorf(call, "bad_arg", "\"%s\" takes an address as the Z80 sees it, "
                               "0x0000 to 0xFFFF, such as 0xC000", key);
    }
    *out = (int)value;
    return 0;
}

static void describeConfig(CtrlText* text, const DbgProfileConfig* cfg)
{
    if (cfg->from < 0) {
        ctrlTextAdd(text, "from the arm to the disarm");
    }
    else if (cfg->to < 0) {
        ctrlTextAdd(text, "the routine at 0x%04X up to its return (the RET counted)", cfg->from);
    }
    else {
        ctrlTextAdd(text, "from 0x%04X (counted) to 0x%04X (not counted)", cfg->from, cfg->to);
    }
    if (cfg->from >= 0) {
        ctrlTextAdd(text, cfg->perOccurrence ? ", each occurrence logged" : ", totals only");
    }
    if (cfg->until > 0) {
        ctrlTextAdd(text, ", pauses after %d occurrences", cfg->until);
    }
    ctrlTextAdd(text, "; per address: %s; a function's incl %s the interrupts that came "
                "during it\n", cfg->pcMode == DBG_PROFILE_PC_OFF ? "off" :
                cfg->pcMode == DBG_PROFILE_PC ? "each" : "16-byte blocks",
                cfg->irqInInclusive ? "includes" : "excludes");
}

int ctrlOpProfileArm(CtrlCall* call)
{
    static const char* const perNames[] = { "total", "occurrence", NULL };
    static const char* const pcNames[]  = { "off", "pc", "block16", NULL };
    DbgProfileConfig cfg;
    int untilGiven = ctrlCallGiven(call, "until");
    int refused;
    int result;

    if ((refused = readAddress(call, "from", &cfg.from)) != 0 ||
        (refused = readAddress(call, "to", &cfg.to)) != 0 ||
        (refused = readChoice(call, "per", perNames, 1, &cfg.perOccurrence)) != 0 ||
        (refused = readChoice(call, "pc", pcNames, DBG_PROFILE_PC, &cfg.pcMode)) != 0)
    {
        return refused;
    }
    if (cfg.to >= 0 && (cfg.from < 0 || cfg.from == cfg.to)) {
        return ctrlReplyError(call, "bad_arg", "\"to\" needs a \"from\" at another address: an "
                              "occurrence starts at from and ends at to. With from alone it ends "
                              "when that routine returns. With neither, the profile covers "
                              "everything up to the disarm");
    }
    cfg.until = ctrlCallInt(call, "until", 0);
    if (untilGiven && (cfg.until < CTRL_PROFILE_UNTIL_MIN || cfg.until > CTRL_PROFILE_UNTIL_MAX)) {
        return ctrlReplyErrorf(call, "out_of_range", "until must be %d to %d",
                               CTRL_PROFILE_UNTIL_MIN, CTRL_PROFILE_UNTIL_MAX);
    }
    if (untilGiven && cfg.from < 0) {
        return ctrlReplyError(call, "bad_arg", "\"until\" counts complete occurrences, so it "
                              "needs \"from\"");
    }
    if ((refused = ctrlRefuseUnlessViewed(call)) != 0) {
        return refused;
    }
    cfg.irqInInclusive = ctrlCallBool(call, "irq_in_inclusive", 0);
    result = dbgProfileArm(call->session, &cfg);
    if (result == DBG_PROFILE_NO_CPU) {
        return ctrlRefuseWithoutMachine(call, NULL);
    }
    if (result == DBG_PROFILE_NO_MEMORY) {
        return ctrlReplyError(call, "no_memory", "the profile could not be allocated");
    }
    ctrlTextAdd(&call->text, "armed, held by this connection: ");
    describeConfig(&call->text, &cfg);
    ctrlTextAdd(&call->text, "read it with bmsx_profile op=read while paused; the next arm "
                "deletes it\n");
    return ctrlReplyDone(call);
}

static double share(UInt64 part, UInt64 whole)
{
    return whole != 0 ? 100.0 * (double)part / (double)whole : 0.0;
}

/* Whole cycles. The added value corrects rounding in the sum of the parts. */
static UInt64 wholeCycles(double cycles)
{
    return (UInt64)(cycles + 0.001);
}

static int byLength(const void* a, const void* b)
{
    UInt64 la = *(const UInt64*)a;
    UInt64 lb = *(const UInt64*)b;

    return la < lb ? -1 : la > lb;
}

/* Says whether the logged lengths fall into two groups: at least two in each, the shortest
** of the upper at least 1.5 times the longest of the lower. Uses the widest such gap. */
static void addGroups(CtrlCall* call, const DbgProfile* p)
{
    static UInt64 lengths[DBG_PROFILE_OCC_LOG];
    int count = 0;
    int upper = 0;
    UInt32 i;
    int k;

    if (!p->cfg.perOccurrence) {
        ctrlTextAdd(&call->text, "lengths: not kept (per=total)\n");
        return;
    }
    for (i = 0; i < p->logged; i++) {
        if (!p->log[i].partial) {
            lengths[count++] = dbgProfileTicks(&p->log[i].sums);
        }
    }
    qsort(lengths, (size_t)count, sizeof(lengths[0]), byLength);
    for (k = 2; k <= count - 2; k++) {
        if (lengths[k] * 2 >= lengths[k - 1] * 3 &&
            (upper == 0 || lengths[k] - lengths[k - 1] > lengths[upper] - lengths[upper - 1]))
        {
            upper = k;
        }
    }
    if (upper == 0) {
        return;
    }
    ctrlTextAdd(&call->text, "lengths: %d up to %llu ticks, %d from %llu%s; read one group "
                "with occ_max_ticks or occ_min_ticks\n", upper,
                (unsigned long long)lengths[upper - 1], count - upper,
                (unsigned long long)lengths[upper],
                p->dropped > 0 ? " (of those logged)" : "");
    jsonOutUInt(&call->out, "low_count", (UInt32)upper);
    jsonOutInt64(&call->out, "low_max_ticks", (Int64)lengths[upper - 1]);
    jsonOutUInt(&call->out, "high_count", (UInt32)(count - upper));
    jsonOutInt64(&call->out, "high_min_ticks", (Int64)lengths[upper]);
}

/* All occurrences, whatever is selected. */
static void addOccurrenceText(CtrlText* text, const DbgProfile* p)
{
    if (p->count > 0) {
        ctrlTextAdd(text, "occurrences: %u complete, min %llu avg %llu max %llu sum %llu ticks",
                    p->count, (unsigned long long)p->minTicks,
                    (unsigned long long)(p->sumTicks / p->count), (unsigned long long)p->maxTicks,
                    (unsigned long long)p->sumTicks);
    }
    else {
        ctrlTextAdd(text, "occurrences: none complete");
    }
    if (p->open) {
        ctrlTextAdd(text, "; one in progress (partial), %llu ticks so far",
                    (unsigned long long)dbgProfileTicks(&p->current.sums));
    }
    ctrlTextAdd(text, "; %u restarted, %u discarded at a timeline break (%llu ticks of both, "
                "not in the tables), from_to_in_irq %u (\"from\" or \"to\" reached in an "
                "interrupt handler), %u not logged as the log was full\n", p->restarted, p->discarded,
                (unsigned long long)p->abortedTicks, p->edgeInIrq, p->dropped);
    if (p->fromHits == 0 && p->edgeInIrq == 0) {
        ctrlTextAdd(text, "\"from\" was never reached since the arm: let the machine run longer, "
                    "or check the address\n");
    }
    if (p->count == 0 && p->restarted > 0 && p->cfg.to >= 0) {
        ctrlTextAdd(text, "\"to\" was never reached, but \"from\" was reached again %u times: "
                    "check the address of \"to\"\n", p->restarted);
    }
    if (p->cfg.to < 0 && p->restarted > 0) {
        ctrlTextAdd(text, "restarted: the routine at \"from\" was called again without having "
                    "returned by RET or JP (HL), so its end is not known; arm with \"to\" "
                    "as well\n");
    }
    if (p->cfg.until > 0 && p->count >= (UInt32)p->cfg.until) {
        ctrlTextAdd(text, "until reached: %d occurrences are complete\n",
                    p->cfg.until);
    }
    if (p->count == 0 && p->edgeInIrq > 0) {
        ctrlTextAdd(text, "\"from\" or \"to\" was reached only in an interrupt handler, or after a "
                    "handler that never returned; pause in the main program and arm again\n");
    }
    if (p->gaps > 0) {
        ctrlTextAdd(text, "gaps between them: %u, sum %llu min %llu max %llu ticks; span %llu "
                    "ticks from the first start to the last end\n", p->gaps,
                    (unsigned long long)p->gapSum, (unsigned long long)p->gapMin,
                    (unsigned long long)p->gapMax, (unsigned long long)p->span);
    }
}

/* The totals up to now, whatever is selected. */
static void addOccurrenceTotals(CtrlCall* call, const DbgProfile* p)
{
    CtrlText* text = &call->text;
    JsonOut*  out  = &call->out;

    if (p->cfg.from < 0) {
        ctrlTextAdd(text, "one measurement without occurrences (no \"from\" and \"to\"); %u "
                    "discarded at a timeline break (%llu ticks, not in the tables)\n", p->discarded,
                    (unsigned long long)p->abortedTicks);
    }
    else {
        addOccurrenceText(text, p);
    }
    if (p->breaks > 0) {
        ctrlTextAdd(text, "the timeline broke %u time%s since the arm (a reset, a load, a rewind "
                    "or a step back)\n", p->breaks, p->breaks == 1 ? "" : "s");
    }

    jsonOutBool(out, "armed", p->armed);
    jsonOutBool(out, "open", p->open);
    jsonOutUInt(out, "occurrences", p->count);
    jsonOutInt64(out, "occ_min", p->count > 0 ? (Int64)p->minTicks : 0);
    jsonOutInt64(out, "occ_avg", p->count > 0 ? (Int64)(p->sumTicks / p->count) : 0);
    jsonOutInt64(out, "occ_max", (Int64)p->maxTicks);
    jsonOutInt64(out, "occ_sum", (Int64)p->sumTicks);
    jsonOutInt64(out, "open_ticks", p->open ? (Int64)dbgProfileTicks(&p->current.sums) : 0);
    if (p->cfg.from >= 0) {
        jsonOutUInt(out, "from_hits", p->fromHits);
        jsonOutBool(out, "until_reached", p->cfg.until > 0 && p->count >= (UInt32)p->cfg.until);
    }
    jsonOutUInt(out, "restarted", p->restarted);
    jsonOutUInt(out, "discarded", p->discarded);
    jsonOutInt64(out, "aborted_ticks", (Int64)p->abortedTicks);
    jsonOutUInt(out, "timeline_breaks", p->breaks);
    jsonOutUInt(out, "from_to_in_irq", p->edgeInIrq);
    jsonOutUInt(out, "not_logged", p->dropped);
    jsonOutUInt(out, "gaps", p->gaps);
    jsonOutInt64(out, "gap_sum", (Int64)p->gapSum);
    jsonOutInt64(out, "gap_min", p->gaps > 0 ? (Int64)p->gapMin : 0);
    jsonOutInt64(out, "gap_max", (Int64)p->gapMax);
    jsonOutInt64(out, "span", (Int64)p->span);
}

/* Whether "to" is in the caller, after the RET: most occurrences left the routine at "from"
** before "to" was reached. */
static int returnedBeforeTo(const DbgProfile* p, const DbgProfileTable* t, UInt32 occurrences)
{
    UInt32 left = t->sums.lost[DBG_PROFILE_LOST_RET_ABOVE_ROOT];

    return p->cfg.to >= 0 && left > 0 && left * 2 >= occurrences;
}

/* What the table covers, its totals and its losses. occurrences is the number covered. */
static void addTableTotals(CtrlCall* call, const DbgProfile* p, const DbgProfileTable* t,
                           UInt32 occurrences)
{
    static const char* const coverNames[] = { "nothing", "complete", "partial", "run" };
    static const char* const coverTexts[] = {
        "nothing yet", "the complete occurrences",
        "the partial occurrence, as none is complete", "the whole run"
    };
    const DbgProfileSums* sums = &t->sums;
    CtrlText* text = &call->text;
    JsonOut*  out  = &call->out;
    UInt64    ticks   = dbgProfileTicks(sums);
    UInt64    sumExcl = 0;
    UInt32    other   = t->rows[DBG_PROFILE_ROW_OTHER].calls;
    UInt32    lostAll = 0;
    int       returned = returnedBeforeTo(p, t, occurrences);
    int       i;

    for (i = 0; i < t->rowCount; i++) {
        sumExcl += t->rows[i].excl;
    }
    ctrlTextAdd(text, "the tables cover %s%s: total %llu ticks = rows' excl %llu + interrupt "
                "acceptance %llu\n", coverTexts[t->covers],
                t->covers != DBG_PROFILE_COVERS_RUN ? "" : p->discarded > 0 ?
                " since the timeline last broke" : p->open ? " so far" : "",
                (unsigned long long)ticks, (unsigned long long)sumExcl,
                (unsigned long long)sums->accept);
    ctrlTextAdd(text, "z80 %llu ticks (%llu cycles), r800 %llu ticks (%llu cycles); in "
                "interrupts %llu (%.1f%%, acceptance included), halted %llu\n",
                (unsigned long long)sums->modeTicks[0],
                (unsigned long long)wholeCycles(sums->cycles[0]),
                (unsigned long long)sums->modeTicks[1],
                (unsigned long long)wholeCycles(sums->cycles[1]),
                (unsigned long long)sums->irq, share(sums->irq, ticks),
                (unsigned long long)sums->halt);
    ctrlTextAdd(text, "lost track:");
    for (i = 0; i < DBG_PROFILE_LOST_KINDS; i++) {
        lostAll += sums->lost[i];
        if (sums->lost[i] != 0) {
            ctrlTextAdd(text, "%s %s %u (first at 0x%04X, then 0x%04X)", lostAll ==
                        sums->lost[i] ? "" : ",", lostKinds[i].name, sums->lost[i],
                        sums->lostPc[i], sums->lostTo[i]);
        }
    }
    ctrlTextAdd(text, lostAll == 0 ? " none\n" : "\n");
    if (returned) {
        ctrlTextAdd(text, "the routine at 0x%04X returned before \"to\" was reached: \"to\" is in "
                    "its caller, whose code is counted as well. To measure only the routine, arm "
                    "with \"from\" and no \"to\"\n", p->cfg.from);
    }
    if (other != 0) {
        ctrlTextAdd(text, "%u calls are counted in <other>, as there are more than %d "
                    "functions\n", other, DBG_PROFILE_ROWS - 2);
    }

    jsonOutString(out, "covers", coverNames[t->covers]);
    if (t->covers == DBG_PROFILE_COVERS_COMPLETE) {
        jsonOutUInt(out, "covers_occurrences", occurrences);
    }
    jsonOutBool(out, "returned_before_to", returned);
    jsonOutInt64(out, "total", (Int64)ticks);
    jsonOutInt64(out, "sum_excl", (Int64)sumExcl);
    jsonOutInt64(out, "accept", (Int64)sums->accept);
    jsonOutInt64(out, "irq_ticks", (Int64)sums->irq);
    jsonOutInt64(out, "halt_ticks", (Int64)sums->halt);
    jsonOutInt64(out, "z80_ticks", (Int64)sums->modeTicks[0]);
    jsonOutInt64(out, "r800_ticks", (Int64)sums->modeTicks[1]);
    jsonOutInt64(out, "z80_cycles", (Int64)wholeCycles(sums->cycles[0]));
    jsonOutInt64(out, "r800_cycles", (Int64)wholeCycles(sums->cycles[1]));
    jsonOutUInt(out, "stack_switches", sums->switches);
    jsonOutUInt(out, "other_calls", other);
    for (i = 0; i < DBG_PROFILE_LOST_KINDS; i++) {
        char key[32];

        snprintf(key, sizeof(key), "lost_%s", lostKinds[i].name);
        jsonOutUInt(out, key, sums->lost[i]);
    }
}

static void addState(CtrlCall* call, const DbgProfile* p)
{
    ctrlTextAdd(&call->text, p->armed ? "armed: " : "disarmed: ");
    describeConfig(&call->text, &p->cfg);
    addOccurrenceTotals(call, p);
}

static const DbgProfileTable* sorting;
static int sortKey;

static UInt64 rowKey(const DbgProfileRow* row)
{
    return sortKey == SORT_INCL ? row->incl : sortKey == SORT_CALLS ? row->calls : row->excl;
}

static int byRowKey(const void* a, const void* b)
{
    const DbgProfileRow* ra = &sorting->rows[*(const int*)a];
    const DbgProfileRow* rb = &sorting->rows[*(const int*)b];
    UInt64 ka = rowKey(ra);
    UInt64 kb = rowKey(rb);

    return ka != kb ? (ka < kb ? 1 : -1) : (int)ra->addr - (int)rb->addr;
}

/* Opens the array member key, after a comma unless it is the first. */
static void beginArray(CtrlText* json, const char* key)
{
    ctrlTextAdd(json, "%s\"%s\":[", json->length > 0 ? "," : "", key);
}

/* Adds the symbol at or before at, as paged in now, to the text after sep and to the JSON.
** Adds nothing when there is none. */
static void addName(CtrlText* text, CtrlText* json, UInt16 at, const char* sep)
{
    char name[CTRL_SYM_NAME_MAX * 2];
    char offset[16];
    CtrlSymNear near;

    if (!ctrlSymNearestPagedIn(at, &near)) {
        return;
    }
    offset[0] = 0;
    if (near.offset > 0) {
        snprintf(offset, sizeof(offset), "+0x%X", near.offset);
    }
    ctrlTextAdd(text, "%s%s%s", sep, near.name, offset);
    jsonEscape(near.name, name, sizeof(name));
    ctrlTextAdd(json, ",\"name\":\"%s%s\"", name, offset);
}

static const char* rowKindName(const DbgProfileRow* row)
{
    switch (row->kind) {
    case DBG_PROFILE_ROW_OTHER: return "other";
    case DBG_PROFILE_ROW_ROOT:  return "root";
    case DBG_PROFILE_ROW_IRQ:   return "irq";
    case DBG_PROFILE_ROW_NMI:   return "nmi";
    default:                    return "func";
    }
}

/* Lists the top rows: interrupt handlers, or with handlers 0 the rest. The text has averages
** over the occurrences, or totals when that is 0. */
static void addRows(CtrlCall* call, CtrlText* json, const DbgProfileTable* t, int top, int irqMode,
                    int handlers, const char* key, UInt32 occurrences)
{
    double over = occurrences > 0 ? (double)occurrences : 1.0;
    UInt64 ticks = dbgProfileTicks(&t->sums);
    static int order[DBG_PROFILE_ROWS];
    int count = 0;
    int shown;
    int i;

    for (i = 0; i < t->rowCount; i++) {
        const DbgProfileRow* row = &t->rows[i];
        int isHandler = row->kind == DBG_PROFILE_ROW_IRQ || row->kind == DBG_PROFILE_ROW_NMI;

        if (row->calls != 0 && (irqMode == IRQ_MERGED || isHandler == handlers)) {
            order[count++] = i;
        }
    }
    sorting = t;
    qsort(order, (size_t)count, sizeof(order[0]), byRowKey);
    shown = count < top ? count : top;
    ctrlTextAdd(&call->text, "%s, top %d of %d by %s:\n", handlers ? "interrupt handlers (incl "
                "has the acceptance)" : "functions", shown, count,
                sortKey == SORT_INCL ? "incl" : sortKey == SORT_CALLS ? "calls" : "excl");
    if (shown > 0 && occurrences > 0) {
        ctrlTextAdd(&call->text, "  averages for each of the %u occurrences\n"
                    "  address calls/occ      incl/occ      excl/occ  excl%%\n", occurrences);
    }
    else if (shown > 0) {
        ctrlTextAdd(&call->text, "  address     calls          incl          excl  excl%%\n");
    }
    beginArray(json, key);
    for (i = 0; i < shown; i++) {
        const DbgProfileRow* row = &t->rows[order[i]];

        int shared = row->inIrq && row->kind == DBG_PROFILE_ROW_FUNC;

        ctrlTextAdd(&call->text, occurrences > 0 ? "  0x%04X %9.2f %13.0f %13.0f %5.1f%%  %s%s" :
                    "  0x%04X %9.0f %13.0f %13.0f %5.1f%%  %s%s", row->addr,
                    (double)row->calls / over, (double)row->incl / over, (double)row->excl / over,
                    share(row->excl, ticks), rowKindName(row), shared ? " in_irq" : "");
        ctrlTextAdd(json, "%s{\"addr\":%u,\"calls\":%u,\"incl\":%llu,\"excl\":%llu,\"kind\":\"%s\","
                    "\"in_irq\":%s", i == 0 ? "" : ",", row->addr, row->calls,
                    (unsigned long long)row->incl, (unsigned long long)row->excl, rowKindName(row),
                    row->inIrq ? "true" : "false");
        if (row->kind != DBG_PROFILE_ROW_OTHER) {
            addName(&call->text, json, row->addr, "  ");
        }
        ctrlTextAdd(&call->text, "\n");
        ctrlTextAdd(json, "}");
    }
    ctrlTextAdd(json, "]");
}

static UInt64 blockTicks[0x10000];
static UInt32 blockCount[0x10000];

static int byTicks(const void* a, const void* b)
{
    int ia = *(const int*)a;
    int ib = *(const int*)b;

    return blockTicks[ia] != blockTicks[ib] ? (blockTicks[ia] < blockTicks[ib] ? 1 : -1) : ia - ib;
}

static void addPcs(CtrlCall* call, CtrlText* json, const DbgProfileTable* t, int step, int top)
{
    static int order[0x10000];
    int count = 0;
    int shown;
    int i;

    if (t->pcTicks == NULL) {
        ctrlTextAdd(&call->text, "per address: not recorded (pc=off)\n");
        return;
    }
    memset(blockTicks, 0, sizeof(blockTicks));
    memset(blockCount, 0, sizeof(blockCount));
    for (i = 0; i < 0x10000; i++) {
        blockTicks[i / step] += t->pcTicks[i];
        blockCount[i / step] += t->pcCount[i];
    }
    for (i = 0; i < 0x10000 / step; i++) {
        if (blockCount[i] != 0) {
            order[count++] = i;
        }
    }
    qsort(order, (size_t)count, sizeof(order[0]), byTicks);
    shown = count < top ? count : top;
    ctrlTextAdd(&call->text, "per %s, top %d of %d by ticks (totals: ticks, instructions run):\n",
                step == 1 ? "address" : "16-byte block", shown, count);
    beginArray(json, "pcs");
    for (i = 0; i < shown; i++) {
        int at = order[i] * step;

        if (step == 1) {
            ctrlTextAdd(&call->text, "  0x%04X", at);
        }
        else {
            ctrlTextAdd(&call->text, "  0x%04X-0x%04X", at, at + step - 1);
        }
        ctrlTextAdd(&call->text, " %13llu %9u %5.1f%%", (unsigned long long)blockTicks[order[i]],
                    blockCount[order[i]], share(blockTicks[order[i]], t->pcTotalTicks));
        ctrlTextAdd(json, "%s{\"addr\":%d,\"ticks\":%llu,\"count\":%u", i == 0 ? "" : ",", at,
                    (unsigned long long)blockTicks[order[i]], blockCount[order[i]]);
        addName(&call->text, json, (UInt16)at, "  ");
        ctrlTextAdd(&call->text, "\n");
        ctrlTextAdd(json, "}");
    }
    ctrlTextAdd(json, "]");
}

static void addOccurrence(CtrlText* text, CtrlText* json, const DbgProfileOcc* occ, int n,
                          int partial, int first)
{
    const DbgProfileSums* sums = &occ->sums;
    UInt64 ticks = dbgProfileTicks(sums);
    int i;

    ctrlTextAdd(text, "  #%d t=%u ticks %llu no_irq %llu irq %llu halt %llu%s:", n, occ->start,
                (unsigned long long)ticks, (unsigned long long)(ticks - sums->irq),
                (unsigned long long)sums->irq,
                (unsigned long long)sums->halt, partial ? " partial" : "");
    ctrlTextAdd(json, "%s{\"n\":%d,\"start\":%u,\"ticks\":%llu,\"irq\":%llu,\"halt\":%llu,"
                "\"partial\":%s,\"children\":[", first ? "" : ",", n, occ->start,
                (unsigned long long)ticks, (unsigned long long)sums->irq,
                (unsigned long long)sums->halt, partial ? "true" : "false");
    for (i = 0; i < occ->children; i++) {
        ctrlTextAdd(text, " 0x%04X=%llu", occ->childAddr[i], (unsigned long long)occ->childIncl[i]);
        ctrlTextAdd(json, "%s{\"addr\":%u,\"incl\":%llu}", i == 0 ? "" : ",", occ->childAddr[i],
                    (unsigned long long)occ->childIncl[i]);
    }
    ctrlTextAdd(text, occ->otherIncl != 0 ? " other=%llu\n" : "\n",
                (unsigned long long)occ->otherIncl);
    ctrlTextAdd(json, "],\"other\":%llu}", (unsigned long long)occ->otherIncl);
}

/* Each kind of loss, with the first instruction that caused it and the address run next. */
static void addLost(CtrlCall* call, CtrlText* json, const DbgProfileTable* t)
{
    const DbgProfileSums* sums = &t->sums;
    int any = 0;
    int i;

    ctrlTextAdd(&call->text, "lost track, by kind (the first instruction, and the address "
                "run next):\n");
    beginArray(json, "lost");
    for (i = 0; i < DBG_PROFILE_LOST_KINDS; i++) {
        if (sums->lost[i] == 0) {
            continue;
        }
        ctrlTextAdd(&call->text, "  %-15s %9u  0x%04X -> 0x%04X  %s\n", lostKinds[i].name,
                    sums->lost[i], sums->lostPc[i], sums->lostTo[i], lostKinds[i].cause);
        ctrlTextAdd(json, "%s{\"kind\":\"%s\",\"count\":%u,\"pc\":%u,\"to\":%u}", any ? "," : "",
                    lostKinds[i].name, sums->lost[i], sums->lostPc[i], sums->lostTo[i]);
        any = 1;
    }
    ctrlTextAdd(json, "]");
    if (!any) {
        ctrlTextAdd(&call->text, "  none\n");
    }
}

/* Lists the first top logged occurrences of those lengths, NULL for all, and the sums of the
** root's callees over all of them. */
static void addOccurrences(CtrlCall* call, CtrlText* json, const DbgProfile* p, int top,
                           const DbgProfileLengths* lengths)
{
    static UInt16 childAddr[DBG_PROFILE_ROWS];
    static UInt64 childIncl[DBG_PROFILE_ROWS];
    UInt64 other = 0;
    int    children = 0;
    int    matched = 0;
    int    shown = 0;
    UInt32 i;
    int    c;

    if (!p->cfg.perOccurrence) {
        ctrlTextAdd(&call->text, "occurrences: not logged (per=total)\n");
        return;
    }
    beginArray(json, "occ");
    ctrlTextAdd(&call->text, "occurrences, the first %d%s:\n", top,
                lengths != NULL ? " of the lengths selected" : "");
    for (i = 0; i <= p->logged; i++) {
        const DbgProfileOcc* occ = i < p->logged ? &p->log[i] : p->open ? &p->current : NULL;
        int partial = occ != NULL && (occ->partial || i == p->logged);

        if (occ == NULL || (lengths != NULL && (partial || !dbgProfileHasLength(occ, lengths)))) {
            continue;
        }
        matched++;
        if (shown < top) {
            addOccurrence(&call->text, json, occ, (int)i + 1, partial, shown == 0);
            shown++;
        }
        other += occ->otherIncl;
        for (c = 0; c < occ->children; c++) {
            int k;

            for (k = 0; k < children && childAddr[k] != occ->childAddr[c]; k++) {
            }
            if (k == children) {
                childAddr[children] = occ->childAddr[c];
                childIncl[children] = 0;
                children++;
            }
            childIncl[k] += occ->childIncl[c];
        }
    }
    ctrlTextAdd(json, "]");
    ctrlTextAdd(&call->text, "direct callees, summed over these %d (the top %d of each "
                "occurrence):", matched, DBG_PROFILE_CHILDREN);
    for (c = 0; c < children; c++) {
        ctrlTextAdd(&call->text, " 0x%04X=%llu", childAddr[c], (unsigned long long)childIncl[c]);
    }
    ctrlTextAdd(&call->text, other != 0 ? " other=%llu\n" : "\n", (unsigned long long)other);
    jsonOutUInt(&call->out, "occ_matched", (UInt32)matched);
}

/* How many occurrences are selected, and how many are missing from the tables. */
static void addSelection(CtrlCall* call, const DbgProfile* p, const DbgProfileTable* t,
                         const DbgProfileLengths* lengths)
{
    ctrlTextAdd(&call->text, "selected %u complete occurrences of %llu ticks or more%s",
                t->selected, (unsigned long long)lengths->min,
                lengths->noIrq ? " outside interrupt handlers" : "");
    if (lengths->max != (UInt64)-1) {
        ctrlTextAdd(&call->text, " and %llu or less", (unsigned long long)lengths->max);
    }
    ctrlTextAdd(&call->text, "; the tables and totals below cover only these\n");
    if (t->withoutDetail != 0) {
        ctrlTextAdd(&call->text, "%u of them, %llu ticks, are missing from the tables and totals: "
                    "their rows did not fit in the %u MB available; arm again for a shorter run\n",
                    t->withoutDetail, (unsigned long long)t->missingTicks,
                    (unsigned)(DBG_PROFILE_DETAIL >> 20));
    }
    if (t->withoutPcs != 0) {
        ctrlTextAdd(&call->text, "the addresses of %u of them are missing from the address table, "
                    "as they did not fit in the %u MB available\n", t->withoutPcs,
                    (unsigned)(DBG_PROFILE_PC_DETAIL >> 20));
    }
    if (p->dropped != 0) {
        ctrlTextAdd(&call->text, "%u later occurrences were not logged, as the log has room for "
                    "%d\n", p->dropped, DBG_PROFILE_OCC_LOG);
    }
    jsonOutUInt(&call->out, "selected", t->selected);
    jsonOutUInt(&call->out, "without_detail", t->withoutDetail);
    jsonOutInt64(&call->out, "missing_ticks", (Int64)t->missingTicks);
    jsonOutUInt(&call->out, "without_pc_detail", t->withoutPcs);
}

/* Adds the notes that apply: what the numbers do not include and where they can be wrong. */
static void addNotes(CtrlText* text, const DbgProfile* p, const DbgProfileTable* t)
{
    const DbgProfileSums* sums = &t->sums;

    if (sums->lost[DBG_PROFILE_LOST_RET_REDIRECTED] != 0 ||
        sums->lost[DBG_PROFILE_LOST_RET_AS_JUMP] != 0)
    {
        ctrlTextAdd(text, "Calls through the BIOS at 0x0030 (CALLF) and 0x001C (CALSLT) change the "
                    "return address, so they are counted as ret_redirected or ret_as_jump.\n");
    }
    if (sums->lost[DBG_PROFILE_LOST_UNWOUND] != 0) {
        ctrlTextAdd(text, "A JP (HL) to a popped return address, or up to 16 bytes after it, is "
                    "treated as a return. The first entry of a jump table directly after its CALL "
                    "may therefore have no row, and longer inline data is treated as a jump.\n");
    }
    if (sums->switches != 0) {
        ctrlTextAdd(text, "If the program switches between two stacks with unfinished calls on "
                    "both, the functions may be wrong; the lost track counts include such "
                    "cases.\n");
    }
    if (p->open && p->cfg.from >= 0) {
        ctrlTextAdd(text, "If the machine is paused exactly at \"to\", the occurrence is complete "
                    "only after it resumes.\n");
    }
    ctrlTextAdd(text, "What the numbers mean: bmsx_reference topic=profile.\n");
}

/* Reads occ_min_ticks, occ_max_ticks and occ_by. given is 0 without either limit. */
static int readLengths(CtrlCall* call, DbgProfileLengths* lengths, int* given)
{
    static const char* const byNames[] = { "ticks", "no_irq", NULL };
    int   refused = readChoice(call, "occ_by", byNames, 0, &lengths->noIrq);
    Int64 min = 0;
    Int64 max = 0;
    int   hasMin = ctrlCallInt64(call, "occ_min_ticks", &min);
    int   hasMax = ctrlCallInt64(call, "occ_max_ticks", &max);

    if (refused != 0) {
        return refused;
    }
    *given         = hasMin || hasMax;
    lengths->min   = (UInt64)min;
    lengths->max   = hasMax ? (UInt64)max : (UInt64)-1;
    if (min < 0 || max < 0 || (hasMin && hasMax && min > max)) {
        return ctrlReplyError(call, "out_of_range", "occ_min_ticks and occ_max_ticks must be 0 or "
                              "more, and min not above max");
    }
    if (lengths->noIrq && !*given) {
        return ctrlReplyError(call, "bad_arg", "\"occ_by\" selects the length that occ_min_ticks "
                              "and occ_max_ticks compare: give at least one of them");
    }
    return 0;
}

static int refuseLengths(CtrlCall* call, const DbgProfile* p)
{
    if (p->cfg.from < 0 || !p->cfg.perOccurrence) {
        return ctrlReplyError(call, "not_per_occurrence", "occ_min_ticks and occ_max_ticks select "
                              "occurrences, and this profile has none logged: arm with from "
                              "and per=occurrence");
    }
    return 0;
}

int ctrlOpProfileRead(CtrlCall* call)
{
    static const char* const sortNames[] = { "excl", "incl", "calls", NULL };
    static const char* const irqNames[]  = { "separate", "merged", "hide", NULL };
    static char jsonBuffer[CTRL_REPLY_MAX / 4];
    const DbgProfile*      p;
    const DbgProfileTable* t;
    const char* rowsText = ctrlCallText(call, "rows");
    CtrlText json;
    DbgProfileLengths lengths;
    int      lengthsGiven;
    int      top  = ctrlCallInt(call, "top", CTRL_PROFILE_TOP_DEFAULT);
    int      rows = ROWS_FUNC | ROWS_PC;
    int      irqMode;
    UInt32   covered;
    int      refused;

    if ((refused = readChoice(call, "sort", sortNames, SORT_EXCL, &sortKey)) != 0 ||
        (refused = readChoice(call, "irq", irqNames, IRQ_SEPARATE, &irqMode)) != 0 ||
        (refused = readLengths(call, &lengths, &lengthsGiven)) != 0)
    {
        return refused;
    }
    if (top < CTRL_PROFILE_TOP_MIN || top > CTRL_PROFILE_TOP_MAX) {
        return ctrlReplyErrorf(call, "out_of_range", "top must be %d to %d", CTRL_PROFILE_TOP_MIN,
                               CTRL_PROFILE_TOP_MAX);
    }
    if (rowsText != NULL) {
        const char* at = rowsText;

        rows = 0;
        while (*at != 0) {
            int length = (int)strcspn(at, ",");

            rows |= length == 4 && strncmp(at, "func", 4) == 0 ? ROWS_FUNC :
                    length == 2 && strncmp(at, "pc", 2) == 0   ? ROWS_PC :
                    length == 3 && strncmp(at, "occ", 3) == 0  ? ROWS_OCC :
                    length == 4 && strncmp(at, "lost", 4) == 0 ? ROWS_LOST : 0x100;
            at += length + (at[length] == ',');
        }
        if (rows == 0 || (rows & 0x100)) {
            return ctrlReplyError(call, "bad_arg", "\"rows\" takes func, pc, occ and lost, "
                                  "joined with commas");
        }
    }
    if ((refused = ctrlRefuseUnlessViewed(call)) != 0) {
        return refused;
    }
    p = dbgProfileGet();
    if (p == NULL) {
        return ctrlReplyError(call, "not_armed", "nothing was profiled on this machine: arm "
                              "first (op=arm)");
    }
    if (lengthsGiven && (refused = refuseLengths(call, p)) != 0) {
        return refused;
    }

    ctrlTextInit(&json, jsonBuffer, sizeof(jsonBuffer));
    addState(call, p);
    if (lengthsGiven) {
        t = dbgProfileSelect(&lengths);
        addSelection(call, p, t, &lengths);
    }
    else {
        if (p->count > 0) {
            addGroups(call, p);
        }
        t = dbgProfileTable();
    }
    covered = lengthsGiven ? t->selected - t->withoutDetail : p->count;
    addTableTotals(call, p, t, covered);
    if (rows & ROWS_FUNC) {
        addRows(call, &json, t, top, irqMode, 0, "functions", covered);
        if (irqMode == IRQ_SEPARATE) {
            addRows(call, &json, t, top, irqMode, 1, "irq_rows", covered);
        }
    }
    if (rows & ROWS_PC) {
        addPcs(call, &json, t, p->cfg.pcMode == DBG_PROFILE_PC_BLOCK16 ? 16 : 1, top);
    }
    if (rows & ROWS_OCC) {
        addOccurrences(call, &json, p, top, lengthsGiven ? &lengths : NULL);
    }
    if (rows & ROWS_LOST) {
        addLost(call, &json, t);
    }
    addNotes(&call->text, p, t);
    jsonOutRaw(&call->out, json.data, json.length);
    /* Refuse the request if the tables do not fit: do not return a partial table. */
    if (ctrlTextIsFull(&json) || ctrlTextIsFull(&call->text) || jsonOutOverflowed(&call->out)) {
        return ctrlReplyErrorf(call, "too_long", "the rows do not fit in one reply: ask for less "
                               "than top=%d, or for fewer tables with rows", top);
    }
    return ctrlReplyDone(call);
}

int ctrlOpProfileDisarm(CtrlCall* call)
{
    const DbgProfile* p;
    int refused;

    if ((refused = ctrlRefuseUnlessViewed(call)) != 0) {
        return refused;
    }
    if (!dbgProfileDisarm()) {
        return ctrlReplyError(call, "not_armed", "nothing is armed (op=arm)");
    }
    p = dbgProfileGet();
    addState(call, p);
    addTableTotals(call, p, dbgProfileTable(), p->count);
    ctrlTextAdd(&call->text, "the data stays for op=read until the next arm\n");
    return ctrlReplyDone(call);
}
