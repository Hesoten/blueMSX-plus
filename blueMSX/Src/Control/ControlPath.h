/*****************************************************************************
**
** File path helpers for control requests.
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
#ifndef CONTROL_PATH_H
#define CONTROL_PATH_H

#include "MsxTypes.h"

/* The file name after the last \ or /. */
const char* ctrlPathLeaf(const char* path);

/* The file name without its folder and its last extension, cut to fit out. */
void ctrlPathLeafStem(const char* path, char* out, int outLen);

/* C:\..., C:/... or \\server\...; not \\.\ and \\?\, which can name a device. Anything else
** opens against the emulator's folder. */
int ctrlPathIsFull(const char* path);

/* The last write time of a file, in 100 ns units; 0 when it is not there. */
Int64 ctrlFileWriteTime(const char* path);
/* The time now, in the units of ctrlFileWriteTime. */
Int64 ctrlFileTimeNow(void);

/* Writes a whole file under a temporary name in the same folder, then renames it, so a write
** that fails leaves a file already there as it was. One replaced keeps its permissions and
** attributes; without replace it is refused. */
#define CTRL_FILE_WRITTEN      0
#define CTRL_FILE_EXISTS       1
#define CTRL_FILE_FAILED       2   /* errText gets the system's reason */
#define CTRL_FILE_FAILED_MOVED 3   /* also failed; errText also names where the file there is now */
#define CTRL_FILE_ERROR_MAX 1024   /* room for any errText */
int   ctrlFileWrite(const char* path, int replace, const void* bytes, UInt32 size,
                    char* errText, int errTextLen);

#endif
