/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Emulator/LaunchFile.c,v $
**
** $Revision: 1.32 $
**
** $Date: 2009-04-30 03:53:28 $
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
#include "LaunchFile.h"
#include "RomTypeList.h"
#include "IsFileExtension.h"
#include "ziphelper.h"
#include "CartridgeSamples.h"
#include "RomLoader.h"
#include "FileHistory.h"
#include "Emulator.h"
#include "Board.h"
#include "ArchFile.h"
#include "Disk.h"
#include "Actions.h"
#include "Casette.h"
#include "ArchDialog.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ArchDialog.h"


// PacketFileSystem.h Need to be included after all other includes
#include "PacketFileSystem.h"


void archUpdateMenu(int show);

/* Nonzero once the user has been asked or already told why, so that
** tryLaunchUnknownFile answers -1 rather than a plain failure. */
static int launchAnswered = 0;

int launchFileAnswered(void)
{
    return launchAnswered;
}

/* zipGetFileList hands back a run of NUL terminated names, so the byte length
** is only recoverable by walking the entries. */
static int fileListSize(const char* list, int count)
{
    int size = 0;

    while (count-- > 0) {
        size += (int)strlen(list + size) + 1;
    }
    return size;
}

/* Concatenating the runs is all a merge takes. Takes ownership of the inputs so
** the caller does not have to track which of them a zip actually produced. */
static char* fileListMerge(char* a, int countA, char* b, int countB,
                           char* c, int countC, int* count)
{
    int   sizeA = fileListSize(a, countA);
    int   sizeB = fileListSize(b, countB);
    int   sizeC = fileListSize(c, countC);
    char* list  = NULL;

    *count = countA + countB + countC;
    if (*count > 0) {
        list = malloc(sizeA + sizeB + sizeC);
        if (list == NULL) {
            *count = 0;
        }
        else {
            if (sizeA > 0) memcpy(list, a, sizeA);
            if (sizeB > 0) memcpy(list + sizeA, b, sizeB);
            if (sizeC > 0) memcpy(list + sizeA + sizeB, c, sizeC);
        }
    }
    free(a);
    free(b);
    free(c);
    return list;
}

/* Takes the samples of a cartridge out of a list of tapes. */
static void fileListDropSamples(char* list, int* count)
{
    char* to = list;
    int left;

    for (left = *count; left > 0; left--) {
        int len = (int)strlen(list) + 1;

        if (cartridgeSampleIsFile(list)) {
            (*count)--;
        }
        else {
            memmove(to, list, len);
            to += len;
        }
        list += len;
    }
}

