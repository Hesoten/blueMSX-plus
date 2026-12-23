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
#ifndef DEBUG_PROFILE_H
#define DEBUG_PROFILE_H

#include "MsxTypes.h"

#define DBG_PROFILE_ROWS     4096   /* function rows; the first two are <other> and the root */
#define DBG_PROFILE_DEPTH    256    /* frames the shadow stack follows */
#define DBG_PROFILE_OCC_LOG  4096   /* occurrences logged; later ones are only counted */
#define DBG_PROFILE_CHILDREN 8      /* the root's direct callees each occurrence keeps */
#define DBG_PROFILE_DETAIL   (16u << 20)    /* bytes for the rows of the logged occurrences */
#define DBG_PROFILE_PC_DETAIL (16u << 20)   /* and for their addresses */

#define DBG_PROFILE_PC_OFF     0
#define DBG_PROFILE_PC         1
#define DBG_PROFILE_PC_BLOCK16 2    /* stored per address, grouped when read */

#define DBG_PROFILE_ROW_OTHER 0     /* calls past DBG_PROFILE_ROWS rows */
#define DBG_PROFILE_ROW_ROOT  1     /* the code at from */
#define DBG_PROFILE_ROW_FUNC  2     /* a CALL or RST target, or a JP (HL) one */
#define DBG_PROFILE_ROW_IRQ   3     /* an interrupt handler; only incl has the acceptance */
#define DBG_PROFILE_ROW_NMI   4

#define DBG_PROFILE_LOST_RET_REDIRECTED 0   /* a RET to another address than the CALL left */
#define DBG_PROFILE_LOST_UNWOUND        1   /* a return address popped, not returned to */
#define DBG_PROFILE_LOST_RET_AS_JUMP    2   /* a RET to an address that was pushed */
#define DBG_PROFILE_LOST_RET_ABOVE_ROOT 3   /* the routine at from returned before to */
#define DBG_PROFILE_LOST_SP_LOAD        4   /* a call left by loading SP */
#define DBG_PROFILE_LOST_HANDLER_LEFT   5   /* an interrupt handler left without a return */
#define DBG_PROFILE_LOST_DEPTH_OVERFLOW 6   /* a call, jump or stack past DBG_PROFILE_DEPTH */
#define DBG_PROFILE_LOST_EDITED         7   /* PC or SP written at a stop */
#define DBG_PROFILE_LOST_KINDS          8

/* With from and to -1, one occurrence runs from the next instruction to the disarm. With
** only to -1, each ends when the routine at from returns, and includes the RET. */
typedef struct {
    int from;
    int to;
    int until;              /* stop the machine after this many are complete, 0 for never */
    int perOccurrence;      /* log each occurrence */
    int irqInInclusive;     /* incl includes interrupts during the function */
    int pcMode;
} DbgProfileConfig;

/* incl counts only the outermost of a recursion; active is the frames on the stack. */
typedef struct {
    UInt64 incl;
    UInt64 excl;
    UInt32 calls;
    UInt32 active;
    UInt16 addr;
    UInt8  kind;
    UInt8  inIrq;           /* called at least once while a handler ran */
} DbgProfileRow;

/* In board ticks. dbgProfileTicks gives their total: the rows' excl plus accept. */
typedef struct {
    UInt64 accept;          /* an interrupt's acceptance, up to its handler's first instruction */
    UInt64 irq;             /* in interrupt handlers, acceptance included */
    UInt64 halt;
    UInt64 modeTicks[2];    /* Z80, R800 */
    double cycles[2];       /* at the clock rate of each tick */
    UInt32 switches;        /* SP moved to another stack */
    UInt32 lost[DBG_PROFILE_LOST_KINDS];
    UInt16 lostPc[DBG_PROFILE_LOST_KINDS];    /* the instruction that caused the first */
    UInt16 lostTo[DBG_PROFILE_LOST_KINDS];    /* the address run after it */
} DbgProfileSums;

/* start is the board tick at its start. The children are the root's direct callees with
** the most incl; the rest is in otherIncl. */
typedef struct {
    DbgProfileSums sums;
    UInt64 childIncl[DBG_PROFILE_CHILDREN];
    UInt64 otherIncl;
    UInt32 start;
    UInt32 firstDetail;
    UInt32 details;         /* 0: its rows did not fit in DBG_PROFILE_DETAIL */
    UInt32 firstPc;
    UInt32 pcs;             /* 0: its addresses did not fit in DBG_PROFILE_PC_DETAIL */
    UInt16 childAddr[DBG_PROFILE_CHILDREN];
    UInt8  children;
    UInt8  partial;         /* still open at the disarm */
} DbgProfileOcc;

