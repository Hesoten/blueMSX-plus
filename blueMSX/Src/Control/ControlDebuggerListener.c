/*****************************************************************************
**
** Debugger event listener for Agent Control.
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
#include "ControlDebuggerListener.h"
#include "ControlStopLog.h"
#include "ControlInstance.h"
#include "DebugDeviceManager.h"
#include "Debugger.h"
#include "Emulator.h"
#include "Properties.h"
#include <stddef.h>

/* Set only at a start, as a state load can run another machine than the one selected. */
static void onStart(void* ref)
{
    ctrlInstanceSetMachine(propGetGlobalProperties()->emulation.machineName);
}

/* The stop transition was made on this thread just before. */
static void onStop(void* ref)
{
    ctrlStopPost(CTRL_STOP_MACHINE, emulatorOwnStateSeq(), 0, 0, -1, DBG_WATCH_NONE,
                 DBG_WATCH_ON_WRITE, -1, 0, NULL);
}

static void onPause(void* ref, int cause, UInt32 runGeneration)
{
    int    watchType = 0;
    UInt32 watchAddress = 0;
    int    watchMode = -1;
    int    watchKind = DBG_WATCH_NONE;
    int    watchAccess = DBG_WATCH_ON_WRITE;
    int    watchPc = -1;
    UInt32 watchLogFullId = 0;
    int    reason = ctrlStopReasonOf(cause);
    DbgBreakHit breakHit;

    if (cause == DBG_STOP_WATCH) {
        debugDeviceLastWatchHit(&watchType, &watchAddress, &watchMode, &watchKind, &watchAccess,
                                &watchPc, &watchLogFullId);
    }
    if (cause == DBG_STOP_BREAKPOINT) {
        dbgBreakpointLastHit(&breakHit);
        if (breakHit.runStop && !breakHit.byUser) {
            reason = CTRL_STOP_RUN_TARGET;
        }
    }
    ctrlStopPost(reason, runGeneration, watchType, watchAddress, watchMode,
                 watchKind, watchAccess, watchPc, watchLogFullId,
                 cause == DBG_STOP_BREAKPOINT ? &breakHit : NULL);
}

void ctrlDebuggerListenerCreate(void)
{
    debuggerCreateListener(onStart, onStop, onPause, NULL);
}
