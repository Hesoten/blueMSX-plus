/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Arch/ArchDialog.h,v $
**
** $Revision: 1.14 $
**
** $Date: 2008-03-30 18:38:39 $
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
#ifndef ARCH_DIALOG_H
#define ARCH_DIALOG_H

#include "Properties.h"

void archShowPropertiesDialog(PropPage page);
void archShowLanguageDialog();
void archShowHelpDialog();
void archShowAboutDialog();
void archShowCassettePosDialog();
void archShowShortcutsEditor();
void archShowKeyboardEditor();
void archShowMixer();
void archShowDebugger();
void archShowTrainer();
void archShowMachineEditor();

void archShowNoRomInZipDialog();
void archShowNoDiskInZipDialog();
void archShowNoCasInZipDialog();
/* A cartridge that cannot share the machine with the other slot or a built-in
** chip: says so and returns 1. cartName is the file or the name of a cartridge
** without one. Win32 only. */
int  archCartClashRefused(Properties* properties, int cartNo, int romType, const char* cartName);
/* A dropped file that is neither a known type nor a ROM. Win32 only. */
void archShowUnknownFileTypeDialog(const char* fileName);
/* machineName is the config the user asked for and identifies which failure
** mode message to show (missing dir vs invalid config.ini vs no selection). */
void archShowStartEmuFailDialog(const char* machineName);
/* Tells what a directory volume left out. Win32 only. */
void archShowDirDiskSkippedDialog(int tooLarge, int onlineOnly, int subDirs);
void archShowDirUnreadable(const char* directory);
/* Nonzero when there is no one to ask, as in a run without a window. */
int  archUnattended(void);
void archReportDirUnattended(const char* directory, int written);
/* The questions around writing the changes of the MSX back to a directory.
** Win32 only. Changes: 1 write, 2 discard, 0 cancel. The others: nonzero to go on. */
int  archAskDirChanges(const char* directory, int created, int changed, int deleted, int skipped, int mass);
int  archAskDirInvalid(const char* directory);
int  archAskDirHostError(const char* directory);
void archShowDirStateLoaded(void);
void archShowDirWriteFailed(int failed, const char* session);
/* reason is a GAMEREADER_* value other than GAMEREADER_AVAILABLE. cartSlot is
** the slot that goes without; it reaches the message only for
** GAMEREADER_NO_DEVICE. */
void archShowGameReaderUnavailableDialog(int reason, int cartSlot);

void archMaximizeWindow();
void archMinimizeWindow();
void archCloseWindow();

#endif
