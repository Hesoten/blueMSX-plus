/*****************************************************************************
**
** Rewind and frame steps of the web build.
** Copyright (C) 2026 Hesoten
** See https://github.com/Hesoten/blueMSX-plus for change history.
**
** Redistribution and use in source and binary forms, with or without
** modification, are permitted provided that the following conditions are met:
**
** 1. Redistributions of source code must retain the above copyright notice,
**    this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above copyright notice,
**    this list of conditions and the following disclaimer in the documentation
**    and/or other materials provided with the distribution.
**
** 3. Neither the name of the copyright holder nor the names of its
**    contributors may be used to endorse or promote products derived from
**    this software without specific prior written permission.
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
** AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
** IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
** ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
** LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
** CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
** SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
** INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
** CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
** ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
** POSSIBILITY OF SUCH DAMAGE.
**
******************************************************************************
*/
/* Replaces the rewind code of Emulator.c, because this host runs the board in slices and cannot
** wait. The page requests one step at a time. */
#include <emscripten.h>
#include "MsxTypes.h"
#include "Actions.h"
#include "AudioMixer.h"
#include "Board.h"
#include "Emulator.h"
#include "FrameBuffer.h"
#include "Properties.h"
#include "VDP.h"
#include "VideoManager.h"
#include "Web.h"

#define SNAPSHOT_MS    100      /* a longer period costs less while running and more while rewinding */
#define CHANGE_FRAMES  300      /* limit of the search for a different picture, in frames */
#define REPLAY_MS      20       /* longest slice of a replay */

/* LOAD: the next slice loads a snapshot. REPLAY: the machine runs from it to the frame to show. */
static enum { IDLE, LOAD, REPLAY } phase;
/* Board time at the end of active display of the shown frame and of the latest frame. */
static UInt32 shownAt, latestAt;
static UInt32 replayFrom;           /* earliest frame a replay may show, also shownAt when it shows none */
static UInt32 replayTo;             /* end of the replay */
static int    back;                 /* number of frames to go back */
static int    blind;                /* the shown source does not report the end of its display */
static int    arrived, loaded;
static int    advance;              /* 1: run to the next frame, 2: that frame was shown */
static int    held;                 /* the rewind button is down */
static int    inPast;               /* the machine replays recorded input */
static int    toChange, stepped, gaveUp;

static UInt32 framePeriod(void)
{
    int rate = boardGetRefreshRate();
    return boardFrequency() / (rate > 0 ? rate : 60);
}

/* Number of snapshots in this run. A change of the option applies from the next start. */
static int ring;

void webRewindReset(void)
{
    const Properties* p = propGetGlobalProperties();

    phase = IDLE;
    advance = held = inPast = toChange = stepped = gaveUp = 0;
    ring = p->emulation.reverseEnable ? p->emulation.reverseMaxTime * 1000 / SNAPSHOT_MS : 0;
}

/* Returns the number of snapshots for boardRunBegin, or 0 when rewind is disabled. */
int webRewindSnapshots(void) { return ring; }
int webRewindPeriod(void)    { return ring ? SNAPSHOT_MS : 0; }
int webRewindHeld(void)      { return held; }

static void load(void)
{
    UInt32 period = framePeriod(), now = boardSystemTime();
    UInt32 from;

    boardEnableSnapshots(0);
    blind = (Int32)(now - latestAt) < 0 || now - latestAt > 2 * period || videoManagerActivePacesScreen();
    if (blind) {
        replayTo = now - period * back;
        from     = replayTo - period * 2;
    }
    else {
        if ((Int32)(now - shownAt) < 0 || now - shownAt > 2 * period) {
            shownAt = latestAt;
        }
        replayTo   = shownAt - period * (2 * back - 1) / 2;
        replayFrom = shownAt - period * (2 * back + 1) / 2;
        /* Start before the frame, so that it is drawn completely. */
        from = shownAt - period * (2 * back + 3) / 2;
    }
    loaded = boardRewindTo(from, from);
    phase = loaded ? REPLAY : IDLE;
    if (loaded) {
        inPast = 1;
    }
}

int webRewindSync(int ahead)
{
    if (phase == LOAD) {
        load();
    }
    if (phase == REPLAY) {
        Int32 left = (Int32)(replayTo - boardSystemTime());
        if (left > 0) {
            /* The board converts ms to board time at the current emulation speed. */
            UInt32 rate = (UInt32)emulatorLogFrequencyToHz(propGetGlobalProperties()->emulation.speed) * (boardFrequency() / 3579545);
            int ms = (int)((UInt64)left * 1000 / rate) + 1;
            boardSetReplaySlice(1);
            return ms > REPLAY_MS ? -REPLAY_MS : -ms;
        }
        phase = IDLE;
        arrived = blind;
        if (!blind) {
            shownAt = replayFrom;
        }
    }
    boardSetReplaySlice(0);
    if (back) {
        return WEB_NO_RUN;
    }
    if (inPast && !advance) {
        inPast = 0;
        boardRewindTakeOver(1);
    }
    boardEnableSnapshots(1);
    boardThinSnapshots(ahead);
    return 0;
}

int  webReplaying(void) { return phase == REPLAY; }
void __real_tapeSignalWriteBit(int level);
void __wrap_tapeSignalWriteBit(int level) { if (phase != REPLAY) __real_tapeSignalWriteBit(level); }

/* ---- frame events of the video chips --------------------------------------- */

