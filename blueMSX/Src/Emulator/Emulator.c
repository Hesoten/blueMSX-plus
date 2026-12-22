/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Emulator/Emulator.c,v $
**
** $Revision: 1.67 $
**
** $Date: 2009-07-18 14:35:59 $
**
** More info: http://www.bluemsx.com
**
** Copyright (C) 2003-2006 Daniel Vik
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
#include "Emulator.h"
#include "MsxTypes.h"
#include "Debugger.h"
#include "Board.h"
#include "Disk.h"
#include "FileHistory.h"
#include "Switches.h"
#include "Led.h"
#include "Machine.h"
#include "InputEvent.h"
#include "KeyMatrixInput.h"
#include "Actions.h"
#include "RomTypeList.h"
#include "Language.h"

#include "ArchThread.h"
#include "ArchEvent.h"
#include "ArchTimer.h"
#include "ArchSound.h"
#include "ArchMidi.h"

#include "JoystickPort.h"
#include "ArchInput.h"
#include "ArchDialog.h"
#include "ArchNotifications.h"
#include "YM2413.h"
#include "VideoManager.h"
#include "FrameBuffer.h"
#include "VDP.h"
#include "VdpDebug.h"
#include "RaceTest.h"
#include <math.h>
#include <string.h>

static int WaitForSync(int maxSpeed, int stopCause);

#ifdef WII
#define EMU_THREAD_LOCAL
#elif defined(_MSC_VER)
#define EMU_THREAD_LOCAL __declspec(thread)
#else
#define EMU_THREAD_LOCAL __thread
#endif

static EMU_THREAD_LOCAL int emuOnThisThread;
static volatile EmuTapFn emuTap;
static volatile EmuRewindLeadFn emuRewindLead;
static volatile EmuRecordFn emuRecord;
static volatile EmuRecordArriveFn emuRecordArrive;
static volatile int emuRecNormalMs;
static volatile EmuRecordRoomFn emuRecordRoom;
/* A step under way since it left a pause, a debugger step back to its arrival, and a step
** back that showed a frame; for a recording's mode and arrivals. */
static volatile int    stepActive;
static volatile int    recStepBack;
static int             recBackShown;
static volatile UInt32 emuWaitGen;

/* Reverse play, on the emulation thread: 0 idle, 1 running a snapshot on to a frame back
** from the one shown (or a set one), 2 arrived. Board times: rwShownVint the end of active display of
** the frame on screen, emuLastVint the latest one run, rwLo/rwBudgetEnd the replay's window. */
static int    rwPhase;
static UInt32 rwShownVint;
static UInt32 emuLastVint;
static UInt32 rwLo;
static UInt32 rwBudgetEnd;
static UInt32 rwDue;          /* host time the next step is due, in ms times the refresh rate */
/* A replay was cut short, so the screen still shows the frame at rwCutVint, until one is shown. */
static int    rwCut;
static UInt32 rwCutVint;
/* What a step that stops short counts as shown: half a frame before the display end before the
** one it began from, near enough for the next step to start from. */
static UInt32 rwShortVint;

/* Frames held reverse play goes back for each one shown; a step back goes one. */
#define RW_HOLD_FRAMES 2

/* The refresh rate reverse play steps by, in frames a second. */
static int rwRate(void)
{
    int rate = boardGetRefreshRate();
    return rate > 0 ? rate : 60;
}

/* rwShownVint, or for one stale or ahead of now, the latest display end run, else now. */
static UInt32 rwShownSane(UInt32 now, UInt32 period)
{
    if ((Int32)(now - rwShownVint) >= 0 && now - rwShownVint <= 2 * period) {
        return rwShownVint;
    }
    return (Int32)(now - emuLastVint) >= 0 && now - emuLastVint <= 2 * period ? emuLastVint : now;
}

void emulatorSetTap(EmuTapFn fn) {
    emuTap = fn;
}

void emulatorSetRewindLead(EmuRewindLeadFn fn) {
    emuRewindLead = fn;
}

void emulatorSetRecordHook(EmuRecordFn fn) {
    emuRecord = fn;
}

void emulatorSetRecordArrive(EmuRecordArriveFn fn) {
    emuRecordArrive = fn;
}

void emulatorSetRecordNormalSpeed(int sliceMs) {
    emuRecNormalMs = sliceMs;
}

void emulatorSetRecordRoom(EmuRecordRoomFn fn) {
    emuRecordRoom = fn;
}

UInt32 emulatorWaitGeneration(void) {
    return emuWaitGen;
}

static void recordRun(EmuRecMode mode)
{
    EmuRecordFn fn = emuRecord;
    if (fn) {
        fn(mode);
    }
}

static void recordArrive(int shown, int slot)
{
    EmuRecordArriveFn fn = emuRecordArrive;
    if (fn) {
        fn(shown, slot);
    }
}

int emulatorIsEmuThread(void) {
    return emuOnThisThread;
}

int emulatorRewindReplaying(void) {
    return rwPhase == 1 && emuOnThisThread;
}

void emulatorTap(EmuTapPoint point) {
    EmuTapFn tap = emuTap;
    /* Of a replay only the frame it stops at is copied. */
    if ((point == EMU_TAP_VDP_SHOWN || point == EMU_TAP_V9990_SHOWN || point == EMU_TAP_VDP_SECONDARY_SHOWN) &&
        emulatorRewindReplaying() &&
        (Int32)(boardSystemTime() - rwLo) < 0) {
        return;
    }
    if (tap) {
        tap(point);
    }
}

void emulatorTapBarrier(void) {
    EmuTapFn tap = emuTap;
    if (tap && !emuOnThisThread) {
        tap(EMU_TAP_BARRIER);
    }
}

/* Paused only: running, these waits sit mid-frame; suspended, the UI thread may be
** changing the machine. A debugger or agent may still write VRAM or VDP registers
** while paused, so a copy can be torn; the first after the writes stop is whole. */
#define EMU_TAP_IF_IDLE() \
    do { EmuTapFn tap = emuTap; if (tap && emuState == EMU_PAUSED) tap(EMU_TAP_IDLE); } while (0)

static void*  emuThread;
#ifndef WII
static void*  emuSyncEvent;
#endif
static void*  emuStartEvent;
#ifndef WII
static void*  emuTimer;
static int    emuTimerParked;
#endif
static volatile int emuExitFlag;
/* A stop, from telling the thread to exit until the machine is taken down; a held start, while
** it waits for its thread. Sent messages are delivered meanwhile. */
static int    emuStopping;
static int    emuStartHeld;
static UInt32 emuSysTime = 0;
static UInt32 emuFrequency = 3579545;
int           emuMaxSpeed = 0;
volatile int  emuPlayReverse = 0;
int           emuMaxEmuSpeed = 0; // Max speed issued by emulation

/* Emulated ms handed out per iteration at max speed or in a load boost. Not a
** speed limit: that path does not queue for a sync tick, so the host's throughput
** sets the rate and this only decides how often the loop comes up for air. */
#define EMU_BOOST_SLICE_MS  60
/* Wall ms between the sync ticks such a run still waits for, to leave the CPU
** to the window and timer threads below the emulation thread's priority. */
#define EMU_BOOST_YIELD_MS  15

/* What a rewind does once no snapshot is left: 1 ends it and lets play
** resume, 0 stays on the oldest frame until the key is let go. */
#define EMU_REVERSE_STOP_AT_RING_END 1
/* The rewind history is kept for at most 5 minutes, whatever the settings file asks for. */
#define EMU_REVERSE_MAX_SECONDS 300
static char   emuStateName[512];
static volatile int      emuSuspendFlag;
static volatile EmuState emuState = EMU_STOPPED;
static volatile int      emuSingleStep = 0;
/* A leaf lock, held only while emuState is written; under it only the debugger's state is set,
** which takes no lock. */
static void*             emuStateLock;
/* Goes up on every write of emuState, never to 0, so one transition is told from a later one. */
static volatile UInt32   emuStateSeq = 1;
/* Goes up when a step leaves a pause, so a view can light only what the step changed. */
static volatile UInt32   emuStepSeq = 1;
/* The seq of the last transition this thread made, for the notify that follows it. */
static ARCH_THREAD_LOCAL UInt32 emuOwnStateSeq;
/* Set while a question about the media is open: nothing may resume the machine meanwhile. */
static int               emuHoldSuspended;
static int               emuHoldStart;
/* Set from a start until its thread first reaches WaitForSync or ends: building the machine,
** that thread may send to this one's windows. */
static volatile int      emuStartWaiting;
/* A stop asked for at the next frame end, and that frame ended; both written under
** emuStateLock and cleared by a pause or a stop, not by a suspend. */
static volatile int      frameStopReq;
static volatile int      frameStopNow;
/* Machine VDP frames since the request while a pacing source is shown, under
** emuStateLock; after a few the step ends anyway. */
static int               frameStopWait;
/* Set while a step runs on to the first shown frame that differs; machine VDP frames it
** has run, and whether the last such step gave up. All under emuStateLock. */
#define CHANGE_STEP_FRAMES 300
static volatile int      frameStopChange;
static int               changeFrames;
static volatile int      changeGaveUp;
/* A max speed or reverse play hold began from a pause, and its end asks reverse play to
** pause at the frame it shows; under emuStateLock, cleared by a pause or a stop. */
static volatile int      holdFromPause;
static volatile int      rwPauseReq;
/* Reverse play begun while running has ended: the input from there on is new. */
static volatile int      rwTakeOverReq;
/* A step back from a pause: 1 one frame, 2 on to another picture, 3 to the display end at
** backTarget; frames it went back, why the last gave up (1 nothing older to stop at, 2 no other
** picture within the limit), that a replay of it arrived, and that it starts from one cut short. */
static volatile int      backStep;
static int               backFrames;
static volatile int      backGaveUp;
static int               backArrived;
static int               backFromCut;
static UInt32            backTarget;
/* A step back to another picture found its frame and replays it again from where the lead asks. */
static volatile int      backRedo;
static Properties* properties;
static Mixer* mixer;
static BoardDeviceInfo deviceInfo;
static Machine* machine;
static int lastScreenMode;

static int emuFrameskipCounter = 0;

static UInt32 emuTimeIdle       = 0;
static UInt32 emuTimeTotal      = 1;
static UInt32 emuTimeOverflow   = 0;
static UInt32 emuUsageCurrent   = 0;
static UInt32 emuCpuSpeed       = 0;
static UInt32 emuCpuUsage       = 0;
static int    enableSynchronousUpdate = 1;

#if 0

#define LOG_SIZE (10 * 1000000)
UInt32 logentry[LOG_SIZE];

