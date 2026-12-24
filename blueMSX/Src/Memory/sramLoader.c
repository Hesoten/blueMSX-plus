/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Memory/sramLoader.c,v $
**
** $Revision: 1.7 $
**
** $Date: 2008-03-30 18:38:44 $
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
#include "sramLoader.h"
#include "Board.h"
#include "AmdFlash.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include "Utf8Conv.h"

/* After stdio.h: pkg_fopen overrides fopen for UTF-8 paths. */
#include "PacketFileSystem.h"


/* 259 characters is the longest path Windows opens; ".flash" and the ".tmp"
** written beside it take ten. */
#define SAVE_PATH_MAX 249
#define UNREADABLE_MAX 16

/* The last name made, without its extension, and the name the same ROM had when
** names were split before their conversion to UTF-8. Empty when they are equal. */
static char newBase[512];
static char oldBase[2048];

/* Saves whose file could not be read. Writing them would replace the contents
** the user still has with those of an empty memory. */
static char unreadable[UNREADABLE_MAX][512];

static int findUnreadable(const char* filename)
{
    int i;
    for (i = 0; i < UNREADABLE_MAX; i++) {
        if (strcmp(unreadable[i], filename) == 0) {
            return i;
        }
    }
    return -1;
}

static void setUnreadable(const char* filename, int isUnreadable)
{
    int i = findUnreadable(filename);

    if (isUnreadable && i < 0) {
        i = findUnreadable("");
        if (i >= 0) {
            Utf8CopyBounded(filename, unreadable[i], sizeof(unreadable[i]));
        }
    }
    else if (!isUnreadable && i >= 0) {
        unreadable[i][0] = 0;
    }
}

/* What lies between the last separator before the last dot and that dot. */
static void copyStem(const char* name, char* stem, int size)
{
    const char* end = strrchr(name, '.');
    const char* start = end;
    int length;

    stem[0] = 0;
    if (end == NULL) {
        return;
    }
    while (start > name && start[-1] != '/' && start[-1] != '\\') {
        start--;
    }
    length = (int)(end - start);
    if (length >= size) {
        length = size - 1;
    }
    memcpy(stem, start, length);
    stem[length] = 0;
}

static int utf16Length(const char* utf8)
{
    int length = 0;
    for (; *utf8; utf8++) {
        if ((*utf8 & 0xC0) != 0x80) {
            length += (*utf8 & 0xF8) == 0xF0 ? 2 : 1;
        }
    }
    return length;
}

/* The name is converted before it is split, because the second byte of a
** Shift_JIS character can be a backslash. */
const char* sramCreateFilenameWithSuffix(const char* romFilename, char* suffix, char* ext)
{
    static char SRAMfileName[512];
    const char* dir = boardGetBaseDirectory();
    char utf8[1536];
    char stem[1536];
    char raw[2048];
    int size;

    if (ext == NULL) {
        ext = ".sram";
    }

    copyStem(romFilename, stem, sizeof(stem));
    snprintf(raw, sizeof(raw), "%s" DIR_SEPARATOR "%s%s", dir, stem, suffix);
    AnyToUtf8(raw, oldBase, sizeof(oldBase));

    AnyToUtf8(romFilename, utf8, sizeof(utf8));
    copyStem(utf8, stem, sizeof(stem));
    size = (int)(sizeof(newBase) - sizeof(".flash") - strlen(dir) - strlen(suffix));
    snprintf(raw, sizeof(raw), "%s" DIR_SEPARATOR "%s%s", dir, stem, suffix);
    if (strcmp(raw, oldBase) != 0) {
        /* Only a name that changes anyway is shortened to what Windows opens. */
        while (stem[0] && utf16Length(raw) > SAVE_PATH_MAX) {
            Utf8CopyBounded(stem, utf8, (int)strlen(stem));
            strcpy(stem, utf8);
            snprintf(raw, sizeof(raw), "%s" DIR_SEPARATOR "%s%s", dir, stem, suffix);
        }
    }
    utf8[0] = 0;
    Utf8CopyBounded(stem, utf8, size);
    snprintf(newBase, sizeof(newBase), "%s" DIR_SEPARATOR "%s%s", dir, utf8, suffix);
    if (strcmp(newBase, oldBase) == 0) {
        oldBase[0] = 0;
    }

    snprintf(SRAMfileName, sizeof(SRAMfileName), "%s%s", newBase, ext);

    return SRAMfileName;
}

const char* sramReadFilename(const char* filename)
{
    static char oldName[sizeof(oldBase) + 8];
    char image[sizeof(newBase) + 8];
    size_t n = strlen(newBase);
    int size;

    if (oldBase[0] == 0 || strncmp(filename, newBase, n) != 0 || filename[n] != '.' ||
        sramFileStatus(filename, &size) != SRAM_FILE_MISSING) {
        return filename;
    }
    if (strcmp(filename + n, ".flash") == 0) {
        snprintf(image, sizeof(image), "%s.sram", newBase);
        if (sramFileStatus(image, &size) != SRAM_FILE_MISSING) {
            return filename;
        }
    }
    snprintf(oldName, sizeof(oldName), "%s%s", oldBase, filename + n);
    if (utf16Length(oldName) > 259 || sramFileStatus(oldName, &size) == SRAM_FILE_MISSING) {
        return filename;
    }
    return oldName;
}

