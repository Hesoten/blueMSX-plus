/*****************************************************************************
**
** Reset and snapshot op handlers.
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
#include "ControlMachine.h"
#include "ControlStopLog.h"
#include "ControlClient.h"
#include "ControlCpu.h"
#include "ControlMemory.h"
#include "ControlSymbol.h"
#include "ControlSlots.h"
#include "ControlStatus.h"
#include "ControlWindowThread.h"
#include "ControlProtocol.h"
#include "ControlPeer.h"
#include "ArchTimer.h"
#include "Board.h"
#include "Debugger.h"
#include "Disk.h"
#include "Emulator.h"
#include "Properties.h"
#include "R800Debug.h"
#include <stdio.h>
#include <string.h>

/* Long enough for the switch off, saving, and the 3 s the start may wait for its thread. */
#define RESET_TIMEOUT_MS 15000

/* After a reset or a restore: the hunt and the undo journal were about the machine before. */
static void tellMachineLeftBehind(CtrlText* text, const char* event, int hadHunt, int hadUndo)
{
    if (hadHunt) {
        ctrlTextAdd(text, "the hunt belongs to the machine before the %s, so it no longer "
                    "applies.\n", event);
    }
    if (hadUndo) {
        ctrlTextAdd(text, "the writes bmsx_undo could take back were made to the machine "
                    "before the %s, so they can no longer be taken back.\n", event);
    }
}

/* Why the window's work was cut short. */
#define CUT_OFF_TEXT "agent control was turned off at the emulator"
#define CLOSED_TEXT  "the connection was closed while this waited"

/* These mappers save their battery-backed memory with their state; the others do not. */
#define SNAPSHOT_SRAM_TEXT \
    "The battery-backed SRAM of FM-PAC, PAC, MEGA-SCSI, WAVE-SCSI, ESE-RAM, ESE-SCC and the " \
    "ColecoVision Opcode SaveRAM, and the firmware SRAM of the FS-A1WX/WSX and turbo R, go " \
    "back with it (their 2 kB Matsushita SRAM is not put back). Other cartridges' " \
    "SRAM and flash (ASCII 8/16 SRAM, flash ROMs and the like) and disk contents do NOT: " \
    "they keep what was written after the snapshot."

/* The drives whose contents a snapshot cannot take back. */
static void snapshotNameHostMedia(CtrlText* text)
{
    char drive[64];
    int i;

    for (i = 0; i < MAXDRIVES; i++) {
        if (diskIsDir(i) && diskDirPending(i)) {
            ctrlMachineDriveName(i, drive, sizeof(drive));
            ctrlTextAdd(text, " %s holds the folder %s, which the MSX has written to.",
                        drive, diskDirPath(i));
        }
        else if (diskIsHostMediumOffered(i)) {
            ctrlMachineDriveName(i, drive, sizeof(drive));
            ctrlTextAdd(text, " %s is a physical drive of this PC.", drive);
        }
    }
}

/* how=hard or soft; soft only on a running machine. Returns 0 with hard set, else the refusal. */
static int refuseHow(CtrlCall* call, char* how, int howLen, int* hard)
{
    const char* given = ctrlCallText(call, "how");
    int refused;

    if (given == NULL) {
        return ctrlReplyError(call, "missing_how",
                              "\"how\" is needed: hard (switched off and on: cartridge and "
                              "disk image files are read again) or soft (the reset "
                              "button: same ROM, RAM kept)");
    }
    if (strcmp(given, "hard") != 0 && strcmp(given, "soft") != 0) {
        return ctrlReplyError(call, "bad_how", "\"how\" must be hard or soft");
    }
    /* The args column holds it to the size of how. */
    snprintf(how, (size_t)howLen, "%s", given);
    *hard = strcmp(how, "hard") == 0;
    if (!*hard && (refused = ctrlRefuseWithoutMachine(call, "; how=hard starts it")) != 0) {
        return refused;
    }
    if (!*hard && emulatorGetState() == EMU_PAUSED) {
        return ctrlReplyError(call, "not_running",
                              "a soft reset needs a running machine, and this one is paused: "
                              "the emulator's own soft reset of a paused machine starts a "
                              "second one over it. Resume it first (bmsx_run how=resume), "
                              "or use how=hard. Nothing was reset.");
    }
    return 0;
}