int logindex;
int logwrapped;

void dolog(int slot, int sslot, int wr, UInt16 addr, UInt8 val)
{
    logentry[logindex++] = (slot << 26) | (sslot << 24) | ((UInt32)val << 16) | addr | (wr ? (1 << 31) : 0);
    if (logindex == LOG_SIZE) {
        logindex = 0;
        logwrapped++;
    }
}

void clearlog()
{
    logwrapped = 0;
    logindex = 0;
}

void savelog()
{
    int totalSize = LOG_SIZE;
    int lastPct = -1;
    int cnt = 0;
    FILE * f = fopen("bluemsxlog.txt", "w+");
    int i = 0;
    if (logwrapped == 0 && logindex == 0) {
        return;
    }

    if (logwrapped) {
        i = logindex;
    }
    else {
        totalSize = logindex;
    }

    printf("Saving log for slot 1\n");

    do {
        UInt32 v = logentry[i];
        int newPct = ++cnt * 100 / totalSize;
        char rw = (v >> 31) ? 'W' : 'R';

        if (newPct != lastPct) {
            printf("\r%d%%",newPct);
            lastPct = newPct;
        }
        fprintf(f, "%c(%d:%d) %.4x: %.2x\n", rw, (v>>26)&3, (v>>24)&3,v & 0xffff, (v >> 16) & 0xff);

        if (++i == LOG_SIZE) {
            i = 0;
        }
    } while (i != logindex);
    printf("\n");
    fclose(f);
}
#else
#define clearlog()
#define savelog()
#endif

static void emuCalcCpuUsage() {
    static UInt32 oldSysTime = 0;
    static UInt32 oldAverage = 0;
    static UInt32 cnt = 0;
    UInt32 newSysTime;
    UInt32 emuTimeAverage;

    if (emuTimeTotal < 10) {
        return;
    }
    newSysTime = archGetSystemUpTime(1000);
    emuTimeAverage = 100 * (emuTimeTotal - emuTimeIdle) / (emuTimeTotal / 10);

    emuTimeOverflow = emuTimeAverage > 940;

    if ((cnt++ & 0x1f) == 0 && newSysTime != oldSysTime) {
        UInt32 usageAverage = (UInt32)((UInt64)emuUsageCurrent * 100 * emuFrequency /
                                       (newSysTime - oldSysTime) / 3579545);
        if (usageAverage > 98 && usageAverage < 102) {
            usageAverage = 100;
        }

        if (usageAverage >= 1000000) {
            usageAverage = 0;
        }

        emuCpuSpeed = usageAverage;
        emuCpuUsage = emuTimeAverage;
    }

    oldSysTime      = newSysTime;
    emuUsageCurrent = 0;
    emuTimeIdle     = 0;
    emuTimeTotal    = 1;
}

static int emuUseSynchronousUpdate()
{
    if (properties->emulation.syncMethod == P_EMU_SYNCIGNORE) {
        return properties->emulation.syncMethod;
    }

    if (properties->emulation.speed == 50 &&
        enableSynchronousUpdate &&
        !emulatorIsFastForwarding())
    {
        return properties->emulation.syncMethod;
    }
    /* During boost / max-speed, fall back to async AUTO so the emu
    ** thread doesn't block on per-frame present-ack. */
    return P_EMU_SYNCAUTO;
}


UInt32 emulatorGetCpuSpeed() {
    return emuCpuSpeed;
}

UInt32 emulatorGetCpuUsage() {
    return emuCpuUsage;
}

void emuEnableSynchronousUpdate(int enable)
{
    enableSynchronousUpdate = enable;
}

void emulatorInit(Properties* theProperties, Mixer* theMixer)
{
    properties = theProperties;
    mixer      = theMixer;
}

void emulatorExit()
{
    properties = NULL;
    mixer      = NULL;
}


EmuState emulatorGetState() {
    return emuState;
}

void emulatorCreateLocks(void)
{
    if (emuStateLock == NULL) {
        emuStateLock = archSemaphoreCreate(1);
    }
    vdpRasterCreateLock();
}

/* With emuStateLock held: a step waiting for a change becomes a plain frame step. */
static void disarmChange(void)
{
    if (frameStopChange) {
        frameStopChange = 0;
        frameBufferWatchShown(0, 0);
    }
}

/* With emuStateLock held: a step back ends, with its watch for another picture. */
static void endBackStep(void)
{
    if (backStep == 2) {
        frameBufferWatchShown(0, 0);
    }
    backRedo = 0;
    backStep = 0;
}

/* The one place emuState is written, with emuStateLock held; with setsDebugger the
** debugger's state follows in the same step. */
static void writeHeld(EmuState state, int setsDebugger)
{
    /* Before the state: the woken thread must not draw a step's frame under the old count. */
    if (emuState == EMU_PAUSED && state == EMU_RUNNING && (frameStopReq || emuSingleStep || backStep)) {
        emuStepSeq++;
        stepActive = 1;
    }
    emuState = state;
    emuStateSeq = emuStateSeq + 1 != 0 ? emuStateSeq + 1 : 1;
    /* A parked thread waits on a slow tick: the resume wakes it at once. */
    if (state == EMU_RUNNING && emuSyncEvent != NULL) {
        archEventSet(emuSyncEvent);
    }
    emuOwnStateSeq = emuStateSeq;
    /* A suspend (menu, window move, mode switch) keeps a frame stop: the machine
    ** runs on to it after the resume rather than running free. */
    if (state != EMU_RUNNING && state != EMU_SUSPENDED) {
        stepActive = 0;
        frameStopReq = 0;
        frameStopNow = 0;
        frameStopWait = 0;
        disarmChange();
        holdFromPause = 0;
        rwPauseReq = 0;
        rwTakeOverReq = 0;
        endBackStep();
    }
    else if (state == EMU_RUNNING) {
        changeGaveUp = 0;
        backGaveUp = 0;
    }
    if (setsDebugger) {
        dbgSetRunState(state == EMU_PAUSED ? DBG_PAUSED : DBG_RUNNING);
    }
}

/* setsDebugger for a pause or a resume: a notify that comes late cannot leave the debugger's
** state stale then. */
static void writeState(EmuState state, int setsDebugger)
{
    archSemaphoreWait(emuStateLock, -1);
    writeHeld(state, setsDebugger);
    archSemaphoreSignal(emuStateLock);
}

/* A change only from the state named, decided and made in one locked step; zero when the
** machine was not in from. Nothing goes to running while a suspend or a start is held. */
static int switchState(EmuState from, EmuState to, int setsDebugger)
{
    int switched;

    archSemaphoreWait(emuStateLock, -1);
    switched = emuState == from && !(to == EMU_RUNNING && (emuHoldSuspended || emuHoldStart));
    if (switched) {
        writeHeld(to, setsDebugger);
    }
    archSemaphoreSignal(emuStateLock);
    return switched;
}

/* Pauses for a frame stop that is still due, checked and made in one locked step so
** a pause and resume in between cannot leave a stale stop behind. */
static int takeFrameStop(void)
{
    int taken;

    archSemaphoreWait(emuStateLock, -1);
    taken = frameStopNow && emuState == EMU_RUNNING;
    if (taken) {
        writeHeld(EMU_PAUSED, 1);
    }
    archSemaphoreSignal(emuStateLock);
    return taken;
}

/* Pauses for a stop the machine met, unless it was stopped meanwhile; checked and made in
** one locked step, so a stop written just before is not overwritten. */
static int takeStop(void)
{
    int taken;

    archSemaphoreWait(emuStateLock, -1);
    taken = emuState != EMU_STOPPED;
    if (taken) {
        writeHeld(EMU_PAUSED, 1);
    }
    archSemaphoreSignal(emuStateLock);
    return taken;
}

int emulatorBackStepStopSoon(void)
{
    int taken;

    archSemaphoreWait(emuStateLock, -1);
    taken = backStep && (emuState == EMU_RUNNING || emuState == EMU_SUSPENDED);
    if (taken && backStep == 2) {
        endBackStep();
        backStep = 1;
    }
    archSemaphoreSignal(emuStateLock);
    return taken;
}

int emulatorPauseIfRunning(void)
{
    if (!switchState(EMU_RUNNING, EMU_PAUSED, 1)) {
        return 0;
    }
    archSoundSuspend();
    archMidiEnable(0);
    return 1;
}

int emulatorResumeIfPaused(void)
{
    /* Leaving a pause, as in emulatorSetState. */
    dbgChangeBegin();
    if (!switchState(EMU_PAUSED, EMU_RUNNING, 1)) {
        return 0;
    }
    archSoundResume();
    archMidiEnable(1);
    return 1;
}

/* Under the state lock, running or paused: arms a frame stop, or with change one on to the
** first frame that differs from the picture (fromShown as frameBufferWatchShown takes it).
** Leaving a pause sets *resumed. */
static void armFrameStop(int change, int fromShown, int* resumed)
{
    if (change) {
        frameStopChange = 1;
        changeFrames = 0;
        changeGaveUp = 0;
        frameBufferWatchShown(1, fromShown);
    }
    frameStopReq = 1;
    frameStopWait = 0;
    if (emuState == EMU_PAUSED) {
        writeHeld(EMU_RUNNING, 1);
        *resumed = 1;
    }
}

void emulatorRequestFrameStop(void)
{
    int resumed = 0;

    dbgChangeBegin();
    archSemaphoreWait(emuStateLock, -1);
    if (backStep) {
        /* A step back under way ends as it is. */
    }
    else if (frameStopChange) {
        disarmChange();
    }
    else if (emuState == EMU_RUNNING || (emuState == EMU_PAUSED && !emuHoldSuspended)) {
        armFrameStop(0, 0, &resumed);
    }
    archSemaphoreSignal(emuStateLock);

    /* Sound stays off: one frame at a time would only stutter. */
    if (resumed) {
        debuggerNotifyEmulatorResume();
    }
}

void emulatorRequestChangeStop(void)
{
    int resumed = 0;
    int fromShown = -1;

    dbgChangeBegin();
    archSemaphoreWait(emuStateLock, -1);
    if (frameStopChange) {
        disarmChange();
    }
    else if (frameStopReq || frameStopNow || backStep) {
        /* A plain frame step or a step back is under way; it ends as it is. */
    }
    else if (emuState == EMU_RUNNING) {
        fromShown = 0;
    }
    else if (emuState == EMU_PAUSED && !emuHoldSuspended) {
        /* Parked, the picture on screen is still and is the reference; paused a moment ago,
        ** the thread may still draw, so it takes the next frame it completes, as when running. */
        fromShown = emuSuspendFlag ? 1 : 0;
    }
    if (fromShown >= 0) {
        armFrameStop(1, fromShown, &resumed);
    }
    archSemaphoreSignal(emuStateLock);

    if (resumed) {
        debuggerNotifyEmulatorResume();
    }
}

