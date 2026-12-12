/*****************************************************************************
**
** Key input op handlers.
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
#include "ControlClient.h"
#include "ControlInput.h"
#include "ControlProtocol.h"
#include <stdio.h>
#include <string.h>

/* The activity log's word for keys a paused machine has not taken yet. */
#define QUEUED_DETAIL "queued"

/* The error reply for a key or type outcome: delivered in part, dropped, or refused. */
static int replyInputError(CtrlCall* call, int result, const char* err)
{
    if (result == CTRL_INPUT_NO_MACHINE) {
        return ctrlReplyError(call, "no_machine", CTRL_TEXT_NO_MACHINE);
    }
    return ctrlReplyError(call, result == CTRL_INPUT_STOPPED ? "input_interrupted" :
                                result == CTRL_INPUT_DROPPED ? "input_dropped"
                                                             : "input_failed", err);
}

/* The line that says what take_over did, or would do once the machine runs. */
static void noteTakeOver(CtrlCall* call, const CtrlTakeOver* takeOver, int queued)
{
    if (!takeOver->asked) {
        return;
    }
    if (queued) {
        ctrlTextAdd(&call->text, "queued: takes over when the machine runs again, dropping "
                    "the recorded input from there and %d queued key events\n",
                    takeOver->droppedEvents);
    }
    else if (takeOver->done) {
        ctrlTextAdd(&call->text, "took over at the current moment; dropped %u ms of recorded "
                    "input and %d queued key events\n", (unsigned)takeOver->droppedMs,
                    takeOver->droppedEvents);
    }
    else {
        ctrlTextAdd(&call->text, "nothing was being replayed; dropped %d queued key events\n",
                    takeOver->droppedEvents);
    }
}

/* Says whether keys sent without take_over after a step back still wait for the replay to
** end, or were sent after it. */
static void noteReplayFirst(CtrlCall* call, const CtrlTakeOver* takeOver, int queued)
{
    if (takeOver->waitsForReplay) {
        ctrlTextAdd(&call->text, queued
                    ? "the machine replays the input recorded before a step back until it is "
                      "past where the rewind began, and these keys are entered after that; use "
                      "take_over=true to send them first\n"
                    : "the machine was replaying the input recorded before a step back, and "
                      "these keys were entered after that; with take_over=true they are "
                      "entered first\n");
        jsonOutBool(&call->out, "waits_for_replay", 1);
    }
}

/* The reply of keys queued on a paused machine, which the call did not wait for. */
static int replyQueued(CtrlCall* call, const CtrlTakeOver* takeOver, int events)
{
    if (takeOver->asked) {
        noteTakeOver(call, takeOver, 1);
    }
    else {
        if (takeOver->queuedAhead > 0) {
            ctrlTextAdd(&call->text, "queued %d key events behind %d already queued; they are "
                        "entered after those, at a key poll after the machine runs\n", events,
                        takeOver->queuedAhead);
        }
        else {
            ctrlTextAdd(&call->text, "queued %d key events; they are entered at a key poll after "
                        "the machine runs\n", events);
        }
        jsonOutInt(&call->out, "key_events", events);
        jsonOutInt(&call->out, "queued_events", takeOver->queuedEvents);
        noteReplayFirst(call, takeOver, 1);
    }
    jsonOutBool(&call->out, "queued", 1);
    return ctrlReplyDone(call);
}

