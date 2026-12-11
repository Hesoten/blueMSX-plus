/*****************************************************************************
**
** Agent keyboard and joystick input.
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
#ifndef CONTROL_INPUT_H
#define CONTROL_INPUT_H

#include "MsxTypes.h"

/* Both refuse a paused machine or a busy queue (unless taking over), take hold and gap
** in frames, and return once the keys are delivered, CTRL_INPUT_STOPPED when the machine
** paused first, the rest staying queued, or CTRL_INPUT_DROPPED when it stopped. */

#define CTRL_INPUT_PRESS   0
#define CTRL_INPUT_RELEASE 1
#define CTRL_INPUT_TAP     2

#define CTRL_INPUT_UNKNOWN_KEY (-1)
#define CTRL_INPUT_STOPPED     (-2)
/* A take over asked for while paused: queued, and done once the machine runs. */
#define CTRL_INPUT_QUEUED      (-3)
#define CTRL_INPUT_DROPPED     (-4)
/* No machine runs, or it stopped before the keys were queued. Nothing was queued. */
#define CTRL_INPUT_NO_MACHINE  (-5)

/* take_over: after a rewind the machine replays the input it was given up to where
** the rewind began; asked, the keys go first and the recorded input from the moment
** they go in is dropped, with what was still queued. Filled in by the call. */
typedef struct {
    int    asked;
    int    done;            /* a replay was ended */
    UInt32 droppedMs;       /* recorded input dropped */
    int    droppedEvents;   /* queued key events of earlier requests dropped */
} CtrlTakeOver;

/* keys: inputEventCodeToString names joined by '+', e.g. "ctrl+stop". how is CTRL_INPUT_*.
** Returns CTRL_INPUT_UNKNOWN_KEY for a name that is not a key, 0 when the machine cannot
** take the keys. */
int ctrlInputKey(const char* keys, int how, int holdFrames, int gapFrames,
                 CtrlTakeOver* takeOver, char* err, int errLen);

/* Every name ctrlInputKey accepts, separated by spaces. */
void ctrlInputKeyNames(char* out, int outLen);

/* Types characters on the layout the BIOS decodes; \n is return, \t tab. A character
** with no key fails the call. note gets a warning when a lock light is on. Cut short,
** *typedOut counts the characters done and *nextHeldOut is the next one's key down. */
int ctrlInputType(const char* text, int holdFrames, int gapFrames, CtrlTakeOver* takeOver,
                  int* keyEventsOut, int* framesOut, int* typedOut, int* nextHeldOut,
                  char* note, int noteLen, char* err, int errLen);

#endif