int emulatorStartFrameStop(int change)
{
    int resumed = 0;
    int fromShown = -1;

    /* Paused a moment ago, the thread may still draw: once it stops, the picture on screen
    ** can be the reference. */
    if (change && emulatorGetState() == EMU_PAUSED) {
        emulatorWaitParked(100);
    }
    dbgChangeBegin();
    archSemaphoreWait(emuStateLock, -1);
    if (backStep || frameStopReq || frameStopNow || holdFromPause || rwPauseReq) {
        /* Another step or hold is under way: a request would end or toggle it. */
    }
    else if (emuState == EMU_RUNNING) {
        fromShown = 0;
    }
    else if (emuState == EMU_PAUSED && !emuHoldSuspended) {
        fromShown = emuSuspendFlag ? 1 : 0;
    }
    if (fromShown >= 0) {
        armFrameStop(change, fromShown, &resumed);
    }
    archSemaphoreSignal(emuStateLock);

    if (resumed) {
        debuggerNotifyEmulatorResume();
    }
    return fromShown >= 0;
}

void emulatorRequestBackStep(int picture)
{
    int resumed = 0;

    dbgChangeBegin();
    archSemaphoreWait(emuStateLock, -1);
    if (backStep) {
        /* Again while it runs: it stops at the next frame it shows; a step to a set frame goes on. */
        if (backStep != 3) {
            endBackStep();
            backStep = 1;
        }
    }
    /* Parked, the thread is not mid-replay nor drawing; a one-frame step back whose wait for that
    ** timed out still starts when no replay was under way. */
    else if (emuState == EMU_PAUSED && (emuSuspendFlag || (!picture && rwPhase == 0)) &&
             !emuHoldSuspended && !emuPlayReverse && properties->emulation.reverseEnable) {
        if (picture) {
            /* Paused, the picture on screen is still and is the reference. */
            frameBufferWatchShown(1, 1);
        }
        backFromCut = rwCut;
        backArrived = 0;
        recBackShown = 0;
        backFrames = 0;
        backGaveUp = 0;
        /* Set before the state, so the thread woken never runs on forward. */
        backStep = picture ? 2 : 1;
        writeHeld(EMU_RUNNING, 1);
        resumed = 1;
    }
    archSemaphoreSignal(emuStateLock);

    /* Sound stays off: frames replayed would only be heard again. */
    if (resumed) {
        debuggerNotifyEmulatorResume();
    }
}

/* Under emuStateLock: a rewind to vintTime can start now. */
static int rewindToVintAllowed(UInt32 vintTime, int pace)
{
    UInt32 period, shown;

    /* The flag with a pause, under the lock, proves the thread is parked, not just was;
    ** only then is the board read. */
    if (backStep || emuState != EMU_PAUSED || !emuSuspendFlag || emuHoldSuspended || emuPlayReverse ||
        !properties->emulation.reverseEnable || pace) {
        return 0;
    }
    period = boardFrequency() / rwRate();
    shown = rwCut ? rwCutVint : rwShownSane(boardSystemTime(), period);
    return (UInt32)(boardSystemTime() - emuLastVint) <= 2 * period &&
           (Int32)(shown - vintTime) > 0 && boardRewindReaches(vintTime - period * 3 / 2);
}

int emulatorCanRewindToVint(UInt32 vintTime)
{
    int pace = videoManagerActivePacesScreen(), ok;

    archSemaphoreWait(emuStateLock, -1);
    ok = rewindToVintAllowed(vintTime, pace);
    archSemaphoreSignal(emuStateLock);
    return ok;
}

int emulatorRewindToVint(UInt32 vintTime)
{
    int pace, started = 0;

    dbgChangeBegin();
    /* The board's time and snapshots are read with the emulation thread parked. */
    if (!emulatorWaitParked(100)) {
        return 0;
    }
    pace = videoManagerActivePacesScreen();
    archSemaphoreWait(emuStateLock, -1);
    if (rewindToVintAllowed(vintTime, pace)) {
        backTarget = vintTime;
        backFromCut = rwCut;
        backArrived = 0;
        recBackShown = 0;
        backFrames = 0;
        backGaveUp = 0;
        /* Set before the state, so the thread woken never runs on forward. */
        backStep = 3;
        writeHeld(EMU_RUNNING, 1);
        started = 1;
    }
    archSemaphoreSignal(emuStateLock);

    if (started) {
        debuggerNotifyEmulatorResume();
    }
    return started;
}

int emulatorBackStepPending(void)
{
    return backRedo ? 2 : backStep;
}

int emulatorBackStepGaveUp(void)
{
    return backGaveUp;
}

int emulatorFrameStopPending(void)
{
    return frameStopReq || frameStopNow;
}

int emulatorHoldFromPause(void)
{
    return holdFromPause || rwPauseReq;
}

int emulatorIsPausedForUser(void)
{
    return emuState == EMU_PAUSED || stepActive || holdFromPause || rwPauseReq;
}

int emulatorChangeStepArmed(void)
{
    return frameStopChange;
}

int emulatorChangeStepGaveUp(void)
{
    return changeGaveUp;
}

int emulatorChangeStepLimit(void)
{
    return CHANGE_STEP_FRAMES;
}

UInt32 emulatorGetStateSeq(void)
{
    return emuStateSeq;
}

UInt32 emulatorGetStepSeq(void)
{
    return emuStepSeq;
}

UInt32 emulatorOwnStateSeq(void)
{
    return emuOwnStateSeq;
}

int emulatorIsSingleStepping(void) {
    return emuSingleStep;
}

void emulatorSetState(EmuState state) {
    int pauseOrResume = state == EMU_PAUSED || state == EMU_RUNNING;

    /* A held start stays suspended until its holder resumes it. */
    if (emuHoldStart && emuState == EMU_SUSPENDED) {
        return;
    }
    /* Leaving a pause: an agent may be reading the parked machine. */
    if (emuState == EMU_PAUSED && state != EMU_PAUSED) {
        dbgChangeBegin();
    }
    if (state == EMU_RUNNING) {
        archSoundResume();
        archMidiEnable(1);
    }
    else {
        archSoundSuspend();
        archMidiEnable(0);
    }
    if (state == EMU_STEP) {
        state = EMU_RUNNING;
        emuSingleStep = 1;
    }
    if (state == EMU_STEP_BACK) {
        /* Fall back to the state we came from when there is nothing to rewind
        ** to. EMU_STEP_BACK is a request, not a state the rest of the code
        ** knows how to leave: emuState would never reach EMU_PAUSED again. */
        EmuState oldState = emuState;
        state = EMU_RUNNING;
        /* A step too, counted before the restore so a view never sees it under the old count. */
        if (oldState == EMU_PAUSED) {
            emuStepSeq++;
        }
        if (!boardRewindOne()) {
            state = oldState;
        }
        else {
            /* The replay up to the instruction is not shown; its arrival is. */
            recStepBack = 1;
        }
        
    }
    writeState(state, pauseOrResume);
}


int emulatorGetSyncPeriod() {
#ifdef NO_HIRES_TIMERS
    return 10;
#else
    return properties->emulation.syncMethod == P_EMU_SYNCAUTO ||
           properties->emulation.syncMethod == P_EMU_SYNCNONE ? 2 : 1;
#endif
}

#ifndef WII
static int timerCallback(void* timer) {
    if (properties == NULL) {
        return 1;
    }
    else {
        static UInt32 frameCount = 0;
        static UInt32 oldSysTime = 0;
        static UInt32 refreshRate = 50;
        /* The settings file may hold any number; a huge one would wrap the period to 0. */
        int    frameSkip = properties->video.frameSkip < 99 ? properties->video.frameSkip : 99;
        UInt32 framePeriod = (frameSkip + 1) * 1000;
        UInt32 syncPeriod = emulatorGetSyncPeriod();
        UInt32 sysTime = archGetSystemUpTime(1000);
        UInt32 diffTime = sysTime - oldSysTime;
        int syncMethod = emuUseSynchronousUpdate();

        if (diffTime == 0) {
            return 0;
        }

        oldSysTime = sysTime;

        // Update display
        frameCount += refreshRate * diffTime;
        if (frameCount >= framePeriod) {
            frameCount %= framePeriod;
            if (emuState == EMU_RUNNING) {
                int rate = boardGetRefreshRate();
                if (rate > 0) {
                    refreshRate = rate;
                }

                /* Reverse play leaves WaitForSync at its head, before the present the
                ** vblank mode relies on; a frame step back presents itself, and this
                ** keeps the screen up for the steps of the old kind. */
                if (syncMethod == P_EMU_SYNCAUTO || syncMethod == P_EMU_SYNCNONE ||
                    (syncMethod == P_EMU_SYNCTOVBLANK && emuPlayReverse &&
                     properties->emulation.reverseEnable)) {
                    archUpdateEmuDisplay(0);
                }
            }
        }

        if (syncMethod == P_EMU_SYNCTOVBLANKASYNC) {
            archUpdateEmuDisplay(syncMethod);
        }

        // Update emulation
        archEventSet(emuSyncEvent);
    }

    return 1;
}
#endif

static void getDeviceInfo(BoardDeviceInfo* deviceInfo)
{
    int i;

    for (i = 0; i < PROP_MAX_CARTS; i++) {
        strcpy(properties->media.carts[i].fileName, deviceInfo->carts[i].name);
        strcpy(properties->media.carts[i].fileNameInZip, deviceInfo->carts[i].inZipName);
        /* Keep type in sync with fileName so .sta restore + re-insert
        ** doesn't feed a stale type into updateFileHistory. */
        properties->media.carts[i].type = deviceInfo->carts[i].type;
        updateExtendedRomName(i, properties->media.carts[i].fileName, properties->media.carts[i].fileNameInZip);
    }

    for (i = 0; i < PROP_MAX_DISKS; i++) {
        strcpy(properties->media.disks[i].fileName, deviceInfo->disks[i].name);
        strcpy(properties->media.disks[i].fileNameInZip, deviceInfo->disks[i].inZipName);
        updateExtendedDiskName(i, properties->media.disks[i].fileName, properties->media.disks[i].fileNameInZip);
    }

    for (i = 0; i < PROP_MAX_TAPES; i++) {
        strcpy(properties->media.tapes[i].fileName, deviceInfo->tapes[i].name);
        strcpy(properties->media.tapes[i].fileNameInZip, deviceInfo->tapes[i].inZipName);
        updateExtendedCasName(i, properties->media.tapes[i].fileName, properties->media.tapes[i].fileNameInZip);
    }

    properties->emulation.vdpSyncMode      = deviceInfo->video.vdpSyncMode;

}