int ctrlOpKey(CtrlCall* call)
{
    const char* keys = ctrlCallText(call, "keys");
    const char* how = ctrlCallText(call, "how");
    char  err[240];
    Int32 hold = ctrlCallInt(call, "hold", CTRL_KEY_HOLD_DEFAULT);
    Int32 gap = ctrlCallInt(call, "gap", CTRL_KEY_GAP_DEFAULT);
    CtrlTakeOver takeOver = { 0 };
    int   kind;
    int   events = 0;
    int   result;

    if (keys == NULL) {
        return ctrlReplyError(call, "missing_keys",
                              "key needs \"keys\", as in \"return\" or \"ctrl+stop\"");
    }
    if (how == NULL) {
        how = CTRL_KEY_HOW_DEFAULT;
    }
    if (hold < CTRL_KEY_HOLD_MIN || hold > CTRL_KEY_HOLD_MAX ||
        gap < CTRL_KEY_GAP_MIN || gap > CTRL_KEY_GAP_MAX)
    {
        return ctrlReplyErrorf(call, "out_of_range", "hold is %d to %d frames and gap %d to %d",
                               CTRL_KEY_HOLD_MIN, CTRL_KEY_HOLD_MAX, CTRL_KEY_GAP_MIN,
                               CTRL_KEY_GAP_MAX);
    }

    kind = strcmp(how, "press") == 0   ? CTRL_INPUT_PRESS :
           strcmp(how, "release") == 0 ? CTRL_INPUT_RELEASE :
           strcmp(how, "tap") == 0     ? CTRL_INPUT_TAP : -1;
    if (kind < 0) {
        return ctrlReplyError(call, "bad_how",
                              "\"how\" must be press, release or tap");
    }

    takeOver.asked = ctrlCallBool(call, "take_over", 0);
    result = ctrlInputKey(keys, kind, (int)hold, (int)gap, &takeOver, &events, err, sizeof(err));
    /* An interrupted press may have reached the machine in part, so it is logged as failed too. */
    ctrlActivityNoteOn(kind == CTRL_INPUT_PRESS ? CTRL_ACT_KEY_PRESS :
                       kind == CTRL_INPUT_RELEASE ? CTRL_ACT_KEY_RELEASE : CTRL_ACT_KEY_TAP,
                       keys, result == CTRL_INPUT_QUEUED ? QUEUED_DETAIL : NULL,
                       result > 0 || result == CTRL_INPUT_QUEUED ? CTRL_ACT_DONE : CTRL_ACT_FAILED);
    if (result == CTRL_INPUT_QUEUED) {
        return replyQueued(call, &takeOver, events);
    }
    if (result == CTRL_INPUT_UNKNOWN_KEY) {
        char names[3000];
        char message[3400];

        ctrlInputKeyNames(names, sizeof(names));
        snprintf(message, sizeof(message), "%s The names are: %s", err, names);
        return ctrlReplyError(call, "unknown_key", message);
    }
    if (result <= 0) {
        return replyInputError(call, result, err);
    }
    if (kind == CTRL_INPUT_TAP) {
        ctrlTextAdd(&call->text, "tapped %s, held %d frames\n", keys, (int)hold);
    }
    else if (kind == CTRL_INPUT_PRESS) {
        ctrlTextAdd(&call->text, "%s is down and stays down until how=release\n", keys);
    }
    else {
        ctrlTextAdd(&call->text, "released %s\n", keys);
    }
    noteTakeOver(call, &takeOver, 0);
    noteReplayFirst(call, &takeOver, 0);
    return ctrlReplyDone(call);
}

/* The typed text, quoted, as the Target. */
static void noteTyped(const char* typed, int result)
{
    char quoted[CTRL_ACT_TARGET];

    snprintf(quoted, sizeof(quoted), "\"%.*s\"", (int)sizeof(quoted) - 3, typed);
    ctrlActivityNoteOn(CTRL_ACT_TYPE, quoted, result == CTRL_INPUT_QUEUED ? QUEUED_DETAIL : NULL,
                       result > 0 || result == CTRL_INPUT_QUEUED ? CTRL_ACT_DONE : CTRL_ACT_FAILED);
}

int ctrlOpType(CtrlCall* call)
{
    const char* typed = ctrlCallText(call, "text");
    char  note[400];
    char  err[320];
    Int32 hold = ctrlCallInt(call, "hold", CTRL_TYPE_HOLD_DEFAULT);
    Int32 gap = ctrlCallInt(call, "gap", CTRL_TYPE_GAP_DEFAULT);
    CtrlTakeOver takeOver = { 0 };
    int   events = 0;
    int   frames = 0;
    int   typedChars = 0;
    int   nextHeld = 0;
    int   result;

    if (typed == NULL) {
        return ctrlReplyError(call, "missing_text",
                              "type needs \"text\"");
    }
    if (hold < CTRL_TYPE_HOLD_MIN || hold > CTRL_TYPE_HOLD_MAX ||
        gap < CTRL_TYPE_GAP_MIN || gap > CTRL_TYPE_GAP_MAX)
    {
        return ctrlReplyErrorf(call, "out_of_range", "hold and gap are %d to %d frames; on some "
                               "machines the BIOS reads the keyboard only every 2nd or 3rd "
                               "frame, and shorter ones lose keys", CTRL_TYPE_HOLD_MIN,
                               CTRL_TYPE_HOLD_MAX);
    }

    takeOver.asked = ctrlCallBool(call, "take_over", 0);
    result = ctrlInputType(typed, (int)hold, (int)gap, &takeOver, &events, &frames,
                           &typedChars, &nextHeld, note, sizeof(note), err, sizeof(err));
    /* One activity line for the whole string, not one per key. */
    noteTyped(typed, result);
    if (result == CTRL_INPUT_QUEUED) {
        if (takeOver.asked) {
            jsonOutInt(&call->out, "key_events", events);
        }
        return replyQueued(call, &takeOver, events);
    }
    /* What went in, for a script to resend the rest of the text after a drop. */
    if (result == CTRL_INPUT_STOPPED || result == CTRL_INPUT_DROPPED) {
        jsonOutInt(&call->out, "typed", typedChars);
        if (nextHeld) {
            jsonOutBool(&call->out, "held", 1);
        }
    }
    if (result <= 0) {
        return replyInputError(call, result, err);
    }
    ctrlTextAdd(&call->text,
                "typed %d character%s as %d key events over %d frames\n%s\n"
                "the keys went into the keyboard matrix; whether the program read "
                "them is not checked, so read the screen back.\n%s",
                (int)strlen(typed), strlen(typed) == 1 ? "" : "s", events, frames,
                typed, note);
    noteTakeOver(call, &takeOver, 0);
    noteReplayFirst(call, &takeOver, 0);
    jsonOutInt(&call->out, "key_events", events);
    return ctrlReplyDone(call);
}