/* The window did not do the reset, or found nothing to reset. Returns 0 when it did one. */
static int refuseResetNotDone(CtrlCall* call, int result)
{
    if (result == CTRL_WINDOW_THREAD_DIALOG) {
        return ctrlReplyError(call, "dialog_open", CTRL_WINDOW_THREAD_DIALOG_TEXT);
    }
    if (result != CTRL_WINDOW_THREAD_DONE) {
        const char* why = ctrlClientAllBlocked()
                        ? CUT_OFF_TEXT " while this waited"
                        : ctrlPeerGone()
                        ? CLOSED_TEXT
                        : NULL;

        if (result == CTRL_WINDOW_THREAD_NOT_TAKEN) {
            char late[32];

            snprintf(late, sizeof(late), "not within %d s", RESET_TIMEOUT_MS / 1000);
            return ctrlReplyErrorf(call, "not_taken",
                                   "the emulator window did not take the reset (%s), so nothing "
                                   "was reset. Call again.", why != NULL ? why : late);
        }
        /* Also for CTRL_WINDOW_THREAD_BUSY: an earlier reset is unfinished, and this one was not started. */
        return ctrlReplyErrorf(call, "reset_unfinished",
                               "a reset was started and has not finished%s%s%s: the emulator "
                               "window is most likely showing a message, such as a file it could "
                               "not find. Ask the person at the keyboard to look at it, then call "
                               "bmsx_status.", why != NULL ? " (" : "", why != NULL ? why : "",
                               why != NULL ? ")" : "");
    }
    if (ctrlMachineResetOutcome() == CTRL_MACHINE_RESET_NOT_RUNNING) {
        return ctrlReplyError(call, "not_running",
                              "the machine was not running when the reset came to it, so "
                              "nothing was reset. Resume it first, or use how=hard.");
    }
    if (ctrlMachineResetOutcome() == CTRL_MACHINE_RESET_FILE_MISSING) {
        return ctrlReplyErrorf(call, "rom_missing",
                               "the file for %s is not there (a build in progress?), so nothing "
                               "was reset: the machine goes on as it was. Call again when the file "
                               "is back; if it is not coming back, ask the person to eject it in "
                               "the emulator.", ctrlMachineResetReason());
    }
    return 0;
}

/* The plain breakpoints that stay over a hard reset; returns how many there are. */
static int reportKeptBreakpoints(CtrlCall* call, int hard)
{
    UInt16 kept[CTRL_PLAIN_LIST_MAX + 1];
    int    keptCount;
    int    i;

    keptCount = dbgListKeptBreakpoints(kept, CTRL_PLAIN_LIST_MAX + 1);
    if (hard && keptCount > 0) {
        if (keptCount > CTRL_PLAIN_LIST_MAX) {
            ctrlTextAdd(&call->text, "more than %d plain breakpoints", CTRL_PLAIN_LIST_MAX);
        }
        else {
            ctrlTextAdd(&call->text, "%d plain breakpoint%s", keptCount, keptCount == 1 ? "" : "s");
        }
        ctrlTextAdd(&call->text, " set with bmsx_break stay%s, armed before the CPU ran its first "
                    "instruction:", keptCount == 1 ? "s" : "");
        for (i = 0; i < keptCount && i < CTRL_PLAIN_LIST_MAX; i++) {
            ctrlTextAdd(&call->text, " 0x%04X", kept[i]);
        }
        ctrlTextAdd(&call->text, "%s\n", keptCount > CTRL_PLAIN_LIST_MAX ? " and more" : "");
    }
    return keptCount;
}

/* Logs a reset only where one may have happened, as failed when unfinished or the machine did
** not start again; a refusal is left to the failed line the dispatcher logs for its error. */
static void noteReset(int hard, int result)
{
    if (result == CTRL_WINDOW_THREAD_DIALOG || result == CTRL_WINDOW_THREAD_NOT_TAKEN ||
        result == CTRL_WINDOW_THREAD_BUSY ||
        (result == CTRL_WINDOW_THREAD_DONE &&
         (ctrlMachineResetOutcome() == CTRL_MACHINE_RESET_NOT_RUNNING ||
          ctrlMachineResetOutcome() == CTRL_MACHINE_RESET_FILE_MISSING)))
    {
        return;
    }
    ctrlActivityNoteOn(hard ? CTRL_ACT_RESET : CTRL_ACT_RESET_SOFT, NULL, NULL,
                       result == CTRL_WINDOW_THREAD_UNFINISHED ||
                       ctrlMachineResetOutcome() == CTRL_MACHINE_RESET_NOT_STARTED
                       ? CTRL_ACT_FAILED : CTRL_ACT_DONE);
}

