/*****************************************************************************
**
** Snapshot argument of an op call.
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
#include "ControlSnapshotArg.h"
#include <stdio.h>

const char* ctrlSnapshotArgQuote(const char* name, char* out, int outLen)
{
    if (name == NULL) {
        return "";
    }
    snprintf(out, (size_t)outLen, " \"%s\"", name);
    return out;
}

void ctrlSnapshotArgListNames(CtrlText* text)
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

static int refuseNone(CtrlCall* call, const char* name, const char* verb, const char* done)
{
    char   quoted[CTRL_SNAPSHOT_QUOTED_MAX];
    UInt32 tick;

    if (boardSnapshotDroppedByCartridge(name, &tick)) {
        ctrlTextAdd(&call->text, "no snapshot%s to %s: it was forgotten by a cartridge change "
                    "at tick %u, as a state no longer fits the machine once a cartridge "
                    "changes. Nothing was %s.",
                    ctrlSnapshotArgQuote(name, quoted, sizeof(quoted)), verb, (unsigned)tick, done);
    }
    else if (name != NULL) {
        ctrlTextAdd(&call->text, "no snapshot%s to %s: none was taken by that name, or a "
                    "hard reset, a machine change or a state load has dropped it since. "
                    "Nothing was %s.", ctrlSnapshotArgQuote(name, quoted, sizeof(quoted)), verb,
                    done);
    }
    else {
        ctrlTextAdd(&call->text, "no snapshot to %s: none was taken, or a hard reset, a "
                    "machine change, a state load or a cartridge change has dropped it "
                    "since. Take one with op=take.", verb);
    }
    ctrlSnapshotArgListNames(&call->text);
    return ctrlReplyTextAsError(call, "no_snapshot");
}

int ctrlSnapshotArgRefuse(CtrlCall* call, int outcome, const char* name, const char* verb,
                          const char* done)
{
    if (outcome == BOARD_SNAPSHOT_NONE) {
        return refuseNone(call, name, verb, done);
    }
    if (outcome == BOARD_SNAPSHOT_BAD_NAME) {
        ctrlTextAdd(&call->text, "a snapshot name is 1 to %d letters, digits, _ . or -, so "
                    "nothing was %s.", BOARD_SNAPSHOT_NAME_MAX, done);
        ctrlSnapshotArgListNames(&call->text);
        return ctrlReplyTextAsError(call, "bad_name");
    }
    return 0;
}
