/*****************************************************************************
**
** Key presses fed to the MSX keyboard matrix from outside the emulator.
** Copyright (C) 2026 madscient
**
** Modified 2026 by Hesoten for blueMSX+ fork.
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
#ifndef KEY_MATRIX_INPUT_H
#define KEY_MATRIX_INPUT_H

#include "MsxTypes.h"

/* A request is ASCII text of commands separated by white space:
**
**   d <row> <mask>   press the keys of <mask> in matrix row <row>
**   u <row> <mask>   release them
**   w <ms>           wait <ms> milliseconds of emulated time
**
** Numbers are decimal, or hexadecimal with a 0x prefix. Rows are 0-11 and a
** mask may only name bits that have a key. Which character a key gives is up
** to the MSX, so nothing here knows about keyboard layouts.
*/

void keyMatrixInputInit(void);

/* Queues a whole request, or nothing: returns 0 when any part is malformed,
** out of range, or the running board has no MSX keyboard matrix. */
int keyMatrixInputSubmit(const char* text);

/* Commands queued and not yet carried out; a wait counts until it ends. */
int keyMatrixInputRemaining(void);
/* Of those, the event-code commands only (keyMatrixInputSubmitEvents and TakeOver). */
int keyMatrixInputRemainingEvents(void);
/* Of those, the key events only: a key going down or up, not the waits. */
int keyMatrixInputRemainingKeys(void);
/* The state of the event code once everything queued is done, a take over included: 1 down,
** 0 up, -1 if nothing queued changes it. */
int keyMatrixInputQueuedDown(int code);

/* The run of the board now: it changes when a run ends. Read it before checking that
** the machine runs, and pass it to a submit, which then queues into that run only. */
UInt32 keyMatrixInputEpoch(void);
/* Non-zero once the run of epoch has ended, with *dropped the event-code commands that were
** dropped when the last run ended. */
int keyMatrixInputRunEnded(UInt32 epoch, int* dropped);
/* Key events dropped by the most recent run that ended with any queued, with *epoch that run's;
** both 0 if none did. */
int keyMatrixInputDroppedAtStop(UInt32* epoch);

/* The same queue by event code, which also reaches joystick directions and
** buttons, with waits in frames. Queues all the events or none: returns 0 when
** any event is invalid or the queue is too full, and -1 when the run of epoch is over. */
#define KM_DOWN        0
#define KM_UP          1
#define KM_WAIT_FRAMES 2

typedef struct {
    UInt8  kind;
    UInt16 code;    /* an EC_ code, or a frame count for KM_WAIT_FRAMES */
} KeyMatrixEvent;

int keyMatrixInputSubmitEvents(UInt32 epoch, const KeyMatrixEvent* events, int count);

/* As keyMatrixInputSubmitEvents, behind a take over that ends a rewind replay, so
** they go in at once. Event codes still queued are dropped. Returns how many key
** events were dropped, -1 for invalid events or a queue too full, -2 for a run over. */
int keyMatrixInputSubmitTakeOver(UInt32 epoch, const KeyMatrixEvent* events, int count);

/* Carries out a take over at the front of the queue. Emulation thread, at a sync. */
void keyMatrixInputRunTakeOver(void);

/* Non-zero when a queued command, or a take over still to come, lets go of the event code. */
int keyMatrixInputReleaseQueued(int code);

/* Non-zero once the take over queued last is done, with the ms of recorded input
** it dropped: 0 when nothing was being replayed. */
int keyMatrixInputTookOver(UInt32* droppedMs);

/* Drops the event codes still queued and lets go of the keys the dropped
** commands would have let go, as soon as the wait under way ends. */
void keyMatrixInputCancel(void);

/* What a machine state does not hold: the event codes held from outside the emulator, and
** those queued with the wait under way, as they were at now, the 64-bit board time, which a
** rewind may have gone back to. NULL when out of memory. */
typedef struct KeyMatrixSnapshot KeyMatrixSnapshot;

KeyMatrixSnapshot* keyMatrixInputSave(UInt64 now);
void               keyMatrixInputFreeSnapshot(KeyMatrixSnapshot* saved);
/* Before a state is loaded in place: the event codes held and queued become the saved ones,
** the text commands stay. Returns the key events dropped that were queued since the save, with
** *requeued those put back that had left the queue; -1, with nothing done, when all do not fit. */
int                keyMatrixInputRestore(const KeyMatrixSnapshot* saved, int* requeued);

/* Non-zero while commands wait for the machine to run again through what it ran
** before a rewind: what it was given then comes from the rewind input log. */
int keyMatrixInputHeldBack(void);

/* The commands done are kept over the rewind window, by 64-bit board time:
** those done up to before are let go, or all of them. */
void keyMatrixInputTrimDone(UInt64 before);
void keyMatrixInputForgetDone(void);
/* A take over at a moment before this cannot put the keys back. */
UInt64 keyMatrixInputDoneCoveredFrom(void);

/* Puts the keys held down as they were at now, which a rewind went back to.
** With requeue, what was done after now is queued again, at the front; without,
** it is dropped and the keys it would have let go are let go. */
void keyMatrixInputTakeOver(UInt64 now, int requeue);

/* Called by the board around a run, from the emulation thread. */
void keyMatrixInputBoardStart(void);
void keyMatrixInputBoardStop(void);
/* After a state is loaded over the running machine, which drops every board timer. The wait
** under way keeps its end: a rewind moves the clock back, and a restore brings its own wait. */
void keyMatrixInputBoardRearm(void);

#endif
