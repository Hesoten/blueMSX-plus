/*****************************************************************************
**
** Exact-cycle CPU profiler.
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
#include "DebugProfile.h"
#include "Board.h"
#include "DebugTrace.h"
#include "Emulator.h"
#include "R800.h"
#include "SlotManager.h"
#include <stdlib.h>
#include <string.h>
#include <windows.h>

/* prevPc while the CPU accepts an interrupt: those ticks belong to no row. */
#define ACCEPTING  (-1)
/* Direct callees counted one by one in an open occurrence; the rest go to other. */
#define CHILDREN_MAX 16
/* Frames reserved for interrupt handlers, for one that runs when the rest are used. */
#define IRQ_FRAMES_RESERVED 16
/* A JP (HL) up to this far past a popped return address is a return: the bytes between
** are inline arguments. */
#define INLINE_MAX 16

#define FRAME_ROOT     0
#define FRAME_CALL     1
#define FRAME_DISPATCH 2    /* a JP (HL), (IX) or (IY): ends with the frame below it */
#define FRAME_IRQ      3
#define FRAME_SWITCH   4    /* SP was set to another stack */

#define STOP_DUE 1     /* stop when no interrupt handler is running */
#define STOP_NOW 2     /* stop at once: a second interrupt came, so the first may never end */

#define CLOSE_DONE      0
#define CLOSE_RESTARTED 1
#define CLOSE_PARTIAL   2
#define CLOSE_DISCARDED 3

/* expectSp is SP after the frame returns; for a SWITCH, SP before the load, and base is SP
** after it. poppedRet is the return address that a callee of this frame popped. */
typedef struct {
    UInt64 enteredAt;
    UInt64 irqAtEntry;
    UInt16 row;
    UInt16 expectSp;
    UInt16 retAddr;
    UInt16 base;
    UInt16 poppedRet;
    UInt8  hasPopped;
    UInt8  isRepeat;        /* the interrupt came between two runs of one instruction */
    UInt8  kind;
} Frame;

/* depth: handlers on the stack. total: ticks in outermost handlers that have returned. */
typedef struct {
    int    depth;
    UInt64 total;
} IrqState;

typedef struct {
    UInt16 addr[CHILDREN_MAX];
    UInt64 incl[CHILDREN_MAX];
    int    count;
    UInt64 other;
} Children;

/* A row of one logged occurrence. */
typedef struct {
    UInt64 incl;
    UInt64 excl;
    UInt32 calls;
    UInt16 row;
    UInt8  inIrq;
} Detail;

#define DETAIL_MAX (DBG_PROFILE_DETAIL / sizeof(Detail))

/* An address of one logged occurrence. */
typedef struct {
    UInt64 ticks;
    UInt32 count;
    UInt16 pc;
} PcDetail;

#define PC_DETAIL_MAX (DBG_PROFILE_PC_DETAIL / sizeof(PcDetail))

typedef struct {
    UInt64 ticks[0x10000];
    UInt32 count[0x10000];
} PcCounts;

typedef struct {
    PcCounts done;
    PcCounts work;
    UInt16   touched[0x10000];
    int      touchedCount;
    PcDetail* detail;                   /* NULL when occurrences are not logged */
    UInt32   detailCount;
} PcStore;

/* The open occurrence is counted in work, pub.current and pc->work. They are added to done
** when it completes, and cleared when it is restarted or discarded. */
typedef struct {
    DbgProfile     pub;
    R800*          cpu;
    DbgProfileRow  done[DBG_PROFILE_ROWS];
    DbgProfileRow  work[DBG_PROFILE_ROWS];
    UInt16         touched[DBG_PROFILE_ROWS];
    int            touchedCount;
    int            rowCount;
    DbgProfileSums doneSums;
    PcStore*       pc;                  /* NULL for DBG_PROFILE_PC_OFF */
    Detail*        detail;              /* NULL when occurrences are not logged */
    UInt32         detailCount;
    DbgProfileOcc  occStore[DBG_PROFILE_OCC_LOG];
    UInt16         rowOf[2][0x10000];   /* functions, interrupt handlers; 0 for none yet */
    Frame          stack[DBG_PROFILE_DEPTH];
    int            depth;               /* frame 0 is the root, also while closed */
    int            overflow;            /* calls not followed while the stack was full */
    IrqState       irq;
    Children       children;
    int            rootReturned;        /* the routine at from has returned */
    UInt16         rootRet;             /* its return address, if it was called */
    int            stopDue;             /* STOP_DUE or STOP_NOW once until is reached, else 0 */
    /* At the last boundary. clock includes the ticks outside occurrences. */
    int            started;
    int            synced;
    int            partlyCharged;       /* part of the instruction at prevPc is charged */
    int            prevPc;
    UInt16         prevSp;
    int            prevMode;
    UInt32         prevFrequency;
    UInt32         prevJumps;
    int            ticksPerCycle[2];
    UInt64         cycledTicks[2];      /* modeTicks already in the occurrence's cycles */
    UInt32         prevTime;
    UInt64         clock;
    UInt32         timeline;
    int            isRepeat;            /* the instruction at PC is the one that just ran */
    int            irqPending;          /* the next boundary is a handler's first instruction */
    UInt16         irqReturn;
    UInt64         irqAt;
    int            edited;              /* PC or SP written at the last stop */
    int            parked;
    UInt16         parkPc;
    UInt16         parkSp;
    int            openedAny;
    int            gapOpen;             /* the last one completed; a gap until the next */
    int            hasGap;              /* gap is the one before the open occurrence, */
    UInt64         gap;                 /* added to the totals when that one ends */
    UInt64         firstOpen;
    UInt64         lastClose;
} Profile;