int insertCartridge(Properties* properties, int drive, const char* fname, const char* inZipFile, RomType romType, int forceAutostart) {
    int autostart = forceAutostart == 1 || properties->cartridge.autoReset;
    int noautostart = forceAutostart == -1;
    char romName[512] = "";
    char filename[512] = "";
    char prettyRomName[256] = "";
    int romRead = 0;
    int isZip = isFileExtension(fname, ".zip");

    launchAnswered = 0;
    if (fname) strcpy(filename, fname);
    
    emulatorResetMixer();

    if (isZip) {
        if (inZipFile != NULL) {
            strcpy(romName, inZipFile);
        }
        else {
            // This is really ugly and should be done nicer...
            // The idea is to get files of three types and merge them into
            // one list. Maybe it should be done in zipGetFileList?
            int i;
            char* fileList;
            int countRom;
            int countRi;
            int countMx1;
            int countMx2;
            int countSms;
            int countCol;
            int countSg;
            int countSc;
            char* fileListRom = zipGetFileList(filename, ".rom", &countRom);
            char* fileListRi  = zipGetFileList(filename, ".ri",  &countRi);
            char* fileListMx1 = zipGetFileList(filename, ".mx1", &countMx1);
            char* fileListMx2 = zipGetFileList(filename, ".mx2", &countMx2);
            char* fileListSms = zipGetFileList(filename, ".sms", &countSms);
            char* fileListCol = zipGetFileList(filename, ".col", &countCol);
            char* fileListSg  = zipGetFileList(filename, ".sg",  &countSg);
            char* fileListSc  = zipGetFileList(filename, ".sc",  &countSc);
            int count = countRom + countRi + countMx1 + countMx2 + countSms + countCol + countSg + countSc;
            int sizeRom = 0;
            int sizeRi  = 0;
            int sizeMx1 = 0;
            int sizeMx2 = 0;
            int sizeSms = 0;
            int sizeCol = 0;
            int sizeSg = 0;
            int sizeSc = 0;

            for (i = 0; i < countRom; i++) {
                sizeRom += (int)strlen(fileListRom + sizeRom) + 1;
            }
            for (i = 0; i < countRi; i++) {
                sizeRi += (int)strlen(fileListRi + sizeRi) + 1;
            }
            for (i = 0; i < countMx1; i++) {
                sizeMx1 += (int)strlen(fileListMx1 + sizeMx1) + 1;
            }
            for (i = 0; i < countMx2; i++) {
                sizeMx2 += (int)strlen(fileListMx2 + sizeMx2) + 1;
            }
            for (i = 0; i < countSms; i++) {
                sizeSms += (int)strlen(fileListSms + sizeSms) + 1;
            }
            for (i = 0; i < countCol; i++) {
                sizeCol += (int)strlen(fileListCol + sizeCol) + 1;
            }
            for (i = 0; i < countSg; i++) {
                sizeSg += (int)strlen(fileListSg + sizeSg) + 1;
            }
            for (i = 0; i < countSc; i++) {
                sizeSc += (int)strlen(fileListSc + sizeSc) + 1;
            }

            fileList = malloc(sizeRom + sizeMx1 + sizeMx2 + sizeSms + sizeCol + sizeRi + sizeSg + sizeSc);
            memcpy(fileList, fileListRom, sizeRom);
            memcpy(fileList + sizeRom, fileListMx1, sizeMx1);
            memcpy(fileList + sizeRom + sizeMx1, fileListMx2, sizeMx2);
            memcpy(fileList + sizeRom + sizeMx1 + sizeMx2, fileListSms, sizeSms);
            memcpy(fileList + sizeRom + sizeMx1 + sizeMx2 + sizeSms, fileListCol, sizeCol);
            memcpy(fileList + sizeRom + sizeMx1 + sizeMx2 + sizeSms + sizeCol, fileListRi, sizeRi);
            memcpy(fileList + sizeRom + sizeMx1 + sizeMx2 + sizeSms + sizeCol + sizeRi, fileListSg, sizeSg);
            memcpy(fileList + sizeRom + sizeMx1 + sizeMx2 + sizeSms + sizeCol + sizeRi + sizeSg, fileListSc, sizeSc);

            if(fileListRom) free(fileListRom);
            if(fileListRi)  free(fileListRi);
            if(fileListMx1) free(fileListMx1);
            if(fileListMx2) free(fileListMx2);
            if(fileListSms) free(fileListSms);
            if(fileListCol) free(fileListCol);
            if(fileListSg)  free(fileListSg);
            if(fileListSc)  free(fileListSc);

            if (count == 0) {
                free(fileList);
                archShowNoRomInZipDialog();
                launchAnswered = 1;
                return 0;
            }

            if (count == 1) {
                strcpy(romName, fileList);
            }
            else {
                char* filename = archFilenameGetOpenRomZip(properties, drive, fname, fileList, count, &autostart, &romType);
                if (filename == NULL) {
                    free(fileList);
                    launchAnswered = 1;
                    return 0;
                }
                strcpy(romName, filename);
            }
            free(fileList);
        }
    }
    {
        int size;
        char* buf = romLoad(filename, isZip ? romName : NULL, &size);

        if (buf != NULL) {
            MediaType* mediaType  = mediaDbGuessRom(buf, size);
            RomType    chkRomType = mediaDbGetRomType(mediaType);
            strcpy(prettyRomName, mediaDbGetPrettyString(mediaType));
            free(buf);
            romRead = 1;

            if (romType == ROM_UNKNOWN) {
                romType = chkRomType;
            }
        }
    }

    {
        RomType builtin = romTypeListCartFromName(filename);
        if (builtin != ROM_UNKNOWN) {
            romType = builtin;
        }
    }

    /* Here the type is known even when only the file's contents tell it. The
    ** cartridge a slot already holds, put back when the machine starts, is let be. */
    if ((properties->media.carts[drive].type != romType ||
         strcmp(properties->media.carts[drive].fileName, filename) != 0 ||
         strcmp(properties->media.carts[drive].fileNameInZip, romName) != 0) &&
        archCartClashRefused(properties, drive, romType, filename)) {
        launchAnswered = 1;
        return 0;
    }

    if (romRead) {
        setExtendedRomName(drive, prettyRomName[0] != 0 ? prettyRomName : stripPathExt(isZip ? romName : filename));
    }

    if (drive == 0) {
        strcpy(properties->media.carts[0].fileName, filename);
        strcpy(properties->media.carts[0].fileNameInZip, romName);
        properties->media.carts[0].type = romType;
#ifndef NO_FILE_HISTORY
        updateFileHistory(*properties->filehistory.cartridge[0], 
                          properties->filehistory.cartridgeType[0], 
                          filename, romType);
#endif
    }
    else {
        strcpy(properties->media.carts[1].fileName, filename);
        strcpy(properties->media.carts[1].fileNameInZip, romName);
        properties->media.carts[1].type = romType;
#ifndef NO_FILE_HISTORY
        updateFileHistory(*properties->filehistory.cartridge[1], 
                          properties->filehistory.cartridgeType[1], 
                          filename, romType);
#endif
    }

    boardNoteUserCartridge(drive);

    if (autostart && !noautostart) {
        emulatorStop();
        emulatorStart(NULL);
    }
    else if (emulatorGetState() != EMU_STOPPED) {
        emulatorSuspend();
        boardChangeCartridge(drive, romType, filename, isZip ? romName : NULL);
        emulatorResume();
    }
    else {
        boardChangeCartridge(drive, romType, filename, isZip ? romName : NULL);
    }

    return 1;
}

