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
#ifndef DEBUG_LOGPOINTS_H
#define DEBUG_LOGPOINTS_H

#include "MsxTypes.h"
#include "Debugger.h"

/* Size of the log in records, a power of two. When it is full, new records are lost until a
** clear. The record that reaches STOP_AT stops the machine; the remaining 8 are for other
** records of the same instruction. */
#define DBG_LOG_STORE   16384u
#define DBG_LOG_STOP_AT (DBG_LOG_STORE - 8)

#define DBG_LOG_BREAK 0     /* values are what the logpoint's expressions gave       */
#define DBG_LOG_WATCH 1     /* values[0] the address written, values[1] the byte     */
#define DBG_LOG_PORT  2     /* values[0] the port written, values[1] the byte        */

/* time is the board tick, the low 32 bits of a trace time; a new epoch means the timeline
** broke before this record (a reset, a load, a rewind, a machine start, or a trace arm of a
** new class); lostBefore counts the records lost just before it, while the store was full. */
typedef struct {
    UInt32 time;
    UInt32 id;
    UInt32 epoch;
    UInt32 lostBefore;
    UInt16 pc;
    UInt16 values[DBG_LOG_VALUES_MAX];
    UInt8  kind;
    UInt8  count;
} DbgLogRecord;

#define DBG_LOG_NOT_ADDED    0
#define DBG_LOG_ADDED        1
/* A stop for the full log is pending; returned for a lost record too. */
#define DBG_LOG_STOP_PENDING 2

/* Emulation thread only. Adds a record for a hit, with count values, at most
** DBG_LOG_VALUES_MAX; a full log counts it as lost. Adds nothing during a replay. Returns a
** DBG_LOG_ result. */
int    dbgLogAppend(int kind, UInt32 id, UInt16 pc, const UInt16* values, int count);
/* Call when a hit stops the machine because of DBG_LOG_STOP_PENDING: the stop is no longer
** pending. A breakpoint's hit in a single step does not stop, so it must not call this. */
void   dbgLogStopTaken(void);
/* Any thread, when the logpoints are gone. The pending stop is cancelled at the next hit. */
void   dbgLogCancelStop(void);

/* Readers, the control thread. Seqs start at 1; those up to the base were cleared. Read
** returns the n records after afterSeq, up to upToSeq, still kept; the first at *firstSeq. */
UInt32 dbgLogHead(void);
UInt32 dbgLogBase(void);
/* Whether it holds DBG_LOG_STOP_AT records or more, so a logpoint would no longer stop. */
int    dbgLogIsFull(void);
int    dbgLogRead(UInt32 afterSeq, UInt32 upToSeq, DbgLogRecord* out, int max, UInt32* firstSeq);
/* The records lost since the newest one; the next record added has them in lostBefore. */
UInt32 dbgLogLostSinceHead(void);
/* The epoch of the record at the base, so a read after a clear still sees a break; 0 when
** nothing was cleared. */
int    dbgLogBaseEpoch(UInt32* epoch);
/* Drops the records up to upToSeq. */
void   dbgLogClear(UInt32 upToSeq);

#endif