/* prof is replaced only while the CPU is parked or destroyed. lock protects armCb, prof and
** owner, as a session can close while another thread changes the machine. */
static Profile*        prof;
static const void*     owner;
static DbgProfileArmCb armCb;
static SRWLOCK         lock = SRWLOCK_INIT;

static DbgProfileTable table;
static PcCounts        selectedPcs;

static void release(Profile* p)
{
    if (p != NULL) {
        if (p->pc != NULL) {
            free(p->pc->detail);
        }
        free(p->pc);
        free(p->detail);
        free(p);
    }
}

static UInt16 peekWord(UInt16 at)
{
    return (UInt16)(slotPeek(NULL, at) | slotPeek(NULL, (UInt16)(at + 1)) << 8);
}

/* Counts a loss caused by the instruction at prevPc; to is the address run next. */
static void countLoss(Profile* p, int kind, UInt16 to)
{
    DbgProfileSums* sums = &p->pub.current.sums;

    if (p->pub.open && sums->lost[kind]++ == 0) {
        sums->lostPc[kind] = (UInt16)p->prevPc;
        sums->lostTo[kind] = to;
    }
}

static UInt16 rowFor(Profile* p, int kind, UInt16 addr)
{
    int    irq = kind == DBG_PROFILE_ROW_IRQ || kind == DBG_PROFILE_ROW_NMI;
    UInt16 row = p->rowOf[irq][addr];

    if (row == 0) {
        if (p->rowCount == DBG_PROFILE_ROWS) {
            return DBG_PROFILE_ROW_OTHER;
        }
        row = (UInt16)p->rowCount++;
        p->rowOf[irq][addr] = row;
        p->done[row].addr = addr;
        p->done[row].kind = (UInt8)kind;
    }
    return row;
}

static void enterRow(Profile* p, UInt16 id, int inIrq)
{
    DbgProfileRow* row = &p->work[id];

    if (row->calls++ == 0) {
        p->touched[p->touchedCount++] = id;
    }
    row->active++;
    row->inIrq |= (UInt8)inIrq;
}

/* Rows are counted only while an occurrence is open. Otherwise the frames are kept only to
** know whether from or to is reached inside an interrupt handler. */
static Frame* push(Profile* p, int kind, int rowKind, UInt16 addr, UInt16 expectSp, UInt16 retAddr)
{
    Frame* f;

    if (p->depth >= DBG_PROFILE_DEPTH - (kind == FRAME_IRQ ? 0 : IRQ_FRAMES_RESERVED)) {
        countLoss(p, DBG_PROFILE_LOST_DEPTH_OVERFLOW, addr);
        p->overflow += kind == FRAME_CALL;
        return NULL;
    }
    f = &p->stack[p->depth];
    f->kind       = (UInt8)kind;
    f->expectSp   = expectSp;
    f->retAddr    = retAddr;
    f->hasPopped  = 0;
    f->isRepeat   = (UInt8)p->isRepeat;
    f->enteredAt  = p->clock;
    f->irqAtEntry = p->irq.total;
    f->row        = p->stack[p->depth - 1].row;
    p->irq.depth += kind == FRAME_IRQ;
    if (kind != FRAME_SWITCH && p->pub.open) {
        f->row = rowFor(p, rowKind, addr);
        enterRow(p, f->row, p->irq.depth > 0);
    }
    p->depth++;
    return f;
}

static void addChild(Children* c, UInt16 addr, UInt64 incl)
{
    int i;

    for (i = 0; i < c->count && c->addr[i] != addr; i++) {
    }
    if (i == c->count) {
        if (i == CHILDREN_MAX) {
            c->other += incl;
            return;
        }
        c->addr[i] = addr;
        c->incl[i] = 0;
        c->count++;
    }
    c->incl[i] += incl;
}

/* The state of the handlers, with an acceptance in progress counted up to now. */
static IrqState irqNow(const Profile* p)
{
    IrqState irq = p->irq;

    if (p->irqPending && irq.depth == 0) {
        irq.total += p->clock - p->irqAt;
    }
    return irq;
}

/* Ends the top frame, at index at, and adds its incl to rows, irq and children. These are
** the profile's own or, for a read, copies. */
static void leave(const Profile* p, int at, IrqState* irq, DbgProfileRow* rows, Children* children)
{
    const Frame* f = &p->stack[at];
    UInt64 incl = p->clock - f->enteredAt;

    if (f->kind == FRAME_IRQ) {
        if (--irq->depth == 0) {
            irq->total += incl;
        }
    }
    else if (!p->pub.cfg.irqInInclusive) {
        incl -= irq->total - f->irqAtEntry;
    }
    if (f->kind == FRAME_SWITCH || !p->pub.open) {
        return;
    }
    if (--rows[f->row].active == 0) {
        rows[f->row].incl += incl;
    }
    if (at == 0 || f->kind == FRAME_IRQ) {
        return;
    }
    while (--at > 0 && p->stack[at].kind == FRAME_SWITCH) {
    }
    if (at == 0) {
        addChild(children, p->done[f->row].addr, incl);
    }
}

static void pop(Profile* p)
{
    p->depth--;
    leave(p, p->depth, &p->irq, p->work, &p->children);
}

static void setRoot(Profile* p, UInt16 sp)
{
    Frame* root = &p->stack[0];

    p->depth         = 1;
    p->irq.depth     = 0;
    p->overflow      = 0;
    root->kind       = FRAME_ROOT;
    root->row        = DBG_PROFILE_ROW_ROOT;
    root->expectSp   = (UInt16)(sp + 2);
    root->retAddr    = 0;
    root->hasPopped  = 0;
    root->enteredAt  = p->clock;
    root->irqAtEntry = p->irq.total;
}

static int endsAtReturn(const Profile* p)
{
    return p->pub.cfg.from >= 0 && p->pub.cfg.to < 0;
}