int insertDiskette(Properties* properties, int drive, const char* fname, const char* inZipFile, int forceAutostart) {
    char diskName[512] = "";
    char filename[512] = "";
    int autostart = forceAutostart == 1 || (drive == 0 ? properties->diskdrive.autostartA : 0);
    int noautostart = forceAutostart == -1;
    int isZip = isFileExtension(fname, ".zip");

    if (diskIsHostMediumName(fname)) {
        return 0;
    }
    if (!actionHarddiskCanChange(drive, 0)) {
        return 0;
    }

    if (fname) strcpy(filename, fname);

    emulatorResetMixer();

    if (isZip) {
        if (inZipFile != NULL) {
            strcpy(diskName, inZipFile);
        }
        else {
            // This is really ugly and should be done nicer...
            // The idea is to get files of three types and merge them into
            // one list. Maybe it should be done in zipGetFileList?
            int i;
            char* fileList;
            int countDsk;
            int countDi1;
            int countDi2;
            int count360;
            int count720;
            int countSf7;
            char* fileListDsk = zipGetFileList(filename, ".dsk", &countDsk);
            char* fileListDi1 = zipGetFileList(filename, ".di1", &countDi1);
            char* fileListDi2 = zipGetFileList(filename, ".di2", &countDi2);
            char* fileList360 = zipGetFileList(filename, ".360", &count360);
            char* fileList720 = zipGetFileList(filename, ".720", &count720);
            char* fileListSf7 = zipGetFileList(filename, ".Sf7", &countSf7);
            int count = countDsk + countDi1 + countDi2 + count360 + count720 + countSf7;
            int sizeDsk = 0;
            int sizeDi1 = 0;
            int sizeDi2 = 0;
            int size360 = 0;
            int size720 = 0;
            int sizeSf7 = 0;

            for (i = 0; i < countDsk; i++) {
                sizeDsk += (int)strlen(fileListDsk + sizeDsk) + 1;
            }
            for (i = 0; i < countDi1; i++) {
                sizeDi1 += (int)strlen(fileListDi1 + sizeDi1) + 1;
            }
            for (i = 0; i < countDi2; i++) {
                sizeDi2 += (int)strlen(fileListDi2 + sizeDi2) + 1;
            }
            for (i = 0; i < count360; i++) {
                size360 += (int)strlen(fileList360 + size360) + 1;
            }
            for (i = 0; i < count720; i++) {
                size720 += (int)strlen(fileList720 + size720) + 1;
            }
            for (i = 0; i < countSf7; i++) {
                sizeSf7 += (int)strlen(fileListSf7 + sizeSf7) + 1;
            }

            fileList = malloc(sizeDsk + sizeDi1 + sizeDi2 + size360 + size720 + sizeSf7);
            memcpy(fileList, fileListDsk, sizeDsk);
            memcpy(fileList + sizeDsk, fileListDi1, sizeDi1);
            memcpy(fileList + sizeDsk + sizeDi1, fileListDi2, sizeDi2);
            memcpy(fileList + sizeDsk + sizeDi1 + sizeDi2, fileList360, size360);
            memcpy(fileList + sizeDsk + sizeDi1 + sizeDi2 + size360, fileList720, size720);
            memcpy(fileList + sizeDsk + sizeDi1 + sizeDi2 + size360 + size720, fileListSf7, sizeSf7);

            if(fileListDsk) free(fileListDsk);
            if(fileListDi1) free(fileListDi1);
            if(fileListDi2) free(fileListDi2);
            if(fileList360) free(fileList360);
            if(fileList720) free(fileList720);
            if(fileListSf7) free(fileListSf7);

            if (count == 0) {
                free(fileList);
                archShowNoDiskInZipDialog();
                launchAnswered = 1;
                return 0;
            }

            if (count == 1) {
                strcpy(diskName, fileList);
            }
            else {
                char* filename = archFilenameGetOpenDiskZip(properties, drive, fname, fileList, count, &autostart);
                if (filename == NULL) {
                    free(fileList);
                    launchAnswered = 1;
                    return 0;
                }
                strcpy(diskName, filename);
            }
            free(fileList);
        }
    }

    if (!actionDirWriteBack(drive)) {
        return 0;
    }

    strcpy(properties->media.disks[drive].fileName, filename);
    strcpy(properties->media.disks[drive].fileNameInZip, diskName);
    updateExtendedDiskName(drive, properties->media.disks[drive].fileName, properties->media.disks[drive].fileNameInZip);
#ifndef NO_FILE_HISTORY
    if (drive < 2) {
        updateFileHistory(*properties->filehistory.diskdrive[drive], properties->filehistory.diskdriveFormat[drive], filename,
                          diskIsDirPath(filename) ? properties->media.disks[drive].dirFormat : 0);
    }
#endif

    if (autostart && !noautostart) {
        emulatorStop();
        emulatorStart(NULL);
    }
    else if (emulatorGetState() != EMU_STOPPED) {
        int unreadable = 0;

        emulatorSuspend();
        boardChangeDiskette(drive, filename, isZip ? diskName : NULL);
#if defined(_WIN32) || defined(WIN32)
        unreadable = diskIsDirPath(filename) && !diskIsDir(drive);
        if (unreadable) {
            properties->media.disks[drive].fileName[0] = 0;
            properties->media.disks[drive].fileNameInZip[0] = 0;
            updateExtendedDiskName(drive, properties->media.disks[drive].fileName, properties->media.disks[drive].fileNameInZip);
            boardChangeDiskette(drive, NULL, NULL);
        }
#endif
        emulatorResume();
#if defined(_WIN32) || defined(WIN32)
        if (unreadable) {
            archShowDirUnreadable(filename);
        }
        else if (diskIsDir(drive)) {
            actionDirInsertedNotice();
        }
#endif
    }

    return 1;
}