const char* sramCreateFilename(const char* romFilename) {
    return sramCreateFilenameWithSuffix(romFilename, "", NULL);
}
void sramLoad(const char* filename, UInt8* sram, int length, void* header, int headerLength) {
    const char* readName = sramReadFilename(filename);
    int size;
    int status = sramFileStatus(readName, &size);
    int failed;
    FILE* file;

    setUnreadable(filename, 0);

    file = fopen(readName, "rb");
    if (file != NULL) {
        if (headerLength > 0) {
            char* readHeader[256];

            fread(readHeader, 1, headerLength, file);
            if (memcmp(readHeader, header, headerLength) && !ferror(file)) {
                fclose(file);
                return;
            }
        }
        fread(sram, 1, length, file);
        failed = ferror(file);
        fclose(file);
    }
    else {
        failed = status != SRAM_FILE_MISSING;
    }
    if (failed) {
        setUnreadable(filename, 1);
        amdFlashReportProblem(AMDFLASH_PROBLEM_UNREADABLE, readName, filename);
    }
}

void sramSave(const char* filename, UInt8* sram, int length, void* header, int headerLength) {
    FILE* file;

    if (findUnreadable(filename) >= 0) {
        return;
    }
    file = fopen(filename, "wb");
    if (file != NULL) {
        if (headerLength > 0) {
            fwrite(header, 1, headerLength, file);
        }
        fwrite(sram, 1, length, file);
        fclose(file);
    }
}

void sramSaveOver(const char* filename, const UInt8* data, int length)
{
    FILE* file;

    if (findUnreadable(filename) >= 0) {
        return;
    }
    file = fopen(filename, "r+b");
    if (file == NULL) {
        sramSave(filename, (UInt8*)data, length, NULL, 0);
        return;
    }
    fwrite(data, 1, length, file);
    fclose(file);
}

int sramFileStatus(const char* filename, int* size)
{
#ifdef _WIN32
    WIN32_FILE_ATTRIBUTE_DATA data;
    wchar_t wName[1024];
    DWORD error;

    *size = 0;
    if (!PathToWide(filename, wName, 1024)) {
        return SRAM_FILE_ERROR;
    }
    if (!GetFileAttributesExW(wName, GetFileExInfoStandard, &data)) {
        error = GetLastError();
        return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND ?
               SRAM_FILE_MISSING : SRAM_FILE_ERROR;
    }
    if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || data.nFileSizeHigh != 0 ||
        data.nFileSizeLow > 0x7fffffff) {
        return SRAM_FILE_ERROR;
    }
    *size = (int)data.nFileSizeLow;
    return SRAM_FILE_PRESENT;
#else
    FILE* file = fopen(filename, "rb");
    long length;

    *size = 0;
    if (file == NULL) {
        return errno == ENOENT ? SRAM_FILE_MISSING : SRAM_FILE_ERROR;
    }
    fseek(file, 0, SEEK_END);
    length = ftell(file);
    fclose(file);
    if (length < 0) {
        return SRAM_FILE_ERROR;
    }
    *size = (int)length;
    return SRAM_FILE_PRESENT;
#endif
}

UInt8* sramLoadFile(const char* filename, int* length)
{
    FILE* file = fopen(filename, "rb");
    UInt8* data;
    long size;

    if (file == NULL) {
        return NULL;
    }
    fseek(file, 0, SEEK_END);
    size = ftell(file);
    fseek(file, 0, SEEK_SET);
    if (size < 0 || size > 64 * 1024 * 1024) {
        fclose(file);
        return NULL;
    }
    data = (UInt8*)malloc(size > 0 ? size : 1);
    if (data != NULL && (long)fread(data, 1, size, file) != size) {
        free(data);
        data = NULL;
    }
    fclose(file);
    *length = (int)size;
    return data;
}

int sramSaveReplace(const char* filename, const UInt8* data, int length)
{
    char tmpName[600];
    FILE* file;
    int ok;

    if (strlen(filename) + 5 > sizeof(tmpName)) {
        return 0;
    }
    sprintf(tmpName, "%s.tmp", filename);

    file = fopen(tmpName, "wb");
    if (file == NULL) {
        return 0;
    }
    ok = (int)fwrite(data, 1, length, file) == length;
    ok = fclose(file) == 0 && ok;

#ifdef _WIN32
    {
        wchar_t wTmp[1024];
        wchar_t wName[1024];

        if (!PathToWide(tmpName, wTmp, 1024)) {
            return 0;
        }
        if (ok) {
            ok = PathToWide(filename, wName, 1024) &&
                 MoveFileExW(wTmp, wName, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
        }
        if (!ok) {
            DeleteFileW(wTmp);
        }
    }
#else
    if (ok) {
        ok = rename(tmpName, filename) == 0;
    }
    if (!ok) {
        remove(tmpName);
    }
#endif
    return ok;
}