/* Whether the return address of the routine at from is off the stack. The routine may have
** popped it only to read arguments, so this alone does not end the occurrence. */
static int aboveRoot(const Profile* p, UInt16 sp)
{
    return p->depth == 1 && (Int16)(sp - p->stack[0].expectSp) >= 0;
}

/* The routine at from ends with this RET or JP (HL). It is counted as a loss when pc is not
** the return address or just past the inline arguments there. */
static void leaveRoot(Profile* p, UInt16 pc, int loss)
{
    p->rootReturned = 1;
    if ((UInt16)(pc - p->rootRet) > INLINE_MAX) {
        countLoss(p, loss, pc);
    }
}

/* Pops the frames whose return address is below SP, down to the newest SWITCH, and checks
** the root when none is left. loss is the kind for a call that did not return. Returns the
** number of frames popped, plus one if SP is above the root. */
static int unwind(Profile* p, UInt16 sp, UInt16 pc, int ret, int loss)
{
    int gone = 0;

    while (p->depth > 1) {
        Frame* f = &p->stack[p->depth - 1];
        int returned = ret && sp == f->expectSp;

        if (f->kind == FRAME_SWITCH || (Int16)(sp - f->expectSp) < 0) {
            break;
        }
        if (f->kind != FRAME_DISPATCH) {
            if (!returned) {
                countLoss(p, f->kind == FRAME_IRQ ? DBG_PROFILE_LOST_HANDLER_LEFT : loss, pc);
            }
            else if (pc != f->retAddr) {
                countLoss(p, DBG_PROFILE_LOST_RET_REDIRECTED, pc);
            }
            else if (f->kind == FRAME_IRQ) {
                p->isRepeat = f->isRepeat;
            }
            gone++;
        }
        pop(p);
        if (f->kind == FRAME_CALL) {
            /* The calls that did not fit were made below this frame, so they ended too. */
            p->overflow = 0;
            if (!returned && loss == DBG_PROFILE_LOST_UNWOUND) {
                p->stack[p->depth - 1].poppedRet = f->retAddr;
                p->stack[p->depth - 1].hasPopped = 1;
            }
        }
    }
    if (!aboveRoot(p, sp)) {
        return gone;
    }
    if (!endsAtReturn(p)) {
        if (ret) {
            countLoss(p, DBG_PROFILE_LOST_RET_ABOVE_ROOT, pc);
        }
        p->stack[0].expectSp = (UInt16)(sp + 2);
    }
    else if (ret && gone == 0) {
        leaveRoot(p, pc, DBG_PROFILE_LOST_RET_REDIRECTED);
    }
    return gone + 1;
}

static void popCountingLoss(Profile* p, UInt16 pc)
{
    int kind = p->stack[p->depth - 1].kind;

    if (kind == FRAME_IRQ) {
        countLoss(p, DBG_PROFILE_LOST_HANDLER_LEFT, pc);
    }
    else if (kind == FRAME_CALL) {
        countLoss(p, DBG_PROFILE_LOST_SP_LOAD, pc);
    }
    pop(p);
}

/* The highest SP of the stack that the frame at index at is on. */
static UInt16 stackTop(const Profile* p, int at)
{
    while (at > 0 && p->stack[at].kind != FRAME_SWITCH) {
        at--;
    }
    return at > 0 ? p->stack[at].base : p->stack[0].expectSp;
}

/* SP was raised within its stack. If an interrupt handler was left this way and SP is the
** base an earlier handler loaded, that one was left for good too: its frames are popped. */
static void raiseSp(Profile* p, UInt16 pc, UInt16 sp)
{
    int before = p->irq.depth;
    Frame* top;

    unwind(p, sp, pc, 0, DBG_PROFILE_LOST_SP_LOAD);
    top = &p->stack[p->depth - 1];
    if (p->irq.depth < before && top->kind == FRAME_SWITCH && top->base == sp) {
        while (p->irq.depth > 0) {
            popCountingLoss(p, pc);
        }
        unwind(p, sp, pc, 0, DBG_PROFILE_LOST_SP_LOAD);
    }
}

/* Finds the SWITCH whose old stack contains sp, 0 for none. exact: sp is the SP saved there.
** Else sp may be higher, and the search ends at the newest interrupt handler. */
static int switchBack(const Profile* p, UInt16 sp, int exact)
{
    int i;

    for (i = p->depth - 1; i >= 1; i--) {
        const Frame* f = &p->stack[i];

        if (f->kind == FRAME_SWITCH && (exact ? sp == f->expectSp :
                                        sp > f->expectSp && sp <= stackTop(p, i - 1)))
        {
            return i;
        }
        if (!exact && f->kind == FRAME_IRQ) {
            break;
        }
    }
    return 0;
}

/* Where a load set SP. */
#define LOAD_SAME_STACK 0   /* higher on the stack in use */
#define LOAD_OLD_SP     1   /* the SP saved when an earlier stack was left */
#define LOAD_OLD_STACK  2   /* higher than that SP, on the same earlier stack */
#define LOAD_NEW_STACK  3   /* none of these */

/* sameCpu is 0 when the CPUs were switched, which also replaces SP. */
static int loadKind(const Profile* p, UInt16 sp, int sameCpu, int* back)
{
    *back = switchBack(p, sp, 1);
    if (*back > 0) {
        return LOAD_OLD_SP;
    }
    if (!sameCpu) {
        return LOAD_NEW_STACK;
    }
    if (sp > p->prevSp && sp <= stackTop(p, p->depth - 1)) {
        return LOAD_SAME_STACK;
    }
    *back = switchBack(p, sp, 0);
    return *back > 0 ? LOAD_OLD_STACK : LOAD_NEW_STACK;
}

