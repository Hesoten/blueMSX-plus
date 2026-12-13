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
#ifndef CONTROL_SNAPSHOT_ARG_H
#define CONTROL_SNAPSHOT_ARG_H

#include "Board.h"
#include "ControlCall.h"

#define CTRL_SNAPSHOT_QUOTED_MAX (BOARD_SNAPSHOT_NAME_MAX + 4)

/* " \"name\"", to put after the word snapshot; "" for the one with no name (NULL). */
const char* ctrlSnapshotArgQuote(const char* name, char* out, int outLen);

/* Adds the names of the snapshots that exist. */
void ctrlSnapshotArgListNames(CtrlText* text);

/* Refuses BOARD_SNAPSHOT_NONE and BOARD_SNAPSHOT_BAD_NAME; returns 0 for another outcome. verb
** and done go into the message, for example "restore" and "restored". */
int ctrlSnapshotArgRefuse(CtrlCall* call, int outcome, const char* name, const char* verb,
                          const char* done);

#endif