#if defined(_WIN32) || defined(WIN32)
/* fname may point into the history, which the insert reorders, so it is not read after the insert. */
int insertDisketteRecalled(Properties* properties, int drive, const char* fname)
{
    int format = 0;
    int previous = properties->media.disks[drive].dirFormat;

    if (drive >= 2 || !diskIsDirPath(fname)) {
        return insertDiskette(properties, drive, fname, NULL, 0);
    }
    if (!actionDirWriteBack(drive)) {
        return 0;
    }
#ifndef NO_FILE_HISTORY
    {
        int i;

        for (i = 0; i < MAX_HISTORY; i++) {
            if (strcmp(properties->filehistory.diskdrive[drive][i], fname) == 0) {
                format = properties->filehistory.diskdriveFormat[drive][i];
                break;
            }
        }
    }
#endif
    properties->media.disks[drive].dirFormat = format;
    diskSetDirFormat(drive, format);
    if (!insertDiskette(properties, drive, fname, NULL, 0)) {
        properties->media.disks[drive].dirFormat = previous;
        diskSetDirFormat(drive, previous);
        return 0;
    }
    return 1;
}
#endif

int insertCassette(Properties* properties, int drive, const char* fname, const char* inZipFile, int forceAutostart) {
    int autostart = forceAutostart == 1;
    int noautostart = forceAutostart == -1;
    char tapeName[512] = "";
    char filename[512] = "";
    int isZip = isFileExtension(fname, ".zip");

    if (fname) strcpy(filename, fname);

    if (isZip) {
        if (inZipFile != NULL) {
            strcpy(tapeName, inZipFile);
        }
        else {
            int count, countCas, countTsx, countWav;
            char* listCas = zipGetFileList(filename, ".cas", &countCas);
            char* listTsx = zipGetFileList(filename, ".tsx", &countTsx);
            char* listWav = zipGetFileList(filename, ".wav", &countWav);
            /* Merged rather than taken in order of preference: a zip holding
            ** both a .cas and a .tsx has to offer the user both. */
            char* fileList = fileListMerge(listCas, countCas, listTsx, countTsx,
                                           listWav, countWav, &count);

            if (fileList == NULL) {
                archShowNoCasInZipDialog();
                launchAnswered = 1;
                return 0;
            }

            if (count == 1) {
                strcpy(tapeName, fileList);
            }
            else {
                char* filename = archFilenameGetOpenCasZip(properties, fname, fileList, count, &autostart);
                if (filename == NULL) {
                    free(fileList);
                    launchAnswered = 1;
                    return 0;
                }
                strcpy(tapeName, filename);
            }
            free(fileList);
        }
    }

    strcpy(properties->media.tapes[0].fileName, filename);
    strcpy(properties->media.tapes[0].fileNameInZip, tapeName);
    updateExtendedCasName(0, properties->media.tapes[0].fileName, properties->media.tapes[0].fileNameInZip);
#ifndef NO_FILE_HISTORY
    updateFileHistory(*properties->filehistory.cassette[0], NULL, filename, 0);
#endif

    if (autostart && !noautostart) {
        emulatorStart(NULL);
    }
    else if (emulatorGetState() != EMU_STOPPED) {
        emulatorSuspend();
        boardChangeCassette(0, filename, isZip ? tapeName : NULL);
        emulatorResume();
    }

    return 1;
}