static void loadSp(Profile* p, UInt16 pc, UInt16 sp, int sameCpu)
{
    Frame* top = &p->stack[p->depth - 1];
    int back;
    int kind = loadKind(p, sp, sameCpu, &back);

    if (kind == LOAD_SAME_STACK) {
        raiseSp(p, pc, sp);
        return;
    }
    p->pub.current.sums.switches += p->pub.open;
    if (back > 0) {
        while (p->depth > back) {
            popCountingLoss(p, pc);
        }
        if (kind == LOAD_OLD_STACK) {
            raiseSp(p, pc, sp);
        }
    }
    else if (top->kind == FRAME_SWITCH) {
        /* No call was made on the previous stack, so its frame is reused. */
        top->base = sp;
    }
    else {
        Frame* f = push(p, FRAME_SWITCH, 0, pc, p->prevSp, 0);

        if (f != NULL) {
            f->base = sp;
        }
    }
}

/* A JP (HL) gets a frame that ends with the one below it. The next JP (HL) reuses that
** frame, so a loop of them does not fill the stack. */
static void dispatch(Profile* p, UInt16 pc)
{
    Frame* top = &p->stack[p->depth - 1];
    UInt16 expectSp = top->expectSp;
    UInt16 retAddr  = top->retAddr;

    if (top->kind == FRAME_SWITCH) {
        return;
    }
    if (endsAtReturn(p) && aboveRoot(p, p->cpu->regs.SP.W)) {
        leaveRoot(p, pc, DBG_PROFILE_LOST_UNWOUND);
        return;
    }
    /* To a return address just popped, or past its inline arguments: a return. */
    if (top->hasPopped) {
        top->hasPopped = 0;
        if ((UInt16)(pc - top->poppedRet) <= INLINE_MAX) {
            return;
        }
    }
    if (top->kind == FRAME_DISPATCH) {
        pop(p);
    }
    push(p, FRAME_DISPATCH, DBG_PROFILE_ROW_FUNC, pc, expectSp, retAddr);
}

/* Updates the frames for the instruction that just ran, from SP and the core's flags. */
static void followStack(Profile* p, UInt16 pc, UInt16 sp)
{
    R800* cpu   = p->cpu;
    Int16 delta = (Int16)(sp - p->prevSp);

    if ((int)cpu->cpuMode != p->prevMode) {
        if (delta != 0) {
            loadSp(p, pc, sp, 0);
        }
    }
    else if (cpu->callPenalty && delta == -2) {
        push(p, FRAME_CALL, DBG_PROFILE_ROW_FUNC, pc, (UInt16)(sp + 2),
             peekWord(sp));
    }
    else if (cpu->retTaken && delta == 2) {
        if (unwind(p, sp, pc, 1, DBG_PROFILE_LOST_UNWOUND) == 0) {
            if (p->overflow > 0) {
                p->overflow--;
            }
            else {
                countLoss(p, DBG_PROFILE_LOST_RET_AS_JUMP, pc);
            }
        }
    }
    else if (delta > 2 || delta < -2) {
        loadSp(p, pc, sp, 1);
    }
    else if (delta > 0) {
        unwind(p, sp, pc, 0, DBG_PROFILE_LOST_UNWOUND);
    }
    else if (delta == 0 && cpu->registerJumps != p->prevJumps) {
        dispatch(p, pc);
    }
}

/* Adds the ticks of the instruction at prevPc, or of an acceptance, to the counts. */
static void charge(Profile* p, UInt32 ticks)
{
    DbgProfileSums* sums = &p->pub.current.sums;

    p->clock += ticks;
    if (!p->pub.open) {
        return;
    }
    sums->modeTicks[p->prevMode == CPU_R800] += ticks;
    if (p->prevPc == ACCEPTING) {
        sums->accept += ticks;
    }
    else {
        p->work[p->stack[p->depth - 1].row].excl += ticks;
        if (p->pc != NULL) {
            PcCounts* work = &p->pc->work;

            if (!p->partlyCharged && work->count[p->prevPc]++ == 0) {
                p->pc->touched[p->pc->touchedCount++] = (UInt16)p->prevPc;
            }
            work->ticks[p->prevPc] += ticks;
        }
        if (p->cpu->regs.halt) {
            sums->halt += ticks;
        }
    }
    if (p->prevPc == ACCEPTING || p->irq.depth > 0) {
        sums->irq += ticks;
    }
}

/* Adds the cycles of the ticks since the last call, at the clock rate of that time. */
static void addCycles(const Profile* p, DbgProfileSums* sums)
{
    int mode;

    for (mode = 0; mode < 2; mode++) {
        if (p->ticksPerCycle[mode] > 0) {
            sums->cycles[mode] += (double)(sums->modeTicks[mode] - p->cycledTicks[mode]) /
                                  p->ticksPerCycle[mode];
        }
    }
}

UInt64 dbgProfileTicks(const DbgProfileSums* sums)
{
    return sums->modeTicks[0] + sums->modeTicks[1];
}

static void addSums(DbgProfileSums* to, const DbgProfileSums* add)
{
    int i;

    to->accept   += add->accept;
    to->irq      += add->irq;
    to->halt     += add->halt;
    to->switches += add->switches;
    for (i = 0; i < 2; i++) {
        to->modeTicks[i] += add->modeTicks[i];
        to->cycles[i]    += add->cycles[i];
    }
    for (i = 0; i < DBG_PROFILE_LOST_KINDS; i++) {
        if (to->lost[i] == 0) {
            to->lostPc[i] = add->lostPc[i];
            to->lostTo[i] = add->lostTo[i];
        }
        to->lost[i] += add->lost[i];
    }
}

static void addDetail(DbgProfileRow* rows, const Detail* add)
{
    DbgProfileRow* row = &rows[add->row];

    row->incl  += add->incl;
    row->excl  += add->excl;
    row->calls += add->calls;
    row->inIrq |= add->inIrq;
}