/* count, min, max and sum are of the complete occurrences, as are the tables. */
typedef struct {
    DbgProfileConfig cfg;
    int     armed;
    int     open;
    UInt32  count;
    UInt64  minTicks;
    UInt64  maxTicks;
    UInt64  sumTicks;
    UInt32  fromHits;       /* from reached outside interrupt handlers */
    UInt32  restarted;      /* from reached again while open, so it started again */
    UInt32  discarded;      /* open when the timeline broke */
    UInt64  abortedTicks;   /* ticks of those two, in no table */
    UInt32  breaks;         /* times the timeline broke: a reset, a load, a rewind, a replay */
    UInt32  edgeInIrq;      /* from or to reached in a handler, which is ignored */
    UInt32  dropped;        /* complete, but the log was full */
    UInt32  gaps;
    UInt64  gapSum;
    UInt64  gapMin;
    UInt64  gapMax;
    UInt64  span;           /* from the first start to the last end, complete or restarted */
    DbgProfileOcc* log;
    UInt32  logged;
    DbgProfileOcc current;  /* the open one, up to now */
} DbgProfile;

/* Occurrences of min to max ticks, both included. */
typedef struct {
    UInt64 min;
    UInt64 max;
    int    noIrq;           /* the ticks in interrupt handlers left out of the length */
} DbgProfileLengths;

#define DBG_PROFILE_COVERS_NOTHING  0
#define DBG_PROFILE_COVERS_COMPLETE 1
#define DBG_PROFILE_COVERS_PARTIAL  2   /* none is complete: the open or partial one */
#define DBG_PROFILE_COVERS_RUN      3   /* no from and to: all since the arm or timeline break */

typedef struct {
    int            covers;
    DbgProfileRow  rows[DBG_PROFILE_ROWS];
    int            rowCount;
    DbgProfileSums sums;
    const UInt64*  pcTicks;         /* NULL for DBG_PROFILE_PC_OFF */
    const UInt32*  pcCount;
    UInt64         pcTotalTicks;    /* ticks of the occurrences in pcTicks, with acceptance */
    UInt32         selected;        /* logged occurrences of those lengths */
    UInt32         withoutDetail;   /* of these, missing from rows and sums */
    UInt64         missingTicks;    /* ticks of the missing ones */
    UInt32         withoutPcs;      /* of the selected, missing from pcTicks */
} DbgProfileTable;

#define DBG_PROFILE_OK        0
#define DBG_PROFILE_NO_CPU    1
#define DBG_PROFILE_NO_MEMORY 2

/* Set by the CPU's debugger to turn its hook on and off; NULL when the CPU is destroyed,
** which frees the profile. */
typedef void (*DbgProfileArmCb)(int on);
void dbgProfileSetArmCb(DbgProfileArmCb cb);
/* The hook the CPU calls on the emulation thread, with an R800_PROFILE_ event. */
int  dbgProfileHook(void* cpu, int event);
/* Whether to stop because cfg.until was reached; non-zero only once. */
int  dbgProfileTakeStop(void);

/* Arm, disarm, get and the tables only while the CPU is parked. Arm frees the last profile
** and starts a new one for owner. Disarm ends the open occurrence, keeps the data and
** returns 0 when nothing was armed. */
int  dbgProfileArm(const void* owner, const DbgProfileConfig* cfg);
int  dbgProfileDisarm(void);
/* From any thread, when owner disconnects. Turns the hook off and keeps the data. */
void dbgProfileDisarmIfOwner(const void* owner);
/* The counts up to now; NULL when nothing was armed on this machine. */
const DbgProfile* dbgProfileGet(void);
/* After a get: the rows of the complete occurrences, or of the open or partial one while
** none is. Select rebuilds them from the logged complete ones of those lengths. */
const DbgProfileTable* dbgProfileTable(void);
const DbgProfileTable* dbgProfileSelect(const DbgProfileLengths* lengths);
UInt64 dbgProfileTicks(const DbgProfileSums* sums);
int    dbgProfileHasLength(const DbgProfileOcc* occ, const DbgProfileLengths* lengths);

#endif