static int insertDisketteOrCartridge(Properties* properties, int drive, const char* fname, int forceAutostart) 
{
    int countDsx;
    int countDi1;
    int countDi2;
    int count360;
    int count720;
    int countSf7;
    int countRox;
    int countRi;
    int countMx1;
    int countMx2;
    int countSms;
    int countCol;
    int countSg;
    int countSc;
    int countCas;
    char* fileListDsk = NULL;
    char* fileListRom = NULL;
    char* fileListDsx = zipGetFileList(fname, ".dsk", &countDsx);
    char* fileListDi1 = zipGetFileList(fname, ".di1", &countDi1);
    char* fileListDi2 = zipGetFileList(fname, ".di2", &countDi2);
    char* fileList360 = zipGetFileList(fname, ".360", &count360);
    char* fileList720 = zipGetFileList(fname, ".720", &count720);
    char* fileListSf7 = zipGetFileList(fname, ".sf7", &countSf7);
    char* fileListRox = zipGetFileList(fname, ".rom", &countRox);
    char* fileListRi  = zipGetFileList(fname, ".ri",  &countRi);
    char* fileListMx1 = zipGetFileList(fname, ".mx1", &countMx1);
    char* fileListMx2 = zipGetFileList(fname, ".mx2", &countMx2);
    char* fileListSms = zipGetFileList(fname, ".sms", &countSms);
    char* fileListCol = zipGetFileList(fname, ".col", &countCol);
    char* fileListSg  = zipGetFileList(fname, ".sg",  &countSg);
    char* fileListSc  = zipGetFileList(fname, ".sc",  &countSc);
    int   countTsx, countWav;
    char* listCas = zipGetFileList(fname, ".cas", &countCas);
    char* listTsx = zipGetFileList(fname, ".tsx", &countTsx);
    char* listWav = zipGetFileList(fname, ".wav", &countWav);
    char* fileListCas;
    int countRom = countRox + countRi + countMx1 + countMx2 + countSms + countCol + countSg + countSc;
    int countDsk = countDsx + countDi1 + countDi2 + count360 + count720 + countSf7;
    char* fileList;
    int sizeDsk = 0;
    int sizeDsx = 0;
    int sizeDi1 = 0;
    int sizeDi2 = 0;
    int size360 = 0;
    int size720 = 0;
    int sizeSf7 = 0;
    int sizeRox = 0;
    int sizeRi  = 0;
    int sizeRom = 0;
    int sizeMx1 = 0;
    int sizeMx2 = 0;
    int sizeSms = 0;
    int sizeCol = 0;
    int sizeSg  = 0;
    int sizeSc  = 0;
    int sizeCas = 0;
    int success = 0;
    const char* filename;
    int autostart;
    int romType;
    int i;

    if (countRom > 0) {
        fileListDropSamples(listWav, &countWav);
    }
    /* One cassette list, so a zip holding only a .tsx still opens the chooser
    ** instead of falling through as "nothing recognised". */
    fileListCas = fileListMerge(listCas, countCas, listTsx, countTsx,
                                listWav, countWav, &countCas);

    // First merge different dsk formats into one list
    for (i = 0; i < countDsx; i++) {
        sizeDsx += (int)strlen(fileListDsx + sizeDsx) + 1;
    }
    for (i = 0; i < countDi1; i++) {
        sizeDi1 += (int)strlen(fileListDi1 + sizeDi1) + 1;
    }
    for (i = 0; i < countDi2; i++) {
        sizeDi2 += (int)strlen(fileListDi2 + sizeDi2) + 1;
    }
    for (i = 0; i < count360; i++) {
        size360 += (int)strlen(fileList360 + size360) + 1;
    }
    for (i = 0; i < count720; i++) {
        size720 += (int)strlen(fileList720 + size720) + 1;
    }
    for (i = 0; i < countSf7; i++) {
        sizeSf7 += (int)strlen(fileListSf7 + sizeSf7) + 1;
    }

    if (countDsk > 0) {
        fileListDsk = malloc(sizeDsx + sizeDi1 + sizeDi2 + size360 + size720 + sizeSf7);
        memcpy(fileListDsk, fileListDsx, sizeDsx);
        memcpy(fileListDsk + sizeDsx, fileListDi1, sizeDi1);
        memcpy(fileListDsk + sizeDsx + sizeDi1, fileListDi2, sizeDi2);
        memcpy(fileListDsk + sizeDsx + sizeDi1 + sizeDi2, fileList360, size360);
        memcpy(fileListDsk + sizeDsx + sizeDi1 + sizeDi2 + size360, fileList720, size720);
        memcpy(fileListDsk + sizeDsx + sizeDi1 + sizeDi2 + size360 + size720, fileListSf7, sizeSf7);
    }
    if(fileListDsx) free(fileListDsx);
    if(fileListDi1) free(fileListDi1);
    if(fileListDi2) free(fileListDi2);
    if(fileList360) free(fileList360);
    if(fileList720) free(fileList720);
    if(fileListSf7) free(fileListSf7);

    // Then merge different dsk formats into one list
    for (i = 0; i < countRox; i++) {
        sizeRox += (int)strlen(fileListRox + sizeRox) + 1;
    }
    for (i = 0; i < countRi; i++) {
        sizeRi += (int)strlen(fileListRi + sizeRi) + 1;
    }
    for (i = 0; i < countMx1; i++) {
        sizeMx1 += (int)strlen(fileListMx1 + sizeMx1) + 1;
    }
    for (i = 0; i < countMx2; i++) {
        sizeMx2 += (int)strlen(fileListMx2 + sizeMx2) + 1;
    }
    for (i = 0; i < countSms; i++) {
        sizeSms += (int)strlen(fileListSms + sizeSms) + 1;
    }
    for (i = 0; i < countCol; i++) {
        sizeCol += (int)strlen(fileListCol + sizeCol) + 1;
    }
    for (i = 0; i < countSg; i++) {
        sizeSg += (int)strlen(fileListSg + sizeSg) + 1;
    }
    for (i = 0; i < countSc; i++) {
        sizeSc += (int)strlen(fileListSc + sizeSc) + 1;
    }

    if (countRom > 0) {
        fileListRom = malloc(sizeRox + sizeMx1 + sizeMx2 + sizeSms + sizeCol + sizeRi + sizeSg + sizeSc);
        memcpy(fileListRom, fileListRox, sizeRox);
        memcpy(fileListRom + sizeRox, fileListMx1, sizeMx1);
        memcpy(fileListRom + sizeRox + sizeMx1, fileListMx2, sizeMx2);
        memcpy(fileListRom + sizeRox + sizeMx1 + sizeMx2, fileListSms, sizeSms);
        memcpy(fileListRom + sizeRox + sizeMx1 + sizeMx2 + sizeSms, fileListCol, sizeCol);
        memcpy(fileListRom + sizeRox + sizeMx1 + sizeMx2 + sizeSms + sizeCol, fileListRi, sizeRi);
        memcpy(fileListRom + sizeRox + sizeMx1 + sizeMx2 + sizeSms + sizeCol + sizeRi, fileListSg, sizeSg);
        memcpy(fileListRom + sizeRox + sizeMx1 + sizeMx2 + sizeSms + sizeCol + sizeRi + sizeSg, fileListSc, sizeSc);
    }
    if(fileListRox) free(fileListRox);
    if(fileListRi)  free(fileListRi);
    if(fileListMx1) free(fileListMx1);
    if(fileListMx2) free(fileListMx2);
    if(fileListSms) free(fileListSms);
    if(fileListCol) free(fileListCol);
    if(fileListSg)  free(fileListSg);
    if(fileListSc)  free(fileListSc);

    // Finally check different types...
    if (fileListDsk == NULL && fileListRom == NULL && fileListCas == NULL) {
        return 0;
    }

    if (fileListDsk == NULL && fileListCas == NULL) {
        free(fileListRom);
        return insertCartridge(properties, drive, fname, NULL, ROM_UNKNOWN, 0);
    }

    if (fileListRom == NULL && fileListCas == NULL) {
        free(fileListDsk);
        return insertDiskette(properties, drive, fname, NULL, 0);
    }

    if (fileListRom == NULL && fileListDsk == NULL) {
        free(fileListCas);
        return insertCassette(properties, 0, fname, NULL, 0);
    }

    for (i = 0; i < countRom; i++) {
        sizeRom += (int)strlen(fileListRom + sizeRom) + 1;
    }

    for (i = 0; i < countDsk; i++) {
        sizeDsk += (int)strlen(fileListDsk + sizeDsk) + 1;
    }

    for (i = 0; i < countCas; i++) {
        sizeCas += (int)strlen(fileListCas + sizeCas) + 1;
    }

    fileList = malloc(sizeDsk + sizeRom + sizeCas);
    memcpy(fileList, fileListRom, sizeRom);
    memcpy(fileList + sizeRom, fileListDsk, sizeDsk);
    memcpy(fileList + sizeRom + sizeDsk, fileListCas, sizeCas);

    autostart = forceAutostart;

    filename = archFilenameGetOpenAnyZip(properties, fname, fileList, countDsk + countRom + countCas, &autostart, &romType);
    if (filename == NULL) {
        launchAnswered = 1;
    }
    if (filename != NULL) {
        if (isFileExtension(filename, ".rom") || isFileExtension(filename, ".ri") || 
            isFileExtension(filename, ".mx1") || isFileExtension(filename, ".mx2") || 
            isFileExtension(filename, ".sms") || isFileExtension(filename, ".col") || 
            isFileExtension(filename, ".sg") || isFileExtension(filename, ".sc")) {
            success = insertCartridge(properties, drive, fname, filename, romType, autostart);
        }
        else if (isFileExtension(filename, ".dsk") || 
                isFileExtension(filename, ".di1") || isFileExtension(filename, ".di2") || 
                isFileExtension(filename, ".360") || isFileExtension(filename, ".720") || 
                isFileExtension(filename, ".sf7")) 
        {
            success = insertDiskette(properties, drive, fname, filename, autostart);
        }
        else if (isFileExtension(filename, ".cas") || isFileExtension(filename, ".tsx") ||
                 isFileExtension(filename, ".wav")) {
            success = insertCassette(properties, 0, fname, filename, autostart);
        }
    }

    if(fileListDsk) free(fileListDsk);
    if(fileListRom) free(fileListRom);
    if(fileListCas) free(fileListCas);
    if(fileList) free(fileList);

    return success;
}