static void foldChildren(const Children* c, DbgProfileOcc* occ)
{
    int kept = 0;
    int i;

    occ->otherIncl = c->other;
    for (i = 0; i < c->count; i++) {
        int at = kept;

        while (at > 0 && occ->childIncl[at - 1] < c->incl[i]) {
            at--;
        }
        if (at == DBG_PROFILE_CHILDREN) {
            occ->otherIncl += c->incl[i];
            continue;
        }
        if (kept == DBG_PROFILE_CHILDREN) {
            occ->otherIncl += occ->childIncl[kept - 1];
            kept--;
        }
        memmove(&occ->childIncl[at + 1], &occ->childIncl[at], (kept - at) * sizeof(UInt64));
        memmove(&occ->childAddr[at + 1], &occ->childAddr[at], (kept - at) * sizeof(UInt16));
        occ->childIncl[at] = c->incl[i];
        occ->childAddr[at] = c->addr[i];
        kept++;
    }
    occ->children = (UInt8)kept;
}

static void addPc(PcCounts* to, const PcDetail* add)
{
    to->ticks[add->pc] += add->ticks;
    to->count[add->pc] += add->count;
}

/* Clears work, after adding it to done if keep is set, and to the details if asked. */
static void flushWork(Profile* p, int keep, int detailed, int pcDetailed)
{
    int i;

    for (i = 0; i < p->touchedCount; i++) {
        DbgProfileRow* work = &p->work[p->touched[i]];

        if (keep) {
            Detail detail = { work->incl, work->excl, work->calls, p->touched[i], work->inIrq };

            addDetail(p->done, &detail);
            if (detailed) {
                p->detail[p->detailCount++] = detail;
            }
        }
        memset(work, 0, sizeof(*work));
    }
    p->touchedCount = 0;
    if (p->pc != NULL) {
        for (i = 0; i < p->pc->touchedCount; i++) {
            UInt16 pc = p->pc->touched[i];

            if (keep) {
                PcDetail detail = { p->pc->work.ticks[pc], p->pc->work.count[pc], pc };

                addPc(&p->pc->done, &detail);
                if (pcDetailed) {
                    p->pc->detail[p->pc->detailCount++] = detail;
                }
            }
            p->pc->work.ticks[pc] = 0;
            p->pc->work.count[pc] = 0;
        }
        p->pc->touchedCount = 0;
    }
}

static void openOccurrence(Profile* p, UInt16 pc, UInt16 sp)
{
    DbgProfile* pub = &p->pub;

    p->hasGap = p->gapOpen;
    p->gap    = p->clock - p->lastClose;
    if (!p->openedAny) {
        p->openedAny = 1;
        p->firstOpen = p->clock;
    }
    p->gapOpen = 0;
    memset(&pub->current, 0, sizeof(pub->current));
    memset(&p->children, 0, sizeof(p->children));
    memset(p->cycledTicks, 0, sizeof(p->cycledTicks));
    pub->current.start = p->cpu->systemTime;
    pub->open = 1;
    p->rootReturned = 0;
    p->rootRet  = peekWord(sp);
    setRoot(p, sp);
    p->done[DBG_PROFILE_ROW_ROOT].addr = pc;
    enterRow(p, DBG_PROFILE_ROW_ROOT, 0);
}

/* An occurrence completed or was restarted: counts the gap before it and extends span. */
static void endSpan(Profile* p)
{
    DbgProfile* pub = &p->pub;

    if (p->hasGap) {
        p->hasGap = 0;
        pub->gaps++;
        pub->gapSum += p->gap;
        pub->gapMin = p->gap < pub->gapMin ? p->gap : pub->gapMin;
        pub->gapMax = p->gap > pub->gapMax ? p->gap : pub->gapMax;
    }
    pub->span = p->clock - p->firstOpen;
}

static void closeOccurrence(Profile* p, int how, UInt16 sp)
{
    DbgProfile* pub = &p->pub;
    DbgProfileOcc* occ = &pub->current;
    int logs = pub->cfg.perOccurrence && pub->logged < DBG_PROFILE_OCC_LOG;

    p->irq = irqNow(p);
    while (p->depth > 0) {
        pop(p);
    }
    pub->open = 0;
    setRoot(p, sp);
    if (how == CLOSE_DISCARDED || how == CLOSE_RESTARTED) {
        pub->discarded    += how == CLOSE_DISCARDED;
        pub->restarted    += how == CLOSE_RESTARTED;
        if (how == CLOSE_RESTARTED) {
            endSpan(p);
        }
        pub->abortedTicks += dbgProfileTicks(&occ->sums);
        flushWork(p, 0, 0, 0);
        return;
    }
    addCycles(p, &occ->sums);
    foldChildren(&p->children, occ);
    occ->partial = how == CLOSE_PARTIAL;
    if (how == CLOSE_DONE) {
        UInt64 ticks = dbgProfileTicks(&occ->sums);
        int    fits  = logs && p->detailCount + p->touchedCount <= DETAIL_MAX;
        int    pcs   = logs && p->pc != NULL ? p->pc->touchedCount : 0;

        if (pcs > 0 && p->pc->detailCount + pcs > PC_DETAIL_MAX) {
            pcs = 0;
        }

        p->gapOpen   = 1;
        p->lastClose = p->clock;
        endSpan(p);
        pub->count++;
        pub->sumTicks += ticks;
        pub->minTicks = ticks < pub->minTicks ? ticks : pub->minTicks;
        pub->maxTicks = ticks > pub->maxTicks ? ticks : pub->maxTicks;
        pub->dropped += pub->cfg.perOccurrence && !logs;
        addSums(&p->doneSums, &occ->sums);
        occ->firstDetail = p->detailCount;
        occ->details     = fits ? (UInt32)p->touchedCount : 0;
        occ->firstPc     = pcs > 0 ? p->pc->detailCount : 0;
        occ->pcs         = (UInt32)pcs;
        flushWork(p, 1, fits, pcs > 0);
        if (pub->count == (UInt32)pub->cfg.until) {
            p->stopDue = STOP_DUE;
        }
    }
    if (logs) {
        pub->log[pub->logged++] = *occ;
    }
}

