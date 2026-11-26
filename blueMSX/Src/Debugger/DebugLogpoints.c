/*****************************************************************************
**
** Logpoint records.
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
#include "DebugLogpoints.h"
#include "ArchThread.h"
#include "Board.h"
#include "DebugTrace.h"
#include "Emulator.h"
#include <windows.h>

#define STORE_MASK (DBG_LOG_STORE - 1)

/* Kept oldest first: the writer only fills seqs above head, never one a reader may be
** copying. Only the emulation thread writes head and lost; only a clear moves base. */
static DbgLogRecord    store[DBG_LOG_STORE];
static volatile UInt32 head;
static volatile LONG   base;
static volatile UInt32 lost;
static UInt32          baseEpoch;
/* Set when the log reaches STOP_AT, until a hit stops the machine or updatePendingStop clears
** it. Only the emulation thread writes it; other threads request a change by incrementing a
** counter below, which updatePendingStop handles at the next hit. */
static volatile int    stopPending;
static volatile LONG   recheckAsked;
static UInt32          recheckDone;
static volatile LONG   cancelAsked;
static UInt32          cancelDone;

/* Handles the requests of other threads. After a clear, a pending stop stays only if STOP_AT
** records remain; a clear never sets one. */
static void updatePendingStop(void)
{
    UInt32 recheck = (UInt32)recheckAsked;
    UInt32 cancel  = (UInt32)cancelAsked;

    if (cancel != cancelDone) {
        cancelDone = cancel;
        stopPending = 0;
    }
    if (recheck != recheckDone) {
        recheckDone = recheck;
        stopPending = stopPending && head - (UInt32)base >= DBG_LOG_STOP_AT;
    }
}

int dbgLogAppend(int kind, UInt32 id, UInt16 pc, const UInt16* values, int count)
{
    DbgLogRecord* rec;
    UInt32 seq;
    int    i;

    if (emulatorDropsStops()) {
        return DBG_LOG_NOT_ADDED;
    }
    updatePendingStop();
    if (head - (UInt32)base >= DBG_LOG_STORE) {
        lost++;
        return stopPending ? DBG_LOG_STOP_PENDING : DBG_LOG_NOT_ADDED;
    }
    seq = head + 1;
    rec = &store[(seq - 1) & STORE_MASK];
    rec->time  = boardSystemTime();
    rec->id    = id;
    rec->epoch = debugTraceEpoch();
    rec->lostBefore = lost;
    lost = 0;
    rec->pc    = pc;
    rec->kind  = (UInt8)kind;
    rec->count = (UInt8)(count < 0 ? 0 : count > DBG_LOG_VALUES_MAX ? DBG_LOG_VALUES_MAX : count);
    for (i = 0; i < DBG_LOG_VALUES_MAX; i++) {
        rec->values[i] = i < rec->count ? values[i] : 0;
    }
    archMemoryBarrier();
    head = seq;
    if (seq - (UInt32)base == DBG_LOG_STOP_AT) {
        stopPending = 1;
    }
    return stopPending ? DBG_LOG_STOP_PENDING : DBG_LOG_ADDED;
}

void dbgLogStopTaken(void)
{
    stopPending = 0;
}

void dbgLogCancelStop(void)
{
    InterlockedIncrement(&cancelAsked);
}

UInt32 dbgLogHead(void)
{
    return head;
}

UInt32 dbgLogBase(void)
{
    return (UInt32)base;
}

int dbgLogIsFull(void)
{
    return head - (UInt32)base >= DBG_LOG_STOP_AT;
}

UInt32 dbgLogLostSinceHead(void)
{
    return lost;
}

int dbgLogBaseEpoch(UInt32* epoch)
{
    *epoch = baseEpoch;
    return base != 0;
}

int dbgLogRead(UInt32 afterSeq, UInt32 upToSeq, DbgLogRecord* out, int max, UInt32* firstSeq)
{
    UInt32 newest = head;
    UInt32 start  = afterSeq + 1;
    UInt32 oldest;
    int    n = 0;

    archMemoryBarrier();
    if ((Int32)(newest - upToSeq) > 0) {
        newest = upToSeq;
    }
    oldest = (UInt32)base + 1;
    if ((Int32)(oldest - start) > 0) {
        start = oldest;
    }
    *firstSeq = start;
    while (n < max && (Int32)(newest - (start + (UInt32)n)) >= 0) {
        out[n] = store[(start + (UInt32)n - 1) & STORE_MASK];
        n++;
    }
    return n;
}

void dbgLogClear(UInt32 upToSeq)
{
    UInt32 newest = head;
    UInt32 epoch;
    LONG   was;

    if ((Int32)(upToSeq - newest) > 0) {
        upToSeq = newest;
    }
    if ((Int32)(upToSeq - (UInt32)base) <= 0) {
        return;
    }
    /* Read before base passes it, while the slot is still kept; the writer never refills
    ** a slot at or below head, so the copy stays good while the CAS below is tried. */
    epoch = store[(upToSeq - 1) & STORE_MASK].epoch;
    /* Only ever forward, should two clears meet. */
    do {
        was = base;
        if ((Int32)(upToSeq - (UInt32)was) <= 0) {
            return;
        }
    } while (InterlockedCompareExchange(&base, (LONG)upToSeq, was) != was);
    baseEpoch = epoch;
    InterlockedIncrement(&recheckAsked);
}