/* The names tryLaunchUnknownFile knows what to do with. */
int launchFileIsSupported(const char* fileName)
{
    return isFileExtension(fileName, ".sta") || isFileExtension(fileName, ".cap") ||
           isFileExtension(fileName, ".rom") || isFileExtension(fileName, ".ri")  ||
           isFileExtension(fileName, ".mx1") || isFileExtension(fileName, ".mx2") ||
           isFileExtension(fileName, ".sms") || isFileExtension(fileName, ".col") ||
           isFileExtension(fileName, ".sg")  || isFileExtension(fileName, ".sc")  ||
           isFileExtension(fileName, ".dsk") || isFileExtension(fileName, ".di1") ||
           isFileExtension(fileName, ".di2") || isFileExtension(fileName, ".360") ||
           isFileExtension(fileName, ".720") || isFileExtension(fileName, ".sf7") ||
           isFileExtension(fileName, ".cas") || isFileExtension(fileName, ".tsx") ||
           isFileExtension(fileName, ".wav") || isFileExtension(fileName, ".zip");
}

/* A file of any extension whose size and "AB" header look like a ROM image.
** A .sram is left out: inserted as a cartridge it would save over itself. */
static int launchFileLooksLikeRom(const char* fileName)
{
    UInt8 head[0x4002];
    size_t length;
    long size;
    FILE* file;

    if (isFileExtension(fileName, ".sram")) {
        return 0;
    }

    file = fopen(fileName, "rb");
    if (file == NULL) {
        return 0;
    }
    fseek(file, 0, SEEK_END);
    size = ftell(file);
    if (size < 0x2000 || size > 64 * 1024 * 1024 || size % 0x2000 != 0) {
        fclose(file);
        return 0;
    }
    fseek(file, 0, SEEK_SET);
    length = fread(head, 1, sizeof(head), file);
    fclose(file);

    return (length >= 2 && head[0] == 'A' && head[1] == 'B') ||
           (length == sizeof(head) && head[0x4000] == 'A' && head[0x4001] == 'B');
}