int ctrlOpReset(CtrlCall* call)
{
    int refused;
    char   how[16];
    int    keptCount;
    int    hard;
    int    segmentCount = dbgSegmentBreakpointCount();
    int    hadHunt = call->session->hunt != NULL;
    int    hadUndo = ctrlMemUndoDepth() > 0;
    UInt32 generation = dbgMachineGeneration();
    UInt32 stopsBefore = ctrlStopSeq();
    CtrlStop stop;
    int    stopReason = CTRL_STOP_UNKNOWN;
    int    result;

    if ((refused = refuseHow(call, how, sizeof(how), &hard)) != 0) {
        return refused;
    }

    result = ctrlWindowThreadRun(ctrlMachineReset, hard, RESET_TIMEOUT_MS);
    noteReset(hard, result);
    if ((refused = refuseResetNotDone(call, result)) != 0) {
        return refused;
    }
    /* The stop the reset logged is not one to wait for; a breakpoint hit at once is. */
    call->session->stopCursor = stopsBefore;
    while (ctrlStopGet(call->session->stopCursor, &stop) && stop.reason == CTRL_STOP_MACHINE) {
        call->session->stopCursor = stop.seq;
    }
    if (ctrlMachineResetOutcome() == CTRL_MACHINE_RESET_NOT_STARTED) {
        return ctrlReplyErrorf(call, "not_started",
                               "the machine was switched off and did not start again: %s. No "
                               "machine runs now. Fix it and call bmsx_reset how=hard again.",
                               ctrlMachineResetReason());
    }

    if (hard) {
        ctrlTextAdd(&call->text, "hard reset: the machine was switched off and on again and read "
                    "its cartridge and disk image files again.\n");
    }
    else {
        ctrlTextAdd(&call->text, "soft reset: the CPU started again from 0x0000 with the same "
                    "cartridges, and RAM as it was. A rebuilt ROM is NOT read: use "
                    "how=hard for that. Breakpoints stay as they were.\n");
    }

    keptCount = reportKeptBreakpoints(call, hard);

    if (hard) {
        ctrlSymDescribeStale(&call->text);
        if (segmentCount > 0) {
            ctrlTextAdd(&call->text, "%d segment breakpoint%s stay%s at the same segment and "
                        "offset (bmsx_break op=list shows them). If the rebuild moved "
                        "code, they now sit on whatever is at that offset, possibly in "
                        "the middle of an instruction: check them against the new "
                        "symbols.\n", segmentCount, segmentCount == 1 ? "" : "s",
                        segmentCount == 1 ? "s" : "");
        }
        ctrlTextAdd(&call->text, "%s", ctrlMachineResetNotes());
    }
    if (generation != dbgMachineGeneration()) {
        tellMachineLeftBehind(&call->text, "reset", hadHunt, hadUndo);
    }
    jsonOutInt(&call->out, "plain_kept",
               keptCount > CTRL_PLAIN_LIST_MAX ? CTRL_PLAIN_LIST_MAX : keptCount);
    jsonOutUInt(&call->out, "machine_generation", dbgMachineGeneration());
    /* Left unread, so bmsx_run_until reports it rather than running on. */
    if (emulatorGetState() == EMU_PAUSED && ctrlStopGet(call->session->stopCursor, &stop)) {
        stopReason = stop.reason;
    }
    ctrlStatusDescribe(&call->text, stopReason, (int)emulatorGetState());
    return ctrlReplyDone(call);
}