/* Completes the occurrence if the routine at from has returned. */
static void closeReturned(Profile* p)
{
    if (p->pub.open && p->rootReturned) {
        closeOccurrence(p, CLOSE_DONE, p->cpu->regs.SP.W);
    }
}

/* Whether from was reached inside the open occurrence: by a loop in the routine, or by a call
** to itself. A call with SP at or above the SP of the first one is a new occurrence, as the
** routine was left without a return. */
static int insideRoutine(const Profile* p, UInt16 sp)
{
    const Frame* top = &p->stack[p->depth - 1];
    UInt16 expectSp  = p->stack[0].expectSp;

    return (UInt16)(sp + 2) <= expectSp &&
           (top->kind != FRAME_CALL || top->expectSp < expectSp);
}

/* Opens and closes occurrences at a boundary; from and to are ignored in handlers. */
static void updateOccurrence(Profile* p)
{
    const DbgProfileConfig* cfg = &p->pub.cfg;
    UInt16 pc = p->cpu->regs.PC.W;
    UInt16 sp = p->cpu->regs.SP.W;

    if (cfg->from < 0) {
        if (!p->pub.open) {
            openOccurrence(p, pc, sp);
        }
        return;
    }
    closeReturned(p);
    if (pc != cfg->to && pc != cfg->from) {
        return;
    }
    if (p->irq.depth > 0) {
        p->pub.edgeInIrq += pc == cfg->from || p->pub.open;
        return;
    }
    if (pc == cfg->to) {
        if (p->pub.open) {
            closeOccurrence(p, CLOSE_DONE, sp);
        }
        return;
    }
    /* A block instruction or a HALT at from runs again; this is not a new arrival. */
    if (p->isRepeat && p->pub.open) {
        return;
    }
    p->pub.fromHits++;
    if (p->pub.open && endsAtReturn(p) && insideRoutine(p, sp)) {
        return;
    }
    if (p->pub.open) {
        closeOccurrence(p, CLOSE_RESTARTED, sp);
    }
    openOccurrence(p, pc, sp);
}

static void saveBoundaryState(Profile* p)
{
    R800*  cpu = p->cpu;
    int    mode = cpu->cpuMode == CPU_R800;
    UInt32 frequency = mode ? cpu->frequencyR800 : cpu->frequencyZ80;

    p->prevPc    = cpu->regs.PC.W;
    p->prevSp    = cpu->regs.SP.W;
    p->prevTime  = cpu->systemTime;
    p->prevJumps = cpu->registerJumps;
    p->partlyCharged = 0;
    p->edited    = 0;
    if (p->prevMode != (int)cpu->cpuMode || p->prevFrequency != frequency) {
        addCycles(p, &p->pub.current.sums);
        memcpy(p->cycledTicks, p->pub.current.sums.modeTicks, sizeof(p->cycledTicks));
        p->ticksPerCycle[mode] = r800TicksPerCycle(cpu, cpu->cpuMode);
        p->prevFrequency = frequency;
        p->prevMode = (int)cpu->cpuMode;
    }
}

/* 0 while a step back or a rewind replays the program. */
static int canCount(void)
{
    return !emulatorDropsStops() && !boardIsSkippingSync();
}

static int isSynced(const Profile* p)
{
    return p->synced && p->timeline == debugTraceTimeline();
}

/* Calling this after a park is enough: what canCount() tests changes only there or with a
** state load, which changes the timeline. Reverse play can be requested at any time but starts
** at a timer. */
static void clearSyncInReplay(Profile* p)
{
    if (!canCount()) {
        p->synced = 0;
    }
}

/* Drops the open occurrence and the gap, as the timeline broke or a replay ran. */
static void discardAtTimelineBreak(Profile* p)
{
    if (p->started) {
        p->started = 0;
        p->synced  = 0;
        p->stopDue = 0;
        p->pub.breaks++;
        if (p->pub.open) {
            closeOccurrence(p, CLOSE_DISCARDED, p->prevSp);
        }
        p->gapOpen = 0;
    }
}

/* Starts counting at the CPU's present state: at the first event, after a timeline break
** and after a replay. Returns 0 while a replay runs. */
static int resync(Profile* p, R800* cpu)
{
    p->cpu = cpu;
    if (!canCount()) {
        p->synced = 0;
        return 0;
    }
    discardAtTimelineBreak(p);
    setRoot(p, cpu->regs.SP.W);
    p->started    = 1;
    p->synced     = 1;
    p->timeline   = debugTraceTimeline();
    p->irqPending = 0;
    p->isRepeat   = 0;
    saveBoundaryState(p);
    return 1;
}

static void step(Profile* p, R800* cpu)
{
    UInt32 ticks = cpu->systemTime - p->prevTime;
    UInt16 pc = cpu->regs.PC.W;
    UInt16 sp = cpu->regs.SP.W;

    if (!isSynced(p)) {
        if (resync(p, cpu)) {
            updateOccurrence(p);
        }
        return;
    }
    /* The same boundary again: the CPU loop was entered again after a stop. */
    if (ticks == 0 && !p->partlyCharged) {
        return;
    }
    charge(p, ticks);
    if (p->irqPending) {
        /* In IM 0 the instruction may push nothing; then no frame is needed. */
        if ((Int16)(sp - p->prevSp) == -2) {
            Frame* f = push(p, FRAME_IRQ, p->irqPending, pc, (UInt16)(sp + 2), p->irqReturn);

            if (f != NULL) {
                f->enteredAt = p->irqAt;
            }
        }
        p->irqPending = 0;
        p->isRepeat   = 0;
    }
    else {
        p->isRepeat = !p->edited && pc == p->prevPc;
        if (!p->edited) {
            followStack(p, pc, sp);
        }
    }
    saveBoundaryState(p);
    updateOccurrence(p);
}