static void setDeviceInfo(BoardDeviceInfo* deviceInfo)
{
    int i;

    for (i = 0; i < PROP_MAX_CARTS; i++) {
        deviceInfo->carts[i].inserted =  (int)strlen(properties->media.carts[i].fileName);
        deviceInfo->carts[i].type = properties->media.carts[i].type;
        strcpy(deviceInfo->carts[i].name, properties->media.carts[i].fileName);
        strcpy(deviceInfo->carts[i].inZipName, properties->media.carts[i].fileNameInZip);
    }

    for (i = 0; i < PROP_MAX_DISKS; i++) {
        deviceInfo->disks[i].inserted =  (int)strlen(properties->media.disks[i].fileName);
        strcpy(deviceInfo->disks[i].name, properties->media.disks[i].fileName);
        diskSetDirFormat(i, properties->media.disks[i].dirFormat);
        strcpy(deviceInfo->disks[i].inZipName, properties->media.disks[i].fileNameInZip);
    }

    for (i = 0; i < PROP_MAX_TAPES; i++) {
        deviceInfo->tapes[i].inserted =  (int)strlen(properties->media.tapes[i].fileName);
        strcpy(deviceInfo->tapes[i].name, properties->media.tapes[i].fileName);
        strcpy(deviceInfo->tapes[i].inZipName, properties->media.tapes[i].fileNameInZip);
    }

    deviceInfo->video.vdpSyncMode = properties->emulation.vdpSyncMode;
}

static int emulationStartFailure = 0;

static void emulatorPauseCb(void)
{
    emulatorSetState(EMU_PAUSED);
    debuggerNotifyEmulatorPause();
}

static void emulatorThread() {
    int frequency;
    int success = 0;
    int reversePeriod = 0;
    int reverseBufferCnt = 0;
    void* mmcssHandle;

    emuOnThisThread = 1;
    emulatorSetFrequency(properties->emulation.speed, &frequency);

    switchSetFront(properties->emulation.frontSwitch);
    switchSetPause(properties->emulation.pauseSwitch);
    switchSetAudio(properties->emulation.audioSwitch);

    if (properties->emulation.reverseEnable && properties->emulation.reverseMaxTime > 0) {
        int seconds = properties->emulation.reverseMaxTime < EMU_REVERSE_MAX_SECONDS ?
                      properties->emulation.reverseMaxTime : EMU_REVERSE_MAX_SECONDS;
        reversePeriod = 50;
        reverseBufferCnt = seconds * 1000 / reversePeriod;
    }

    mmcssHandle = archThreadBeginEmulationProfile(properties->emulation.priorityBoost);

    success = boardRun(machine,
                       &deviceInfo,
                       mixer,
                       *emuStateName ? emuStateName : NULL,
                       frequency, 
                       reversePeriod,
                       reverseBufferCnt,
                       WaitForSync);

    archThreadEndEmulationProfile(mmcssHandle);
    emuStartWaiting = 0;

    /* The recorder may have rendered on this thread; its buffers die with it. */
    frameBufferClearDeinterlace();

    ledSetAll(0);
    /* Already so when emulatorStop ended the thread; a second write would date its stop. */
    if (emuState != EMU_STOPPED) {
        writeState(EMU_STOPPED, 0);
    }

#ifndef WII
    archTimerDestroy(emuTimer);
#endif

    if (!success) {
        emulationStartFailure = 1;
    }

    archEventSet(emuStartEvent);
}
//extern int xxxx;

/* A cartridge chip the machine now has built in would be a second one; it is taken out. */
static void ejectBuiltInTwins(Properties* properties)
{
    int i;

    for (i = 0; i < PROP_MAX_CARTS; i++) {
        RomType type = properties->media.carts[i].type;
        char* name = properties->media.carts[i].fileName;
        if (name[0] != 0 && romTypeListCartTwin(type, romTypeListCartFromName(name) == type, ROM_UNKNOWN, 0,
                                                properties->emulation.machineName) == CART_TWIN_BUILT_IN) {
            char text[512];
            snprintf(text, sizeof(text), langErrorCartBuiltInRemoved(), romTypeToString(type));
            name[0] = 0;
            properties->media.carts[i].fileNameInZip[0] = 0;
            properties->media.carts[i].type = ROM_UNKNOWN;
            updateExtendedRomName(i, properties->media.carts[i].fileName, properties->media.carts[i].fileNameInZip);
            archCaptureToastInfo(text);
        }
    }
}

void emulatorStart(const char* stateName) {
    /* The stop or start under way still uses the machine and the thread. */
    if (emulatorIsSwitching()) {
        return;
    }
    /* A start builds the machine an agent's hold would read. */
    dbgChangeBegin();
    /* stateName may point to extractToken()'s static argBuf via the
    ** /onearg -> tryLaunchUnknownFile path; machineCreate() below calls
    ** extractToken on machine config and clobbers that buffer, so copy
    ** the path into emuStateName up-front before any such call. */
    strcpy(emuStateName, stateName ? stateName : "");

    /* A state brings back what the MSX remembered of a disk, and that must
    ** not be written to a host medium. */
    if (emuStateName[0] != 0) {
        diskWithdrawHostMedia();
    }
    diskDirStart(emuStateName[0] != 0, emuState == EMU_STOPPED);
        dbgEnable();

    archEmulationStartNotification();
//xxxx = 0;
    emulatorResume();

    emuExitFlag = 0;

    mixerIsChannelTypeActive(mixer, MIXER_CHANNEL_MOONSOUND, 1);
    mixerIsChannelTypeActive(mixer, MIXER_CHANNEL_YAMAHA_SFG, 1);
    mixerIsChannelTypeActive(mixer, MIXER_CHANNEL_MSXAUDIO, 1);
    mixerIsChannelTypeActive(mixer, MIXER_CHANNEL_MSXMUSIC, 1);
    mixerIsChannelTypeActive(mixer, MIXER_CHANNEL_SCC, 1);


    properties->emulation.pauseSwitch = 0;
    switchSetPause(properties->emulation.pauseSwitch);

    machine = machineCreate(properties->emulation.machineName);

    if (machine == NULL) {
        char machinesDir[PROP_MAXPATH];
        strcpy(machinesDir, machineGetDirectory());
        /* archShowStartEmuFailDialog shows the reason; a follow-up
        ** archEmulationStartFailure would stack a second identical dialog. */
        archShowStartEmuFailDialog(properties->emulation.machineName);
        /* Another start may have gone through while the dialog was open. */
        if (emuState != EMU_STOPPED) {
            return;
        }
        /* The user can switch to another Machines folder in the dialog. */
        if (strcmp(machinesDir, machineGetDirectory()) != 0) {
            machine = machineCreate(properties->emulation.machineName);
        }
    }
    if (machine == NULL) {
        archEmulationStopNotification();
        writeState(EMU_STOPPED, 0);
        return;
    }

    boardSetMachine(machine);
    boardSetYm2413Oversampling(properties->sound.chip.ym2413Oversampling);
    boardSetY8950Oversampling(properties->sound.chip.y8950Oversampling);
    boardSetMoonsoundOversampling(properties->sound.chip.moonsoundOversampling);
    /* Push the OPLL analog filter cutoffs into the YM2413 global so the
    ** chip picks them up at create time and Hot-applied changes survive
    ** machine restarts.  Preset modes resolve to documented Hz values;
    ** Custom uses the explicit fields the user edited. */
    {
        int lpf = 0, hpf = 0;
        propertiesGetOpllFilterHz(properties->sound.chip.ym2413AnalogFilterMode,
                                  &properties->sound.chip, &lpf, &hpf);
        ym2413AnalogFilterSet(lpf, hpf);
    }
    if (stateName == NULL) {
        ejectBuiltInTwins(properties);
    }

#ifndef NO_TIMERS
#ifndef WII
    emuSyncEvent  = archEventCreate(0);
#endif
    emuStartEvent = archEventCreate(0);
#ifndef WII
    emuTimer = archCreateTimer(emulatorGetSyncPeriod(), timerCallback);
    emuTimerParked = 0;
#endif
#endif

    setDeviceInfo(&deviceInfo);

    inputEventReset();

    archSoundResume();
    archMidiEnable(1);

    /* The emulation thread is not running: a reverse play step of the last machine ends. */
    rwPhase = 0;
    rwCut = 0;
    recStepBack = 0;
    emuWaitGen++;
    emuStartWaiting = 1;
    writeState(EMU_PAUSED, 0);
    emulationStartFailure = 0;

    clearlog();

#ifdef SINGLE_THREADED
    emuState = EMU_RUNNING;
    emulatorThread();

    if (emulationStartFailure) {
        archEmulationStopNotification();
        emuState = EMU_STOPPED;
        archEmulationStartFailure();
    }
#else
    emuThread = archThreadCreate(emulatorThread, THREAD_PRIO_HIGH);

    /* A held start waits until the machine is parked or has failed; while it loads, the
    ** thread may send to this one's windows (building a video chip updates the menu). */
    if (emuThread == NULL) {
        emuStartWaiting = 0;
        emulationStartFailure = 1;
    }
    else if (emuHoldStart) {
        emuStartHeld = 1;
        if (!archEventWaitDelivering(emuStartEvent, emuThread)) {
            emulationStartFailure = 1;
        }
        emuStartHeld = 0;
    }
    else {
        archEventWait(emuStartEvent, 3000);
    }

    if (emulationStartFailure) {
        archEmulationStopNotification();
        writeState(EMU_STOPPED, 0);
        archEmulationStartFailure();
    }
    if (emuState != EMU_STOPPED) {
        getDeviceInfo(&deviceInfo);

        strcpy(properties->emulation.machineName, machine->name);

        debuggerNotifyEmulatorStart();

        writeState(emuHoldStart ? EMU_SUSPENDED : EMU_RUNNING, 0);
    }
#endif
}

int emulatorIsSwitching(void)
{
    return emuStopping || emuStartHeld;
}