/* A machine stopped inside an instruction cannot be copied or put back there. */
static int refuseInsideInstruction(CtrlCall* call, int pastTest, const char* what)
{
    if (boardIsParkedInBreakpointStop() && !pastTest) {
        return ctrlReplyErrorf(call, "inside_instruction",
                               "the machine stopped in the middle of an instruction (at a "
                               "watchpoint, or at a VRAM access check of the debugger), and a "
                               "snapshot can only be %s between two instructions. Step once "
                               "(bmsx_run how=step) to finish the instruction, then call again. "
                               "Nothing was %s.", what, what);
    }
    return 0;
}

#define SNAPSHOT_QUOTED_MAX (BOARD_SNAPSHOT_NAME_MAX + 4)

/* " \"name\"" to follow the word snapshot, or nothing for the one with no name. */
static const char* namedAs(const char* name, char* out, int outLen)
{
    if (name == NULL) {
        return "";
    }
    snprintf(out, (size_t)outLen, " \"%s\"", name);
    return out;
}

/* The names a refusal lists, so the next call can pick one. */
static void nameSnapshots(CtrlText* text)
{
    BoardSnapshotInfo infos[BOARD_SNAPSHOT_MAX];
    int count = boardSnapshotList(infos, BOARD_SNAPSHOT_MAX);
    int i;

    ctrlTextAdd(text, count == 0 ? " There are no snapshots." : " Existing snapshots:");
    for (i = 0; i < count; i++) {
        ctrlTextAdd(text, " %s%s", infos[i].name[0] != 0 ? infos[i].name : "(no name)",
                    i + 1 < count ? "," : ".");
    }
}

/* There is no snapshot of that name to restore or delete. */
static int refuseNoSnapshot(CtrlCall* call, const char* name, const char* what)
{
    const char* verb = strcmp(what, "deleted") == 0 ? "delete" : "restore";
    char   quoted[SNAPSHOT_QUOTED_MAX];
    UInt32 tick;

    if (boardSnapshotDroppedByCartridge(name, &tick)) {
        ctrlTextAdd(&call->text, "no snapshot%s to %s: it was forgotten by a cartridge change "
                    "at tick %u, as a state no longer fits the machine once a cartridge "
                    "changes. Nothing was %s.", namedAs(name, quoted, sizeof(quoted)), verb,
                    (unsigned)tick, what);
    }
    else if (name != NULL) {
        ctrlTextAdd(&call->text, "no snapshot%s to %s: none was taken by that name, or a "
                    "hard reset, a machine change or a state load has dropped it since. "
                    "Nothing was %s.", namedAs(name, quoted, sizeof(quoted)), verb, what);
    }
    else {
        ctrlTextAdd(&call->text, "no snapshot to %s: none was taken, or a hard reset, a "
                    "machine change, a state load or a cartridge change has dropped it "
                    "since. Take one with op=take.", verb);
    }
    nameSnapshots(&call->text);
    return ctrlReplyTextAsError(call, "no_snapshot");
}

/* The snapshot could not be taken, put back or deleted; returns 0 when it was. */
static int refuseSnapshotNotDone(CtrlCall* call, int outcome, const char* name, const char* what)
{
    char quoted[SNAPSHOT_QUOTED_MAX];

    if (outcome == BOARD_SNAPSHOT_NONE) {
        return refuseNoSnapshot(call, name, what);
    }
    if (outcome == BOARD_SNAPSHOT_BAD_NAME) {
        ctrlTextAdd(&call->text, "a snapshot name is 1 to %d letters, digits, _ . or -, so "
                    "nothing was %s.", BOARD_SNAPSHOT_NAME_MAX, what);
        nameSnapshots(&call->text);
        return ctrlReplyTextAsError(call, "bad_name");
    }
    if (outcome == BOARD_SNAPSHOT_FULL) {
        ctrlTextAdd(&call->text, "%d snapshots are kept, the most there can be (the one with "
                    "no name counts), so nothing was taken. Delete one with op=delete, or "
                    "take one again under a name it has.", BOARD_SNAPSHOT_MAX);
        nameSnapshots(&call->text);
        return ctrlReplyTextAsError(call, "snapshot_limit");
    }
    if (outcome == BOARD_SNAPSHOT_HOST_MEDIUM) {
        ctrlTextAdd(&call->text, "a disk drive holds a medium that cannot be put back with the "
                    "machine, so nothing was %s:", what);
        snapshotNameHostMedia(&call->text);
        ctrlTextAdd(&call->text, " Eject it in the emulator (for a folder it asks whether to write "
                    "the MSX's changes back), or use a disk image.");
        return ctrlReplyTextAsError(call, "host_medium");
    }
    if (outcome == BOARD_SNAPSHOT_KEYS_FULL) {
        return ctrlReplyError(call, "key_queue_full",
                              "the keys queued when the snapshot was taken do not fit beside "
                              "the keys another program has queued now, so nothing was "
                              "restored. Let the machine run until those are done, pause it "
                              "and call again.");
    }
    if (outcome != BOARD_SNAPSHOT_OK) {
        return ctrlReplyErrorf(call, "snapshot_failed",
                               "the snapshot could not be stored whole (a state holds at most 64 "
                               "device parts, and this machine with its cartridges may need "
                               "more). There is no snapshot%s now: an earlier one%s was "
                               "dropped as well.", namedAs(name, quoted, sizeof(quoted)),
                               name != NULL ? " of that name" : "");
    }
    return 0;
}

