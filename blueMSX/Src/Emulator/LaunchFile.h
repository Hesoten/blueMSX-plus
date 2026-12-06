/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Emulator/LaunchFile.h,v $
**
** $Revision: 1.7 $
**
** $Date: 2008-03-30 18:38:40 $
**
** More info: http://www.bluemsx.com
**
** Copyright (C) 2003-2006 Daniel Vik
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
#ifndef LAUNCH_FILE_H
#define LAUNCH_FILE_H

#include "MediaDb.h"
#include "Properties.h"

/* Whether tryLaunchUnknownFile knows how to open a name like this. */
int launchFileIsSupported(const char* fileName);

/* 1 when it opened, 0 when it could not, and -1 when the user was asked and
** said no or has already been shown why. A caller that reports a failure has
** to test for 0, or it complains a second time over a dialog. */
int tryLaunchUnknownFile(Properties* properties, const char* fileName, int forceAutostart);
int insertCartridge(Properties* properties, int drive, const char* fname, const char* inZipFile, RomType romType, int forceAutostart);
/* Nonzero when the last insertCartridge failed after telling the user why. */
int launchFileAnswered(void);
int insertDiskette(Properties* properties, int drive, const char* fname, const char* inZipFile, int forceAutostart);
#if defined(_WIN32) || defined(WIN32)
/* A floppy directory goes in with the format the drive's history recorded for it, else MSX-DOS 2. */
int insertDisketteRecalled(Properties* properties, int drive, const char* fname);
#endif
int insertCassette(Properties* properties, int drive, const char* fname, const char* inZipFile, int forceAutostart);

#endif