void emulatorStop() {
    /* The start goes on after this returns; its machine has not run, so it has nothing to save. */
    if (emuStartHeld) {
        return;
    }
    /* The machine is about to be destroyed: no agent may be reading it. */
    dbgChangeBegin();
    if (emuState == EMU_STOPPED) {
        /* Called from inside the stop below: the saves are written on return; it does the rest. */
        if (emuStopping && emuThread != NULL) {
            archThreadJoin(emuThread, -1);
        }
        return;
    }

    /* Stopped first, so the stop posted below carries the seq of this transition. */
    writeState(EMU_STOPPED, 0);

    debuggerNotifyEmulatorStop();

    /* Same wake as emulatorSuspend: an emu thread waiting for a present ack
    ** leaves the wait at once and parks at its next WaitForSync. */
    archEmuSuspendSignal();
    while (!emuSuspendFlag) {
        archThreadSleep(1);
    }

    emuExitFlag = 1;
#ifndef WII
    archEventSet(emuSyncEvent);
#endif
    emuStopping = 1;
    archSoundSuspend();
    /* No limit: the thread is writing the machine's save files. */
    archThreadJoin(emuThread, -1);
    /* emu thread's boardRun exit ran boardCaptureDestroy -> boardCaptureStop;
    ** surface the record-end toast the menu Stop path already shows. */
    actionReplayFlushCompletionToast();
    archMidiEnable(0);
    machineDestroy(machine);
    archThreadDestroy(emuThread);
    emuThread = NULL;
    /* The emulation thread is gone; the lock starts over. */
    mixerResetLayoutLock(mixer);
    {
        EmuTapFn tap = emuTap;
        if (tap) {
            tap(EMU_TAP_STOPPED);
        }
    }
#ifndef WII
    archEventDestroy(emuSyncEvent);
#endif
    archEventDestroy(emuStartEvent);

    // Reset active indicators in mixer
    mixerIsChannelTypeActive(mixer, MIXER_CHANNEL_MOONSOUND, 1);
    mixerIsChannelTypeActive(mixer, MIXER_CHANNEL_YAMAHA_SFG, 1);
    mixerIsChannelTypeActive(mixer, MIXER_CHANNEL_MSXAUDIO, 1);
    mixerIsChannelTypeActive(mixer, MIXER_CHANNEL_MSXMUSIC, 1);
    mixerIsChannelTypeActive(mixer, MIXER_CHANNEL_SCC, 1);

    archEmulationStopNotification();

    dbgDisable();
    dbgPrint();
    savelog();
    emuStopping = 0;
}



/* emulation.speed is a log scale: 0 = 10%, 50 = 3.579MHz (100%), 100 =
   1000%.  Shared so the property page and theme tooltips cannot drift
   from the clock the board is actually given. */
int emulatorLogFrequencyToHz(int logFrequency) {
    if (logFrequency < 0)   logFrequency = 0;
    if (logFrequency > 100) logFrequency = 100;
    return (int)(3579545 * pow(2.0, (logFrequency - 50) / 15.0515));
}

/* Percent of the stock clock, clamped to the 10 to 1000 the property accepts. */
int emulatorPercentToLogFrequency(int percent) {
    if (percent < 10)   percent = 10;
    if (percent > 1000) percent = 1000;
    return (int)(50.0 + 15.0515 * log((double)percent / 100.0) / log(2.0) + 0.5);
}

void emulatorSetFrequency(int logFrequency, int* frequency) {
    /* Max speed counts from 100%: a slower speed set while it lasts waits for its end. */
    int normal = emulatorPercentToLogFrequency(100);
    if (emuMaxSpeed && logFrequency < normal) {
        logFrequency = normal;
    }
    emuFrequency = emulatorLogFrequencyToHz(logFrequency);

    if (frequency != NULL) {
        *frequency  = emuFrequency;
    }

    boardSetFrequency(emuFrequency);
}

/* A pauser writes the state under the lock, a full fence, before it reads the flag; this
** clears the flag, fences and reads the state, so one of the two sees the other. Non-zero,
** with the flag set again, when the thread is to stay parked. */
static int stayParked(void)
{
    emuSuspendFlag = 0;
    archMemoryBarrier();
    if (emuExitFlag || emuState == EMU_RUNNING) {
        return 0;
    }
    emuSuspendFlag = 1;
    emuWaitGen++;
    return 1;
}

int emulatorWaitParked(int timeoutMs)
{
    UInt32 start = archGetSystemUpTime(1000);

    while (!emuSuspendFlag) {
        if (emuState != EMU_PAUSED || (int)(archGetSystemUpTime(1000) - start) >= timeoutMs) {
            return 0;
        }
        archThreadSleep(1);
    }
    return emuState == EMU_PAUSED;
}

int emulatorSuspend() {
    int signalled = 0;

    /* Whatever the state: what follows a suspend often changes the machine. */
    dbgChangeBegin();
    for (;;) {
        if (emuState == EMU_PAUSED || emuState == EMU_SUSPENDED) {
            /* Paused or suspended a moment ago, the thread may still run guest code up to its next
            ** WaitForSync. Not waited for on that thread, nor during a start: it may send to this one. */
            if (emuOnThisThread || emuStartWaiting) {
                return 0;
            }
            /* The flag read after the state read, so a flag seen set is one stayParked keeps. */
            archMemoryBarrier();
            if (emuSuspendFlag) {
                return 0;
            }
            if (!signalled) {
                archEmuSuspendSignal();
                signalled = 1;
            }
            archThreadSleep(1);
            continue;
        }
        if (emuState != EMU_RUNNING) {
            return 0;
        }
        RACE_TEST_POINT(RACE_SUSPEND_CHECK);
        /* Locked: a pause made since the look above is waited for as one. */
        if (switchState(EMU_RUNNING, EMU_SUSPENDED, 0)) {
            break;
        }
    }
    /* An emu thread waiting for a present ack leaves the wait at once and parks
    ** at its next WaitForSync, instead of running out the ack timeout. */
    archEmuSuspendSignal();
    while (!emuSuspendFlag) {
        archThreadSleep(1);
    }
    archSoundSuspend();
    archMidiEnable(0);
    return 1;
}

/* While the machine is parked, a tick only has to notice the resume: a 1 ms
** timer would otherwise wake a paused machine a thousand times a second. */
#define EMU_PARKED_SYNC_MS 10

static void setTimerParked(int parked)
{
#if !defined(NO_TIMERS) && !defined(WII)
    if (parked != emuTimerParked &&
        archTimerSetPeriod(emuTimer, parked ? EMU_PARKED_SYNC_MS : emulatorGetSyncPeriod())) {
        emuTimerParked = parked;
    }
#endif
}

static void waitSyncTick(void)
{
    setTimerParked(emuState != EMU_RUNNING && !emuExitFlag);
    /* Bounded, so a timer lost to a failed switch is retried rather than waited on. */
    archEventWait(emuSyncEvent, 100);
}

/* Parked in WaitForSync, waits there for the resume. Elsewhere, such as inside a VDP frame
** end, returns at once, non-zero unless running: the thread leaves the wait and parks at its
** next WaitForSync, so nothing saved meanwhile catches a device halfway. */
int emuWaitForResume(void) {
    if (!emuSuspendFlag) {
        return emuState != EMU_RUNNING;
    }
    emuWaitGen++;
    while (emuState != EMU_RUNNING && !emuExitFlag) {
        waitSyncTick();
        EMU_TAP_IF_IDLE();
    }
    setTimerParked(0);
    return emuExitFlag;
}

void emulatorHoldSuspended(int hold) {
    emuHoldSuspended = hold;
}

void emulatorHoldStart(int hold) {
    emuHoldStart = hold;
}

void emulatorResume() {
    /* The suspended thread is parked and does not read it; its clock starts over as it runs. */
    if (emuState == EMU_SUSPENDED && !emuHoldSuspended && !emuHoldStart) {
        emuSysTime = 0;
    }
    /* Locked: only a suspend ends here, not a state another thread set since. */
    if (switchState(EMU_SUSPENDED, EMU_RUNNING, 0)) {
        /* A step or reverse play stays silent as it began; a step begun while running ends in a
        ** pause soon anyway. */
        if (!backStep && !frameStopReq && !frameStopNow && !rwPauseReq && !emuPlayReverse) {
            archSoundResume();
            archMidiEnable(1);
        }
        archUpdateEmuDisplay(0);
    }
}

int emulatorGetCurrentScreenMode()
{
    return lastScreenMode;
}

void emulatorRestart() {
    Machine* machine = machineCreate(properties->emulation.machineName);

    emulatorStop();
    if (machine != NULL) {
        boardSetMachine(machine);
        machineDestroy(machine);
    }
}

void emulatorRestartSound() {
    /* 2ch unconditionally; mono/stereo is a mixer flag, so toggling it
    ** does not restart the driver. */
    emulatorSuspend();
    archSoundDestroy();
    archSoundCreate(mixer, 44100, properties->sound.bufSize, 2);
    emulatorResume();
}

int emulatorGetCpuOverflow() {
    int overflow = emuTimeOverflow;
    emuTimeOverflow = 0;
    return overflow;
}

void emulatorSetMaxSpeed(int enable) {
    int was = emuMaxSpeed;

    emuMaxSpeed = enable;
    /* The speed setting applies again, with or without the floor max speed sets on it. */
    if (!was != !enable) {
        emulatorSetFrequency(properties->emulation.speed, NULL);
    }
}

int  emulatorGetMaxSpeed() {
    return emuMaxSpeed;
}

int emulatorIsFastForwarding(void)
{
    return emuMaxSpeed || emuMaxEmuSpeed;
}

void emulatorPlayReverse(int enable)
{
    /* MIDI too: the frames replayed would send their messages again. */
    if (enable) {
        archSoundSuspend();
        archMidiEnable(0);
        rwTakeOverReq = 0;
    }
    else {
        int running;

        /* Only reverse play that ran, and not when it ends in a pause: begun from one under
        ** another hold, or a stop is due. Read locked, so a pause made meanwhile clears it. */
        archSemaphoreWait(emuStateLock, -1);
        running = emuState == EMU_RUNNING;
        rwTakeOverReq = (running || emuState == EMU_SUSPENDED) && emuPlayReverse &&
                        !holdFromPause && !rwPauseReq && !frameStopReq && !frameStopNow;
        archSemaphoreSignal(emuStateLock);
        /* A rewind while paused leaves the machine paused, and silent. */
        if (running) {
            archSoundResume();
            archMidiEnable(1);
        }
    }
    emuPlayReverse = enable;
    /* A rewind does not reach the sync that takes a frame stop, so a pending one
    ** pauses here instead: a step must never end up running free. */
    if (enable) {
        int pending;
        archSemaphoreWait(emuStateLock, -1);
        /* Suspended, it is kept for after the resume and the rewind. */
        pending = (frameStopReq || frameStopNow || backStep) && emuState != EMU_SUSPENDED;
        if (pending) {
            frameStopReq = 0;
            frameStopNow = 0;
            frameStopWait = 0;
            disarmChange();
            endBackStep();
        }
        archSemaphoreSignal(emuStateLock);
        if (pending) {
            emulatorPauseIfRunning();
        }
    }
}

