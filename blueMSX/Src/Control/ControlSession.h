/*****************************************************************************
**
** Per-connection agent sessions.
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
#ifndef CONTROL_SESSION_H
#define CONTROL_SESSION_H

#include "ControlClient.h"
#include "ControlHunt.h"
#include "DebugTrace.h"

/* One per connection; its hunt is freed and its trace classes, profile and raster log
** disarmed when the connection ends. */
typedef struct {
    CtrlClient client;
    CtrlHunt*  hunt;
    /* The last stop this client was told of: status and the run ops (ControlOpRun.c) move it
    ** on; reset, restore and a new session set it. */
    UInt32     stopCursor;
    UInt32     reportedDropEpoch; /* epoch of the dropped keys that status last reported, or 0 */
    UInt32     traceMask;      /* DEBUG_TRACE_BIT of each class this client holds armed */
    UInt32     traceArmSeq;    /* the trace seq when it went from holding none to some */
    int        traceEverArmed;
    UInt8      tracePorts[DEBUG_TRACE_PORT_BYTES]; /* the ports its class io holds */
    int        rasterHeld;     /* show=raster armed the machine VDP's raster log */
} CtrlSession;

/* The session of a client, made on first use; NULL when every one is taken. */
CtrlSession* ctrlSessionFor(CtrlClient client);

/* Once per connection before any request. owner is the number its hello gives, or 0.
** Returns what ctrlBreakOpen does. */
int  ctrlSessionOpen(CtrlClient client, int owner);
void ctrlSessionClose(CtrlClient client);

/* Disarms the classes of mask this session holds, and gives its ports back once it holds
** no io. Returns the classes disarmed. */
UInt32 ctrlSessionTraceDrop(CtrlSession* session, UInt32 mask);

#endif