static void describeTake(CtrlCall* call, const char* name)
{
    BoardSnapshotInfo infos[BOARD_SNAPSHOT_MAX];
    char quoted[SNAPSHOT_QUOTED_MAX];
    int  kept = boardSnapshotList(infos, BOARD_SNAPSHOT_MAX);
    int  i;

    ctrlTextAdd(&call->text, "took a snapshot%s here, replacing any earlier one%s. It is kept in "
                "the emulator's memory, uncompressed (about 1 to 2 MB), "
                "until a hard reset, a machine change, a state load or a cartridge "
                "change drops it. Restoring puts back the CPU, RAM, VRAM and the other "
                "chips. " SNAPSHOT_SRAM_TEXT " A disk or tape changed after now is "
                "not noticed: a restore leaves the new one in, with the disk "
                "controller as it was, and does not wind the tape back. Breakpoints "
                "and watchpoints are not part of it "
                "and stay as they are. A restore puts the keys held and queued through "
                "agent control back as they are now, and drops keys sent after now.\n",
                namedAs(name, quoted, sizeof(quoted)), name != NULL ? " of that name" : "");
    if (kept > 1) {
        ctrlTextAdd(&call->text, "%d of at most %d snapshots are kept (op=list names them).\n",
                    kept, BOARD_SNAPSHOT_MAX);
    }
    for (i = 0; i < MAXDRIVES; i++) {
        char drive[64];

        if (diskIsDir(i) && boardDriveAttached(i)) {
            ctrlMachineDriveName(i, drive, sizeof(drive));
            ctrlTextAdd(&call->text, "%s holds the folder %s: once the MSX writes to it, a "
                        "restore is refused until it is ejected.\n", drive, diskDirPath(i));
        }
    }
    ctrlSlotsDescribeSwitched(&call->text, CTRL_SLOTS_BANKS_SNAPSHOT);
}

/* The CPU tests a breakpoint after the timer call a pause parks in and before the
** instruction a breakpoint stop parks at; a restore leaves either as it was. */
static void tellBreakpointAfterRestore(CtrlCall* call, Int32 pc, int pastTest)
{
    if (r800DebugWaitsInHalt()) {
        ctrlTextAdd(&call->text, "a breakpoint is set at 0x%04X, where the CPU waits in a "
                    "HALT: it stops there only when it arrives at it again.\n",
                    (unsigned)pc);
        jsonOutString(&call->out, "breakpoint_at_pc", "halt");
    }
    else if (pastTest) {
        ctrlTextAdd(&call->text, "a breakpoint is set at 0x%04X, but this restore was made "
                    "while the machine was stopped at a breakpoint (or at the end of a "
                    "step over or step out), which the CPU had "
                    "already tested: the next bmsx_run_until runs the instruction at "
                    "0x%04X without stopping there.\n", (unsigned)pc, (unsigned)pc);
        jsonOutString(&call->out, "breakpoint_at_pc", "passes");
    }
    else {
        ctrlTextAdd(&call->text, "a breakpoint is set at 0x%04X, so the next bmsx_run_until "
                    "stops there again at once, before anything runs. (A restore made while "
                    "stopped at a breakpoint runs past it instead.)\n", (unsigned)pc);
        jsonOutString(&call->out, "breakpoint_at_pc", "stops");
    }
}