int emulatorRewindReplaying(void) { return phase == REPLAY && !blind; }
int emulatorDropsStops(void)      { return phase != IDLE; }
int emulatorGetPlayReverse(void)  { return held; }

int emulatorShownDisplayEnded(int ready, int shown, void (*show)(void* ref), void* ref)
{
    if (shown) {
        latestAt = boardSystemTime();
    }
    if (phase == REPLAY && !blind) {
        if (!ready || !shown || (Int32)(latestAt - replayFrom) < 0) {
            return 0;
        }
        phase   = IDLE;
        arrived = 1;
    }
    else if (advance == 1 && ready && shown) {
        advance = 2;
    }
    else {
        return 0;
    }
    show(ref);
    shownAt = latestAt;
    webFrameDone();
    boardSyncSoon();
    return 1;
}

void emulatorShownFrameEnded(void)
{
    if (advance == 1) {
        advance = 2;
        boardSyncSoon();
    }
}

void webRewindFrame(int presented, int vintShows)
{
    if (emulatorRewindReplaying()) {
        return;
    }
    webFrameDone();
    if (!presented && vintShows) {
        shownAt = latestAt;
    }
    if (advance == 1 && !vintShows && !presented) {
        advance = 2;
        boardSyncSoon();
    }
}

/* ---- functions called by the page ------------------------------------------ */

/* Shows the picture the given number of frames before the shown one. Returns 0 when it is older
** than the snapshots. */
static int goBack(int frames)
{
    int limit = 400;                        /* slices of 20 ms, enough at 10 % speed and 250 ms back */

    back    = frames;
    phase   = LOAD;
    arrived = loaded = 0;
    while (phase != IDLE && limit-- > 0) {
        boardRunSlice();
        webAudioClear();
    }
    phase = IDLE;
    back  = 0;
    return loaded && arrived;
}

static int goOn(void)
{
    int limit = 1000;                       /* slices of 2 ms, several frames even at 10 % speed */

    advance = 1;
    while (advance == 1 && limit-- > 0) {
        boardRunSlice();
        webAudioClear();
    }
    advance = 0;
    return limit >= 0;
}

/* Returns 0 or the reason why the machine cannot go back: 1 rewind is disabled, 2 a network
** connection is open, 3 (steps only) the shown source does not report the end of its display,
** 4 rewind was disabled when the machine started. */
EMSCRIPTEN_KEEPALIVE int webBackRefusal(int step)
{
    if (!ring) return propGetGlobalProperties()->emulation.reverseEnable ? 4 : 1;
    if (emulatorGetState() != EMU_STOPPED && boardRewindBlocked()) return 2;
    return step && videoManagerActivePacesScreen() ? 3 : 0;
}

/* webRewind goes back the given number of frames while webRewindHold is on. It returns 0 when
** the oldest snapshot is reached. */
EMSCRIPTEN_KEEPALIVE void webRewindHold(int on) { held = on; toChange = 0; }
EMSCRIPTEN_KEEPALIVE int  webRewind(int frames)
{
    return held && emulatorGetState() != EMU_STOPPED && !webBackRefusal(0) && goBack(frames);
}

/* Ends the search for a different picture when the machine continues or stops. */
void webStepEnd(void)
{
    toChange = gaveUp = 0;
    frameBufferWatchShown(0, 0);
}

/* Continues the search started by webStep. Returns non-zero while it must be called again. */
EMSCRIPTEN_KEEPALIVE int webStepOn(void)
{
    int went;

    if (!toChange || emulatorGetState() != EMU_PAUSED) {
        return toChange = 0;
    }
    went = toChange < 0 ? goBack(1) : goOn();
    if (went && !frameBufferShownChanged() && ++stepped < CHANGE_FRAMES) {
        return 1;
    }
    if (!frameBufferShownChanged()) {
        gaveUp = went ? 2 : 1;
    }
    frameBufferWatchShown(0, 0);
    return toChange = 0;
}

/* Pauses the machine and goes one frame back (way -1) or forward (way 1), or with change to the
** next different picture. Returns non-zero when webStepOn has to continue the search. */
EMSCRIPTEN_KEEPALIVE int webStep(int way, int change)
{
    int again = change && toChange == way;

    if (emulatorGetState() == EMU_STOPPED) {
        return 0;
    }
    if (emulatorGetState() == EMU_RUNNING) {
        actionEmuTogglePause();
        webRunState();
    }
    frameBufferWatchShown(0, 0);
    toChange = stepped = gaveUp = 0;
    /* A second request in the same direction only ends the search. */
    if (again || (way < 0 && webBackRefusal(1))) {
        return 0;
    }
    if (change) {
        toChange = way;
        frameBufferWatchShown(1, 1);
        return webStepOn();
    }
    if (!(way < 0 ? goBack(1) : goOn()) && way < 0) {
        gaveUp = 1;
    }
    return 0;
}

/* Returns 0 or why the last step failed: 1 no older snapshot, 2 no different picture within
** CHANGE_FRAMES. */
EMSCRIPTEN_KEEPALIVE int    webStepGaveUp(void)  { return emulatorGetState() == EMU_PAUSED ? gaveUp : 0; }
EMSCRIPTEN_KEEPALIVE UInt32 webFrameNumber(void) { return vdpGetMachineFrame(); }

/* Hard disk images are host media in this build, which would otherwise disable rewind. */
int __wrap_diskHasHostMedium(void) { return 0; }