int tryLaunchUnknownFile(Properties* properties, const char* fileName, int forceAutostart) 
{
    int rv = 0;

    launchAnswered = 0;

    /* A replay is a saved state with an input log inside it, so it opens the
    ** same way and starts playing itself. */
    if (isFileExtension(fileName, ".sta") || isFileExtension(fileName, ".cap")) {
        emulatorSuspend();
        if (!actionDirWriteBack(-1)) {
            emulatorResume();
            return 0;
        }
        if (emulatorGetState() != EMU_STOPPED) {
            emulatorStop();
        }
        emulatorStart(fileName);
        actionDirStateNotice();
        return 1;
    }

    if (isFileExtension(fileName, ".rom") || isFileExtension(fileName, ".ri") || 
        isFileExtension(fileName, ".mx1") || isFileExtension(fileName, ".mx2") || 
        isFileExtension(fileName, ".sms") || isFileExtension(fileName, ".col") || 
        isFileExtension(fileName, ".sg") || isFileExtension(fileName, ".sc")) 
    {
        rv = insertCartridge(properties, properties->cartridge.quickStartDrive, fileName, NULL, ROM_UNKNOWN, forceAutostart);
    }
    else if (isFileExtension(fileName, ".dsk") || 
             isFileExtension(fileName, ".di1") || isFileExtension(fileName, ".di2") || 
             isFileExtension(fileName, ".360") || isFileExtension(fileName, ".720") || 
             isFileExtension(fileName, ".sf7")) 
    {
        int drive = properties->diskdrive.quickStartDrive;
        if (diskImageFileSize(fileName) >= 1024 * 1024) {
            drive = diskGetHdDriveId(0, 0);
        }

        rv = insertDiskette(properties, drive, fileName, NULL, forceAutostart);
    }
    else if (isFileExtension(fileName, ".cas") || isFileExtension(fileName, ".tsx") ||
             isFileExtension(fileName, ".wav")) {
        if (properties->cassette.rewindAfterInsert) tapeRewindNextInsert();
        rv = insertCassette(properties, 0, fileName, NULL, forceAutostart);
    }
    else if (isFileExtension(fileName, ".zip")) {
        rv = insertDisketteOrCartridge(properties, properties->cartridge.quickStartDrive, fileName, forceAutostart);
    }
    else if (launchFileLooksLikeRom(fileName)) {
        rv = insertCartridge(properties, properties->cartridge.quickStartDrive, fileName, NULL, ROM_UNKNOWN, forceAutostart);
    }

    archUpdateMenu(0);

    return rv ? 1 : (launchAnswered ? -1 : 0);
}