int  emulatorGetPlayReverse()
{
    return emuPlayReverse;
}

int emulatorDropsStops(void)
{
    return (emuPlayReverse && properties->emulation.reverseEnable) || rwPhase != 0 || backStep;
}

void emulatorHoldBegin(int reverse)
{
    int resumed = 0;

    dbgChangeBegin();
    if (reverse) {
        archSoundSuspend();
        archMidiEnable(0);
        rwTakeOverReq = 0;
        emuPlayReverse = 1;
    }
    archSemaphoreWait(emuStateLock, -1);
    if (emuState == EMU_RUNNING && (frameStopReq || frameStopNow || backStep)) {
        /* A frame step under way is taken over, and ends as a hold from a pause does;
        ** max speed is heard then, so it is no longer a step. */
        stepActive = 0;
        frameStopReq = 0;
        frameStopNow = 0;
        frameStopWait = 0;
        disarmChange();
        endBackStep();
        holdFromPause = 1;
        resumed = !reverse;
    }
    else if (emuState == EMU_PAUSED && !emuHoldSuspended) {
        writeHeld(EMU_RUNNING, 1);
        holdFromPause = 1;
        resumed = 2;
    }
    archSemaphoreSignal(emuStateLock);

    /* Max speed is heard as when running; reverse play stays silent. */
    if (resumed && !reverse) {
        archSoundResume();
        archMidiEnable(1);
    }
    if (resumed == 2) {
        debuggerNotifyEmulatorResume();
    }
}

void emulatorHoldEnd(int reverse)
{
    int fromPause;

    archSemaphoreWait(emuStateLock, -1);
    /* A suspend keeps the stop for after the resume, as it keeps a frame stop. */
    fromPause = holdFromPause && (emuState == EMU_RUNNING || emuState == EMU_SUSPENDED);
    holdFromPause = 0;
    if (fromPause && reverse) {
        rwPauseReq = 1;
    }
    else if (fromPause) {
        frameStopReq = 1;
        frameStopWait = 0;
    }
    archSemaphoreSignal(emuStateLock);

    if (!reverse) {
        emulatorSetMaxSpeed(0);
    }
    else if (!fromPause) {
        emulatorPlayReverse(0);
    }
    else {
        /* Set after the request, so the run never goes on past the frame shown. */
        emuPlayReverse = 0;
    }
}

void emulatorResetMixer() {
    // Reset active indicators in mixer
    mixerIsChannelTypeActive(mixer, MIXER_CHANNEL_MOONSOUND, 1);
    mixerIsChannelTypeActive(mixer, MIXER_CHANNEL_YAMAHA_SFG, 1);
    mixerIsChannelTypeActive(mixer, MIXER_CHANNEL_MSXAUDIO, 1);
    mixerIsChannelTypeActive(mixer, MIXER_CHANNEL_MSXMUSIC, 1);
    mixerIsChannelTypeActive(mixer, MIXER_CHANNEL_SCC, 1);
    mixerIsChannelTypeActive(mixer, MIXER_CHANNEL_PCM, 1);
    mixerIsChannelTypeActive(mixer, MIXER_CHANNEL_IO, 1);
}

/* Counted in RefreshScreen, once per VDP frame. Not in emulatorSyncScreen,
** which runs once per sync slice on the sync-to-vblank path. */
static UInt32 emuFramesRun;
/* The last frame that ran while the minimized window skipped drawing; 0 if none. */
static UInt32 emuLastFrameNotDrawn;

UInt32 emulatorGetFramesRun(void)
{
    return emuFramesRun;
}

UInt32 emulatorGetMachineFrame(void)
{
    return vdpGetMachineFrame();
}

UInt32 emulatorGetFramesDrawnSinceMinimized(void)
{
    return emuLastFrameNotDrawn != 0 ? emuFramesRun - emuLastFrameNotDrawn : 0xFFFFFFFF;
}

int emulatorSyncScreen()
{
    int rv = 0;
    emuFrameskipCounter--;
    if (emuFrameskipCounter < 0) {
        rv = archUpdateEmuDisplay(properties->emulation.syncMethod);
        if (rv) {
            emuFrameskipCounter = properties->video.frameSkip;
        }
    }
    return rv;
}


void emulatorRefreshFromSource() {
    if (emuUseSynchronousUpdate() == P_EMU_SYNCFRAMES && emuState == EMU_RUNNING) {
        emulatorSyncScreen();
    }
}

/* At a shown frame end, or a machine VDP frame end (machineFrame; shown when it presents
** the frame): a step ends at a shown one, unchanged ones pass while waiting for a
** change, and a few machine ones without a shown one end it. The sync is brought forward. */
static void frameStepAtFrameEnd(int shown, int machineFrame)
{
    int ended = 0;

    if (!frameStopReq || !emulatorIsEmuThread() || rwPhase == 1) {
        return;
    }
    archSemaphoreWait(emuStateLock, -1);
    if (frameStopReq) {
        /* Waiting for a change that does not come ends as a plain frame step. */
        if (frameStopChange && machineFrame && ++changeFrames >= CHANGE_STEP_FRAMES &&
            !(shown && frameBufferShownChanged())) {
            disarmChange();
            changeGaveUp = 1;
        }
        if (shown && frameStopChange && !frameBufferShownChanged()) {
            frameStopWait = 0;
        }
        else if (shown || ++frameStopWait >= 3) {
            frameStopReq  = 0;
            frameStopNow  = 1;
            frameStopWait = 0;
            disarmChange();
            ended = 1;
        }
    }
    archSemaphoreSignal(emuStateLock);
    if (ended) {
        boardSyncSoon();
    }
}

/* Called by the VDP every frame; presented: emulatorShownDisplayEnded showed it already;
** vintShows: it will show the next one at its end of active display. A shown source that
** paces the screen calls emulatorRefreshFromSource instead; the mode still follows the VDP. */
void RefreshScreen(int screenMode, int presented, int vintShows) {
    EmuTapFn tap = emuTap;

    lastScreenMode = screenMode;
    /* A frame replayed on the way back was run before; it is not shown here either. */
    if (emulatorRewindReplaying()) {
        return;
    }
    if (tap) {
        tap(EMU_TAP_FRAME);
    }

    emuFramesRun++;
    if (!vdpGetDisplayEnable()) {
        emuLastFrameNotDrawn = emuFramesRun;
    }
    if (!presented && vintShows && emuOnThisThread) {
        /* Just flipped: the frame on screen is the one that ended its active display last. */
        rwShownVint = emuLastVint;
        rwCut = 0;
    }

    if (!videoManagerActivePacesScreen() && !presented) {
        emulatorRefreshFromSource();
        /* A step asked for after the end of active display runs on to the next one. */
        frameStepAtFrameEnd(!vintShows, 1);
    }
    else {
        frameStepAtFrameEnd(0, 1);
    }
}

void emulatorShownFrameEnded(void)
{
    frameStepAtFrameEnd(1, 0);
}

int emulatorShownDisplayEnded(int ready, int shown, void (*show)(void* ref), void* ref)
{
    if (!emulatorIsEmuThread()) {
        return 0;
    }
    /* Only the source on screen sets the frames reverse play steps by. */
    if (shown) {
        emuLastVint = boardSystemTime();
    }
    if (rwPhase == 1) {
        /* A frame begun after the load, at or past the earliest one to stop at. */
        if (!ready || !shown || (Int32)(emuLastVint - rwLo) < 0) {
            return 0;
        }
        show(ref);
        /* Presented as the sync mode does; the timer only repaints in some of them. */
        if (emuUseSynchronousUpdate() == P_EMU_SYNCFRAMES) {
            emulatorRefreshFromSource();
        }
        else {
            archUpdateEmuDisplay(0);
        }
        rwShownVint = emuLastVint;
        rwCut = 0;
        rwPhase = 2;
        backArrived = backStep != 0;
        /* A step back only knows at its end whether this is the frame it stops at. */
        if (backStep) {
            recBackShown = 1;
        }
        else {
            recordArrive(1, 0);
        }
        boardSyncSoon();
        return 1;
    }
    if (!frameStopReq || !ready || !shown) {
        return 0;
    }
    show(ref);
    emulatorRefreshFromSource();
    rwShownVint = emuLastVint;
    rwCut = 0;
    frameStepAtFrameEnd(1, 0);
    return 1;
}

#ifndef NO_TIMERS

#ifdef WII

static int WaitForSync(int maxSpeed, int breakpointHit)
{
    UInt32 diffTime;

    emuMaxEmuSpeed = maxSpeed;

    emuSuspendFlag = 1;

    archPollInput();

    if (emuState != EMU_RUNNING) {
        archEventSet(emuStartEvent);
        archThreadSleep(100);
        emuSuspendFlag = 0;
        return emuExitFlag ? -1 : 0;
    }

    emuSuspendFlag = 0;

    if (emuSingleStep) {
        diffTime = 0;
    }else{
        diffTime = 20;
    }

    if (emuMaxSpeed || emuMaxEmuSpeed) {
        diffTime *= 10;
    }

    return emuExitFlag ? -1 : diffTime;
}

#else

/* WaitReverse returns it to have WaitForSync go on as it does when running. */
#define RW_RUN_ON 0x7fffffff

/* A disk boost goes off and on with every sector; a recording keeps it on until it has
** been off this long, so its mode does not flutter. */
#define REC_FAST_HOLD_MS 200

static int recordFast(void)
{
    static int    fast;
    static UInt32 lastFast;
    UInt32 now = archGetSystemUpTime(1000);

    if (emuMaxSpeed || emuMaxEmuSpeed) {
        fast = 1;
        lastFast = now;
    }
    else if (fast && now - lastFast >= REC_FAST_HOLD_MS) {
        fast = 0;
    }
    return fast;
}

/* Holds the mix at normal speed while a recording asks for it, from this thread so it
** never changes mid-run. Non-zero while the board runs faster than the mix, so the
** output drops what it cannot play, as in fast-forward. */
static int recordNormalSpeed(int sliceMs)
{
    static int held;
    int on = sliceMs > 0;

    if (on != held) {
        held = on;
        mixerSetRecordFrequency(on ? 3579545 : 0);
    }
    return on && emuFrequency > 3579545;
}