static void describeRestoredKeys(CtrlCall* call, int droppedKeys, int requeuedKeys)
{
    if (droppedKeys > 0) {
        ctrlTextAdd(&call->text, "dropped %d key events still queued: keys sent after a "
                    "snapshot do not carry over its restore.\n", droppedKeys);
    }
    if (requeuedKeys > 0) {
        ctrlTextAdd(&call->text, "queued again the %d key events that were queued when the "
                    "snapshot was taken.\n", requeuedKeys);
    }
    jsonOutInt(&call->out, "dropped_keys", droppedKeys);
    jsonOutInt(&call->out, "requeued_keys", requeuedKeys);
}

static void describeRestore(CtrlCall* call, const char* name, Int32 pc, int pastTest,
                            int hadHunt, int hadUndo)
{
    BoardSnapshotInfo info;
    char quoted[SNAPSHOT_QUOTED_MAX];
    int i;
    int atBreakpoint = ctrlCpuBreakpointAt(pc);
    int writableDisk = 0;

    if (!boardSnapshotFind(name, &info)) {
        memset(&info, 0, sizeof(info));
    }
    ctrlTextAdd(&call->text, "put the machine back to the snapshot%s taken %u s ago at "
                "PC=0x%04X; it is paused, as it was before this call. " SNAPSHOT_SRAM_TEXT "\n",
                namedAs(name, quoted, sizeof(quoted)),
                (unsigned)((archGetSystemUpTime(1000) - info.takenMs) / 1000),
                (unsigned)(info.pc & 0xffff));
    for (i = 0; i < MAXDRIVES; i++) {
        writableDisk |= diskPresent(i) && !diskReadOnly(i) && !diskIsDir(i) && boardDriveAttached(i);
    }
    if (writableDisk) {
        ctrlTextAdd(&call->text, "disk images are not put back: if the MSX wrote to one after "
                    "the snapshot, the image keeps those writes while DOS's copy of its "
                    "FAT in RAM went back to before them, so the next write can damage "
                    "the disk. Reset the machine before it writes to that disk again, "
                    "or put back a copy of the image from before the snapshot.\n");
    }
    if (propGetGlobalProperties()->media.tapes[0].fileName[0] != 0) {
        ctrlTextAdd(&call->text, "the tape stays where it is now (it is not wound back, and a "
                    "tape changed after the snapshot stays in), so a tape load that was "
                    "under way when the snapshot was taken reads the wrong place after "
                    "this restore.\n");
    }
    if (atBreakpoint) {
        tellBreakpointAfterRestore(call, pc, pastTest);
    }
    tellMachineLeftBehind(&call->text, "restore", hadHunt, hadUndo);
    ctrlTextAdd(&call->text, "the emulator's own step back (when rewind is on) can go back "
                "only to moments after this restore.\n");
    ctrlTextAdd(&call->text, "the emulator window and bmsx_screen as=png show the picture "
                "from before the restore until the machine runs a frame; "
                "bmsx_screen as=text reads video memory and is current.\n");
    /* A stop logged before the restore is not one to wait for. */
    call->session->stopCursor = ctrlStopSeq();
}