/* Counts the interrupted instruction now, while its CALL and RET flags are still valid.
** The next step adds the ticks of the acceptance and the handler's frame. */
static void interrupt(Profile* p, R800* cpu, int rowKind)
{
    UInt16 pc = cpu->regs.PC.W;
    UInt16 sp = cpu->regs.SP.W;

    if (p->stopDue) {
        p->stopDue = STOP_NOW;
    }
    if (isSynced(p)) {
        charge(p, cpu->systemTime - p->prevTime);
        p->isRepeat = pc == p->prevPc;
        followStack(p, pc, sp);
        /* An agent may have raised SP at a stop: pops the frames below it. */
        unwind(p, sp, pc, 0, DBG_PROFILE_LOST_SP_LOAD);
        saveBoundaryState(p);
        closeReturned(p);
    }
    else if (!resync(p, cpu)) {
        return;
    }
    p->prevPc     = ACCEPTING;
    p->irqPending = rowKind;
    p->irqReturn  = pc;
    p->irqAt      = p->clock;
}

/* After a breakpoint stop. step already counted this boundary, so a PC or SP written at the
** stop applies to the next instruction. */
static void resumeAfterBreak(Profile* p, R800* cpu)
{
    int moved = cpu->regs.PC.W != p->prevPc;

    clearSyncInReplay(p);
    if (!isSynced(p)) {
        if (resync(p, cpu)) {
            updateOccurrence(p);
        }
    }
    else if (moved || cpu->regs.SP.W != p->prevSp) {
        countLoss(p, DBG_PROFILE_LOST_EDITED, cpu->regs.PC.W);
        p->isRepeat = 0;
        saveBoundaryState(p);
        if (moved) {
            updateOccurrence(p);
        }
    }
}

static int shouldStop(const Profile* p)
{
    return p->pub.armed && (p->stopDue == STOP_NOW || (p->stopDue && p->irq.depth == 0));
}

int dbgProfileHook(void* cpu, int event)
{
    Profile* p = prof;
    R800*    r800 = cpu;

    if (p == NULL) {
        return 0;
    }
    switch (event) {
    case R800_PROFILE_STEP:
        step(p, r800);
        return shouldStop(p);
    case R800_PROFILE_INT:
        interrupt(p, r800, DBG_PROFILE_ROW_IRQ);
        break;
    case R800_PROFILE_NMI:
        interrupt(p, r800, DBG_PROFILE_ROW_NMI);
        break;
    case R800_PROFILE_TIMER_PARK:
        p->parked = 1;
        p->parkPc = r800->regs.PC.W;
        p->parkSp = r800->regs.SP.W;
        break;
    case R800_PROFILE_TIMER_RESUME:
        clearSyncInReplay(p);
        /* step runs next: it counts the previous instruction, and edited makes it ignore
        ** the change of SP. */
        if (p->parked && isSynced(p) &&
            (r800->regs.PC.W != p->parkPc || r800->regs.SP.W != p->parkSp))
        {
            countLoss(p, DBG_PROFILE_LOST_EDITED, r800->regs.PC.W);
            p->edited = 1;
        }
        p->parked = 0;
        break;
    case R800_PROFILE_BREAK_RESUME:
        resumeAfterBreak(p, r800);
        break;
    }
    return 0;
}

int dbgProfileTakeStop(void)
{
    int due = prof != NULL && shouldStop(prof);

    if (due) {
        prof->stopDue = 0;
    }
    return due;
}

/* Counts the ticks up to where the CPU is parked; step does the rest of that instruction.
** If a state was loaded while parked, drops the open occurrence. */
static void chargeToNow(Profile* p)
{
    UInt32 ticks;

    if (!p->pub.armed) {
        return;
    }
    if (!isSynced(p)) {
        discardAtTimelineBreak(p);
        return;
    }
    ticks = p->cpu->systemTime - p->prevTime;
    if (ticks != 0) {
        charge(p, ticks);
        p->prevTime += ticks;
        p->partlyCharged = 1;
    }
}

void dbgProfileSetArmCb(DbgProfileArmCb cb)
{
    AcquireSRWLockExclusive(&lock);
    armCb = cb;
    if (cb == NULL) {
        release(prof);
        prof  = NULL;
        owner = NULL;
    }
    ReleaseSRWLockExclusive(&lock);
}

static Profile* newProfile(const DbgProfileConfig* cfg)
{
    Profile* p = calloc(1, sizeof(Profile));
    int logs = cfg->from >= 0 && cfg->perOccurrence;

    if (p == NULL) {
        return NULL;
    }
    if (cfg->pcMode != DBG_PROFILE_PC_OFF) {
        p->pc = calloc(1, sizeof(PcStore));
    }
    if (logs) {
        p->detail = malloc(DETAIL_MAX * sizeof(Detail));
    }
    if (logs && p->pc != NULL) {
        p->pc->detail = malloc(PC_DETAIL_MAX * sizeof(PcDetail));
    }
    if ((cfg->pcMode != DBG_PROFILE_PC_OFF && p->pc == NULL) || (logs && p->detail == NULL) ||
        (logs && p->pc != NULL && p->pc->detail == NULL))
    {
        release(p);
        return NULL;
    }
    p->pub.cfg      = *cfg;
    p->pub.log      = p->occStore;
    p->pub.minTicks = (UInt64)-1;
    p->pub.gapMin   = (UInt64)-1;
    p->pub.armed    = 1;
    p->rowCount     = DBG_PROFILE_ROW_ROOT + 1;
    p->done[DBG_PROFILE_ROW_OTHER].kind = DBG_PROFILE_ROW_OTHER;
    p->done[DBG_PROFILE_ROW_ROOT].kind  = DBG_PROFILE_ROW_ROOT;
    p->prevMode     = CPU_UNKNOWN;
    setRoot(p, 0);
    return p;
}