/* Wall ms a sync may hand out while a recording at normal speed holds runs to sliceMs
** of emulated time; the board converts them at the speed setting. */
static UInt32 recordNormalLimit(UInt32 diffTime, int sliceMs)
{
    UInt32 limit;

    if (sliceMs <= 0) {
        return diffTime;
    }
    limit = (UInt32)((UInt64)sliceMs * 3579545 / emuFrequency);
    if (limit == 0) {
        limit = 1;
    }
    return diffTime < limit ? diffTime : limit;
}

/* How long a sync waits for a recording at normal speed to make room; after it the run
** goes on and the frames that do not fit are dropped. */
#define REC_ROOM_WAIT_MS 500

/* A recording at normal speed holds the emulation to its encoder's pace: the next run
** waits for room, until a pause or the exit is asked, or the limit. Non-zero when it
** waited and is still running, so the time waited is not taken for an overrun. */
static int recordWaitRoom(int sliceMs)
{
    EmuRecordRoomFn fn = emuRecordRoom;
    UInt32 start;

    if (fn == NULL || sliceMs <= 0 || fn(0)) {
        return 0;
    }
    start = archGetSystemUpTime(1000);
    while (!fn(10)) {
        if (emuExitFlag || emuState != EMU_RUNNING) {
            return 0;
        }
        if (archGetSystemUpTime(1000) - start >= REC_ROOM_WAIT_MS) {
            break;
        }
    }
    return 1;
}

/* The mode a live recording takes for the run handed out now. */
static EmuRecMode recordMode(void)
{
    if (backStep) {
        return EMU_REC_BACKSTEP;
    }
    if (emulatorDropsStops()) {
        return EMU_REC_HOLD_REV;
    }
    if (stepActive) {
        return EMU_REC_STEP;
    }
    return recordFast() ? EMU_REC_FAST : EMU_REC_FORWARD;
}

/* Board ticks as the ms a negative WaitForSync result covers, rounded up: the sync
** converts them with the board clock, which follows the speed setting. */
static int rwTicksToMs(UInt32 ticks)
{
    UInt64 freq = (UInt64)emuFrequency * (boardFrequency() / 3579545);
    return (int)(((UInt64)ticks * 1000 + freq - 1) / freq);
}

/* A reverse play hold that began from a pause pauses at the sync after it ends. */
static void takeReversePause(void)
{
    archSemaphoreWait(emuStateLock, -1);
    if (rwPauseReq && emuState == EMU_RUNNING) {
        rwPauseReq = 0;
        frameStopNow = 1;
    }
    archSemaphoreSignal(emuStateLock);
}

/* A step back that cannot go on pauses at the sync, on the frame shown. */
static void backStepGivesUp(void)
{
    int ended = 0;

    archSemaphoreWait(emuStateLock, -1);
    if (backStep && emuState == EMU_RUNNING) {
        /* A redo that cannot go on leaves the frame found on screen. */
        if (!backRedo) {
            backGaveUp = 1;
        }
        frameStopNow = 1;
        endBackStep();
        ended = 1;
    }
    archSemaphoreSignal(emuStateLock);
    if (ended) {
        recordArrive(recBackShown, 1);
    }
}

/* A step back went a frame further, to one it showed or, ranOut, to one it could not reach.
** Non-zero when it ends there, pausing at the sync; zero also when it goes on to replay the frame
** found for the lead. */
static int backStepEnds(int ranOut)
{
    int changed, ends = 0;

    archSemaphoreWait(emuStateLock, -1);
    if (backStep && emuState == EMU_RUNNING) {
        backFrames++;
        changed = backStep == 2 && !ranOut && frameBufferShownChanged();
        ends = backStep != 2 || changed || backFrames >= CHANGE_STEP_FRAMES;
        if (ends && !changed && backStep == 2 && backFrames >= CHANGE_STEP_FRAMES) {
            backGaveUp = 2;
        }
        else if (ends && !changed && ranOut && !backRedo) {
            backGaveUp = 1;
        }
        /* Found, with a lead hook: the frame is replayed once more as a step to a set frame,
        ** decided here so a press or a suspend in between cannot carry the search on. */
        if (changed && emuRewindLead != NULL && !backRedo) {
            frameBufferWatchShown(0, 0);
            backRedo = 1;
            backTarget = rwShownVint;
            backStep = 3;
            ends = 0;
        }
        if (ends) {
            frameStopNow = 1;
            endBackStep();
        }
    }
    archSemaphoreSignal(emuStateLock);
    return ends;
}

/* The board time a step stopping at stopAt loads at or before: usual, or earlier when the
** lead hook asks, by at most a second. */
static UInt32 rewindLoadAt(UInt32 stopAt, UInt32 usual)
{
    EmuRewindLeadFn fn = emuRewindLead;
    UInt32 r, lead;

    if (fn == NULL) {
        return usual;
    }
    r = fn(stopAt);
    if ((Int32)(r - stopAt) >= 0) {
        return usual;
    }
    lead = r - boardFrequency() / 1000;
    if ((Int32)(lead - usual) > 0) {
        return usual;
    }
    /* Measured as a distance, so a lead from long ago cannot wrap past the limit. */
    if ((UInt32)(usual - lead) > boardFrequency()) {
        lead = usual - boardFrequency();
    }
    return lead;
}

/* A replay runs in slices of at most this many ms, so the sync can take a suspend between. */
#define RW_SLICE_MS 20

static int rwSlice(UInt32 ticks)
{
    int ms = rwTicksToMs(ticks);
    return ms > RW_SLICE_MS ? -RW_SLICE_MS : -ms;
}

/* One step of reverse play, at the refresh rate: loads a snapshot and runs it on to the end
** of active display of the frame RW_HOLD_FRAMES back from the one on screen (one back for a step
** back), or of backTarget's frame for a step to a set frame, where emulatorShownDisplayEnded shows it. */
static int WaitReverse(void)
{
    UInt32 period, now, step, due, usual, loadAt;
    int rate;
    int fallback;
    int ranOut = 0;
    int backKind;
    int back;

    boardEnableSnapshots(0);
    if (emuState != EMU_RUNNING || emuExitFlag) {
        /* Stopped mid-replay: the next step starts from here, never runs past the target.
        ** Suspended (a menu, a window move), the replay goes on after the resume. */
        if (rwPhase == 1 && !(emuState == EMU_SUSPENDED && !emuExitFlag)) {
            rwPhase = 2;
            rwCut = 1;
            rwCutVint = rwShownVint;
            rwShownVint = rwShortVint;
            /* An early load keeps snapshots that may now lie ahead of the machine. */
            boardRewindForget(boardSystemTime());
        }
        return RW_RUN_ON;
    }
    /* A breakpoint or another sync before the replay ends: run on to the frame. */
    if (rwPhase == 1 && (Int32)(rwBudgetEnd - boardSystemTime()) > 0) {
        emulatorTap(EMU_TAP_REPLAY);
        return rwSlice(rwBudgetEnd - boardSystemTime());
    }
    /* Arrived: the machine is at the frame on screen, so tools copy it as they do when paused. */
    if (rwPhase == 2) {
        emulatorTap(EMU_TAP_IDLE);
    }

    rate = rwRate();
    period = boardFrequency() / rate;
    if (rwPhase == 1) {
        /* Ran out before the frame: never on into the future, but a frame back from here.
        ** Stopped short of the frame on screen (a step to a set frame), that frame stays shown. */
        if (rwBudgetEnd != rwShownVint) {
            rwCut = 1;
            rwCutVint = rwShownVint;
        }
        rwShownVint = rwShortVint;
        rwPhase = 2;
        ranOut = 1;
    }
    if (backStep && (backArrived || ranOut) && backStepEnds(ranOut)) {
        rwPhase = 0;
        recordArrive(recBackShown, 1);
        return RW_RUN_ON;
    }
    backArrived = 0;

    /* Real time in ms times the rate, so a frame is 1000; the speed setting has no say. */
    step = 1000;
    if (!backStep) {
        now = archGetSystemUpTime(1000) * rate;
        /* More than a frame late, or a time left from an earlier rewind: from now. */
        if ((Int32)(now - rwDue) > (Int32)step || (Int32)(rwDue - now) > 50 * rate) {
            rwDue = now;
        }
        while ((Int32)(rwDue - now) > 0 && emuPlayReverse) {
            archEventWait(emuSyncEvent, -1);
            if (emuState != EMU_RUNNING || emuExitFlag) {
                return RW_RUN_ON;
            }
            now = archGetSystemUpTime(1000) * rate;
        }
    }
    emuSysTime = archGetSystemUpTime(1000);

    if (!emuPlayReverse && !backStep) {
        rwPhase = 0;
        return RW_RUN_ON;
    }

    /* The source on screen has no end of active display to stop at (it does not tell one,
    ** as a V9990 does not): every 50 ms, RW_HOLD_FRAMES 50 ms snapshots back, of which its own
    ** frames come out as they may. */
    now = boardSystemTime();
    fallback = (Int32)(now - emuLastVint) < 0 || now - emuLastVint > 2 * period;
    if (backStep) {
        /* A step back needs a frame to stop at. */
        if (fallback) {
            backStepGivesUp();
            rwPhase = 0;
            return RW_RUN_ON;
        }
    }
    else {
        rwDue += fallback ? 50 * rate : step;
    }

    if (backStep && backFromCut) {
        /* The cut replay stopped short of the frame on screen, which may lie ahead of the board
        ** time; taken once, so a step that runs out goes on back from rwShortVint. */
        rwShownVint = rwCutVint;
        rwCut = 0;
    }
    else {
        rwShownVint = rwShownSane(now, period);
    }
    /* Half a frame before the display end to stop at, the first one run past it. */
    back = backStep ? 1 : RW_HOLD_FRAMES;
    rwLo = rwShownVint - period * (2 * back + 1) / 2;
    rwShortVint = rwShownVint - period * 3 / 2;
    rwPhase = 0;
    backFromCut = 0;

    /* From before the start of the frame to stop at, so it is drawn whole. A search back to a
    ** screen update runs many steps, so they never ask to start earlier; its replay of the frame
    ** found does. */
    usual = rwShownVint - period * (2 * back + 3) / 2;
    backKind = backStep;
    if (backKind == 3) {
        /* Half a frame either side of the target, so only its own display end falls inside. */
        rwLo = backTarget - period / 2;
        rwShortVint = rwLo;
        usual = backTarget - period * 3 / 2;
    }
    loadAt = fallback || backKind == 2 ? usual : rewindLoadAt(rwLo, usual);
    if (backRedo && loadAt == usual) {
        /* The lead needs nothing earlier: the frame found stays as it is. */
        int ended = 0;
        archSemaphoreWait(emuStateLock, -1);
        if (backStep && emuState == EMU_RUNNING) {
            frameStopNow = 1;
            endBackStep();
            ended = 1;
        }
        archSemaphoreSignal(emuStateLock);
        if (ended) {
            recordArrive(1, 1);
        }
        return RW_RUN_ON;
    }
    if (fallback ? !boardRewind(back) : !boardRewindTo(loadAt, usual)) {
        /* No snapshot left to restore. Granting emulated time here is what
        ** used to run the guest forward, muted, for as long as the key was
        ** held. Begun from a pause, it pauses there until the key is let go. */
        int paused = 0;
        if (backStep) {
            backStepGivesUp();
            return RW_RUN_ON;
        }
        archSemaphoreWait(emuStateLock, -1);
        if (holdFromPause && emuState == EMU_RUNNING) {
            frameStopNow = 1;
            paused = 1;
        }
        archSemaphoreSignal(emuStateLock);
#if EMU_REVERSE_STOP_AT_RING_END
        if (!paused) {
            emulatorPlayReverse(0);
        }
#endif
        return RW_RUN_ON;
    }
    if (fallback) {
        return -60;
    }

    due = backKind == 3 ? backTarget + period / 2 : rwShownVint;
    rwBudgetEnd = due;
    rwPhase = 1;
    /* Tools drain what the load logged before a long replay can fill their logs. */
    emulatorTap(EMU_TAP_REPLAY);
    return rwSlice(due - boardSystemTime());
}