static int snapshotOp(CtrlCall* call, int restore)
{
    int refused;
    const char* what = restore ? "restored" : "taken";
    const char* name = ctrlCallText(call, "name");
    int hadHunt = call->session->hunt != NULL;
    int hadUndo = ctrlMemUndoDepth() > 0;
    CtrlStop stop;
    int stopReason = CTRL_STOP_UNKNOWN;
    int pastTest;
    int outcome;
    int droppedKeys = 0;
    int requeuedKeys = 0;
    Int32 pc = -1;

    /* Copied on this thread from the parked machine, as the window's thread would. */
    if ((refused = ctrlRefuseUnlessViewed(call)) != 0) {
        return refused;
    }
    if (ctrlStopLatest(&stop)) {
        stopReason = stop.reason;
    }
    /* Decided where it stopped, not by the stop's label: a step over ends at a breakpoint. */
    pastTest = r800DebugStoppedBeforeInstruction();
    if ((refused = refuseInsideInstruction(call, pastTest, what)) != 0) {
        return refused;
    }

    outcome = restore ? boardSnapshotRestore(name, &droppedKeys, &requeuedKeys)
                      : boardSnapshotTake(name, ctrlCpuPc());
    if ((refused = refuseSnapshotNotDone(call, outcome, name, what)) != 0) {
        return refused;
    }

    ctrlActivityNoteOn(restore ? CTRL_ACT_SNAPSHOT_RESTORE : CTRL_ACT_SNAPSHOT, name, NULL,
                       CTRL_ACT_DONE);
    pc = ctrlCpuPc();
    if (!restore) {
        describeTake(call, name);
    }
    else {
        describeRestore(call, name, pc, pastTest, hadHunt, hadUndo);
        describeRestoredKeys(call, droppedKeys, requeuedKeys);
        stopReason = CTRL_STOP_UNKNOWN;
    }
    jsonOutUInt(&call->out, "machine_generation", dbgMachineGeneration());
    /* The registers are those of the snapshot. */
    ctrlStatusDescribe(&call->text, stopReason, EMU_PAUSED);
    return ctrlReplyDone(call);
}

int ctrlOpSnapshotTake(CtrlCall* call)
{
    return snapshotOp(call, 0);
}

int ctrlOpSnapshotRestore(CtrlCall* call)
{
    return snapshotOp(call, 1);
}

int ctrlOpSnapshotDelete(CtrlCall* call)
{
    const char* name = ctrlCallText(call, "name");
    char quoted[SNAPSHOT_QUOTED_MAX];
    int  refused;

    /* The emulation thread saves its rewind states to the same memory store. */
    if ((refused = ctrlRefuseUnlessViewed(call)) != 0) {
        return refused;
    }
    if ((refused = refuseSnapshotNotDone(call, boardSnapshotDelete(name), name, "deleted")) != 0) {
        return refused;
    }
    ctrlActivityNoteOn(CTRL_ACT_SNAPSHOT_DELETE, name, NULL, CTRL_ACT_DONE);
    ctrlTextAdd(&call->text, "deleted the snapshot%s and freed its memory.",
                namedAs(name, quoted, sizeof(quoted)));
    nameSnapshots(&call->text);
    ctrlTextAdd(&call->text, "\n");
    return ctrlReplyDone(call);
}

int ctrlOpSnapshotList(CtrlCall* call)
{
    BoardSnapshotInfo infos[BOARD_SNAPSHOT_MAX];
    const char* machine = propGetGlobalProperties()->emulation.machineName;
    int count;
    int i;
    int refused;

    if ((refused = ctrlRefuseWithoutMachine(call, NULL)) != 0) {
        return refused;
    }
    count = boardSnapshotList(infos, BOARD_SNAPSHOT_MAX);
    ctrlTextAdd(&call->text, "%d of at most %d snapshots kept, of the machine %s%s\n", count,
                BOARD_SNAPSHOT_MAX, machine, count > 0 ? ":" : ".");
    jsonOutBeginArray(&call->out, "snapshots");
    for (i = 0; i < count; i++) {
        const BoardSnapshotInfo* s = &infos[i];

        ctrlTextAdd(&call->text, "  %-16s PC=%04X  tick %u  frame %u  %u.%03u s emulated, "
                    "taken %u s ago\n", s->name[0] != 0 ? s->name : "(no name)",
                    (unsigned)(s->pc & 0xffff), (unsigned)s->tick, (unsigned)s->frame,
                    (unsigned)(s->emulatedMs / 1000), (unsigned)(s->emulatedMs % 1000),
                    (unsigned)((archGetSystemUpTime(1000) - s->takenMs) / 1000));
        jsonOutBeginObject(&call->out);
        jsonOutString(&call->out, "name", s->name);
        jsonOutInt(&call->out, "pc", s->pc);
        jsonOutUInt(&call->out, "tick", s->tick);
        jsonOutUInt(&call->out, "frame", s->frame);
        jsonOutUInt(&call->out, "emulated_ms", s->emulatedMs);
        jsonOutString(&call->out, "machine", machine);
        jsonOutEndObject(&call->out);
    }
    jsonOutEndArray(&call->out);
    return ctrlReplyDone(call);
}