int dbgProfileArm(const void* who, const DbgProfileConfig* cfg)
{
    Profile* p;
    int      result = DBG_PROFILE_OK;

    AcquireSRWLockExclusive(&lock);
    if (armCb == NULL) {
        result = DBG_PROFILE_NO_CPU;
    }
    else if ((p = newProfile(cfg)) == NULL) {
        result = DBG_PROFILE_NO_MEMORY;
    }
    else {
        release(prof);
        prof  = p;
        owner = who;
        armCb(1);
    }
    ReleaseSRWLockExclusive(&lock);
    return result;
}

static void turnOff(void)
{
    armCb(0);
    prof->pub.armed = 0;
    prof->stopDue   = 0;
    owner = NULL;
}

int dbgProfileDisarm(void)
{
    int armed;

    AcquireSRWLockExclusive(&lock);
    armed = prof != NULL && prof->pub.armed;
    if (armed) {
        chargeToNow(prof);
        turnOff();
    }
    ReleaseSRWLockExclusive(&lock);
    return armed;
}

void dbgProfileDisarmIfOwner(const void* who)
{
    AcquireSRWLockExclusive(&lock);
    if (prof != NULL && prof->pub.armed && owner == who) {
        /* The hook may be running on the emulation thread, so prof is not freed here. */
        turnOff();
    }
    ReleaseSRWLockExclusive(&lock);
}

/* Copies the counts of the open occurrence as if it ended now. */
static void copyOpenOccurrence(const Profile* p, DbgProfileRow* rows, Children* children)
{
    IrqState irq = irqNow(p);
    int at;

    memcpy(rows, p->work, sizeof(p->work));
    *children = p->children;
    if (p->pub.open) {
        for (at = p->depth - 1; at >= 0; at--) {
            leave(p, at, &irq, rows, children);
        }
    }
}

const DbgProfile* dbgProfileGet(void)
{
    Children children;

    if (prof == NULL) {
        return NULL;
    }
    chargeToNow(prof);
    /* The hook is off after a disarm or a lost connection, so the occurrence ends. */
    if (prof->pub.open && !prof->pub.armed) {
        closeOccurrence(prof, CLOSE_PARTIAL, prof->prevSp);
    }
    if (prof->pub.open) {
        copyOpenOccurrence(prof, table.rows, &children);
        foldChildren(&children, &prof->pub.current);
    }
    return &prof->pub;
}

static void copyRowKeys(const Profile* p)
{
    int i;

    table.rowCount = p->rowCount;
    for (i = 0; i < p->rowCount; i++) {
        table.rows[i].addr = p->done[i].addr;
        table.rows[i].kind = p->done[i].kind;
    }
}

const DbgProfileTable* dbgProfileTable(void)
{
    const Profile* p = prof;
    int partial = p->pub.count == 0 && p->touchedCount > 0;
    Children children;

    memset(&table, 0, sizeof(table));
    if (partial) {
        table.covers = p->pub.cfg.from < 0 ? DBG_PROFILE_COVERS_RUN : DBG_PROFILE_COVERS_PARTIAL;
        copyOpenOccurrence(p, table.rows, &children);
        table.sums = p->pub.current.sums;
        if (p->pub.open) {
            addCycles(p, &table.sums);
        }
    }
    else if (p->pub.count > 0) {
        table.covers = DBG_PROFILE_COVERS_COMPLETE;
        memcpy(table.rows, p->done, sizeof(table.rows));
        table.sums = p->doneSums;
    }
    copyRowKeys(p);
    if (p->pc != NULL) {
        const PcCounts* pcs = partial ? &p->pc->work : &p->pc->done;

        table.pcTicks = pcs->ticks;
        table.pcCount = pcs->count;
        table.pcTotalTicks = dbgProfileTicks(&table.sums);
    }
    return &table;
}

int dbgProfileHasLength(const DbgProfileOcc* occ, const DbgProfileLengths* lengths)
{
    UInt64 ticks = dbgProfileTicks(&occ->sums) - (lengths->noIrq ? occ->sums.irq : 0);

    return ticks >= lengths->min && ticks <= lengths->max;
}

const DbgProfileTable* dbgProfileSelect(const DbgProfileLengths* lengths)
{
    const Profile* p = prof;
    UInt32 i;
    UInt32 k;

    memset(&table, 0, sizeof(table));
    table.covers = DBG_PROFILE_COVERS_COMPLETE;
    if (p->pc != NULL) {
        memset(&selectedPcs, 0, sizeof(selectedPcs));
        table.pcTicks = selectedPcs.ticks;
        table.pcCount = selectedPcs.count;
    }
    for (i = 0; i < p->pub.logged; i++) {
        const DbgProfileOcc* occ = &p->pub.log[i];
        UInt64 ticks = dbgProfileTicks(&occ->sums);

        if (occ->partial || !dbgProfileHasLength(occ, lengths)) {
            continue;
        }
        table.selected++;
        for (k = 0; k < occ->pcs; k++) {
            addPc(&selectedPcs, &p->pc->detail[occ->firstPc + k]);
        }
        if (occ->pcs > 0) {
            table.pcTotalTicks += ticks;
        }
        else {
            table.withoutPcs += p->pc != NULL;
        }
        if (occ->details == 0) {
            table.withoutDetail++;
            table.missingTicks += ticks;
            continue;
        }
        for (k = 0; k < occ->details; k++) {
            addDetail(table.rows, &p->detail[occ->firstDetail + k]);
        }
        addSums(&table.sums, &occ->sums);
    }
    copyRowKeys(p);
    return &table;
}