static int WaitForSync(int maxSpeed, int stopCause) {
    UInt32 li1;
    UInt32 li2;
    static UInt32 tmp = 0;
    static UInt32 cnt = 0;
    UInt32 sysTime;
    UInt32 diffTime;
    static int overflowCount = 0;
    static UInt32 kbdPollCnt = 0;
    static UInt32 boostYieldTime = 0;
    static int soundFastForward = 0;
    int boost;
    int soundFast;
    int waited;
    int recSliceMs;

    boardSetReplaySlice(0);
    /* A debugger step back has replayed up to its instruction, or was ended by something
    ** else; first, as anything after may park or pass the stop over. */
    if (recStepBack && !boardIsSkippingSync()) {
        recStepBack = 0;
        recordArrive(1, 1);
    }
    if (emulatorDropsStops()) {
        int reverseTime = WaitReverse();
        if (reverseTime != RW_RUN_ON) {
            /* Every run WaitReverse hands out replays from a snapshot, the 50 ms
            ** fallback steps included. */
            boardSetReplaySlice(1);
            recordRun(recordMode());
            return reverseTime;
        }
        /* Breakpoints and watches hit on the way back are passed over, as ever. */
        stopCause = DBG_STOP_NONE;
    }
    if (rwPauseReq) {
        takeReversePause();
    }
    /* At the frame shown, once the replay to it is over; an agent's take over first, as
    ** it drops what reverse play would queue again and reports what it ended. */
    if (!emulatorDropsStops()) {
        keyMatrixInputRunTakeOver();
        if (rwTakeOverReq) {
            rwTakeOverReq = 0;
            boardRewindTakeOver(1);
        }
    }

    /* Never a snapshot of a replay under way, nor of a frame reverse play shows. */
    if (!emulatorDropsStops()) {
        boardEnableSnapshots(1);
    }

    emuMaxEmuSpeed = maxSpeed;
    boost = emulatorIsFastForwarding();
    boardThinSnapshots(boost);
    li1 = archGetHiresTimer();

    RACE_TEST_POINT(RACE_PARK_DELAY);
    emuSuspendFlag = 1;
    emuStartWaiting = 0;

    /* A breakpoint or watch hit during a step is the one stop to report. */
    if (stopCause == DBG_STOP_NONE && emuSingleStep) {
        stopCause = DBG_STOP_STEP;
    }
    if (stopCause != DBG_STOP_NONE) {
        /* Paused before the notify posts the stop, so whoever it wakes can step again. */
        emuSingleStep = 0;
        if (takeStop()) {
            archSoundSuspend();
            archMidiEnable(0);
            debuggerNotifyEmulatorPauseFor(stopCause);
        }
    }
    /* A frame stop only from running: during a suspend it waits for the resume. */
    else if (frameStopNow && takeFrameStop()) {
        archSoundSuspend();
        archMidiEnable(0);
        debuggerNotifyEmulatorPauseFor(DBG_STOP_FRAME);
    }

    if (emuState != EMU_RUNNING) {
        archEventSet(emuStartEvent);
        emuSysTime = 0;
        emuWaitGen++;
    }

#ifdef SINGLE_THREADED
    emuExitFlag |= archPollEvent();
#endif

    if (((++kbdPollCnt & 0x03) >> 1) == 0) {
       archPollInput();
    }

    if (emuUseSynchronousUpdate() == P_EMU_SYNCTOVBLANK) {
        overflowCount += emulatorSyncScreen() ? 0 : 1;
        while ((!emuExitFlag && emuState != EMU_RUNNING) || overflowCount > 0) {
            waitSyncTick();
            EMU_TAP_IF_IDLE();
            if (emuState != EMU_RUNNING) {
                emuWaitGen++;
            }
#ifdef NO_TIMERS
            while (timerCallback(NULL) == 0) emuExitFlag |= archPollEvent();
#endif
            overflowCount--;
        }
    }
    else if (boost && emuState == EMU_RUNNING && !emuExitFlag) {
        /* Ticks come every syncPeriod ms whatever the host can do, so waiting for
        ** one per slice would pin the rate. Every EMU_BOOST_YIELD_MS ms it waits
        ** for one fresh tick instead, a pending one dropped first. */
        if (archGetSystemUpTime(1000) - boostYieldTime >= EMU_BOOST_YIELD_MS) {
            archEventWait(emuSyncEvent, 0);
#ifdef NO_TIMERS
            while (timerCallback(NULL) == 0) emuExitFlag |= archPollEvent();
#endif
            waitSyncTick();
            EMU_TAP_IF_IDLE();
            boostYieldTime = archGetSystemUpTime(1000);
        }
        overflowCount = 0;
    }
    else {
        do {
#ifdef NO_TIMERS
            while (timerCallback(NULL) == 0) emuExitFlag |= archPollEvent();
#endif
            waitSyncTick();
            EMU_TAP_IF_IDLE();
            if (emuState != EMU_RUNNING) {
                emuWaitGen++;
            }
            if (overflowCount > 0) {
#ifdef NO_TIMERS
                while (timerCallback(NULL) == 0) emuExitFlag |= archPollEvent();
#endif
                archEventWait(emuSyncEvent, -1);
            }
            overflowCount = 0;
        } while (!emuExitFlag && emuState != EMU_RUNNING);
    }

    waited = recordWaitRoom(emuRecNormalMs);
    RACE_TEST_POINT(RACE_PARK_TAIL);
    /* A pause that came after the loop last looked at the state, or on the boost
    ** branch that waits only now and then, is waited out here. */
    while (stayParked()) {
        waitSyncTick();
        EMU_TAP_IF_IDLE();
        /* Parked after the wait: the time paused is never run. */
        waited = 0;
    }
    setTimerParked(0);
    /* Read after the last park, so the mix, the sound and the limit on the run agree; a
    ** recording stopped during the wait leaves the time waited to the overrun rule. */
    recSliceMs = emuRecNormalMs;
    if (recSliceMs <= 0) {
        waited = 0;
    }
    soundFast = recordNormalSpeed(recSliceMs) || boost;
    if (soundFast != soundFastForward) {
        soundFastForward = soundFast;
        archSoundSetFastForward(soundFast);
    }
    li2 = archGetHiresTimer();

    emuTimeIdle  += li2 - li1;
    emuTimeTotal += li2 - tmp;
    tmp = li2;

    sysTime = archGetSystemUpTime(1000);
    diffTime = sysTime - emuSysTime;
    emuSysTime = sysTime;

    if (emuSingleStep) {
        diffTime = 0;
    }

    if ((++cnt & 0x0f) == 0) {
        emuCalcCpuUsage(NULL);
    }

    overflowCount = emulatorGetCpuOverflow() ? 1 : 0;
#ifdef NO_HIRES_TIMERS
    if (diffTime > 50U && !waited) {
        overflowCount = 1;
        diffTime = 0;
    }
#else
    if (diffTime > 100U && !waited) {
        overflowCount = 1;
        diffTime = 0;
    }
#endif
    if (boost && !emuSingleStep) {
        /* The measured elapsed time is no use without the tick wait: an
        ** iteration can be shorter than the 1 ms clock resolution and would
        ** read as zero. A fixed slice is what the loop runs on instead. */
        diffTime = EMU_BOOST_SLICE_MS;
    }
    diffTime = recordNormalLimit(diffTime, recSliceMs);

    emuUsageCurrent += diffTime;

    recordRun(recordMode());
    return emuExitFlag ? -99 : diffTime;
}
#endif

#else
#include <windows.h>

UInt32 getHiresTimer() {
    static LONGLONG hfFrequency = 0;
    LARGE_INTEGER li;

    if (!hfFrequency) {
        if (QueryPerformanceFrequency(&li)) {
            hfFrequency = li.QuadPart;
        }
        else {
            return 0;
        }
    }

    QueryPerformanceCounter(&li);

    return (DWORD)(li.QuadPart * 1000000 / hfFrequency);
}

static UInt32 busy, total, oldTime;

static int WaitForSync(int maxSpeed, int breakpointHit) {
    emuSuspendFlag = 1;

    busy += getHiresTimer() - oldTime;

    emuExitFlag |= archPollEvent();

    archPollInput();

    do {
        for (;;) {
            UInt32 sysTime = archGetSystemUpTime(1000);
            UInt32 diffTime = sysTime - emuSysTime;
            emuExitFlag |= archPollEvent();
            if (diffTime < 10) {
                continue;
            }
            emuSysTime += 10;
            if (diffTime > 30) {
                emuSysTime = sysTime;
            }
            break;
        }
    } while (!emuExitFlag && emuState != EMU_RUNNING);


    emuSuspendFlag = 0;

    total += getHiresTimer() - oldTime;
    oldTime = getHiresTimer();
#if 0
    if (total >= 1000000) {
        UInt32 pct = 10000 * busy / total;
        printf("CPU Usage = %d.%d%%\n", pct / 100, pct % 100);
        total = 0;
        busy = 0;
    }
#endif

    return emuExitFlag ? -1 : 10;
}

#endif

