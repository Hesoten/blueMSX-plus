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
#include "ControlPath.h"
#include <windows.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "Utf8Conv.h"

const char* ctrlPathLeaf(const char* path)
{
    const char* back  = strrchr(path, '\\');
    const char* slash = strrchr(path, '/');

    if (slash != NULL && (back == NULL || slash > back)) {
        back = slash;
    }
    return back != NULL ? back + 1 : path;
}

void ctrlPathLeafStem(const char* path, char* out, int outLen)
{
    const char* leaf = ctrlPathLeaf(path);
    const char* dot  = strrchr(leaf, '.');
    int length = dot != NULL ? (int)(dot - leaf) : (int)strlen(leaf);

    if (length >= outLen) {
        length = outLen - 1;
    }
    memcpy(out, leaf, (size_t)length);
    out[length] = 0;
}

int ctrlPathIsFull(const char* path)
{
    if (isalpha((unsigned char)path[0]) && path[1] == ':' &&
        (path[2] == '\\' || path[2] == '/'))
    {
        return 1;
    }
    return ((path[0] == '\\' && path[1] == '\\') || (path[0] == '/' && path[1] == '/')) &&
           path[2] != '.' && path[2] != '?';
}

static Int64 fileTimeValue(const FILETIME* time)
{
    return ((Int64)time->dwHighDateTime << 32) | time->dwLowDateTime;
}

Int64 ctrlFileWriteTime(const char* path)
{
    WIN32_FILE_ATTRIBUTE_DATA data;
    wchar_t wide[1024];

    if (!PathToWide(path, wide, 1024) ||
        !GetFileAttributesExW(wide, GetFileExInfoStandard, &data))
    {
        return 0;
    }
    return fileTimeValue(&data.ftLastWriteTime);
}

static int writeFailed(char* errText, int errTextLen, DWORD error)
{
    wchar_t wide[200];

    if (FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, error,
                       MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US), wide, 200, NULL) == 0)
    {
        wide[0] = 0;
    }
    wide[wcscspn(wide, L".\r\n")] = 0;
    if (wide[0] == 0 || !WideToUtf8(wide, errText, errTextLen)) {
        snprintf(errText, (size_t)errTextLen, "error %u", (unsigned)error);
    }
    return CTRL_FILE_FAILED;
}

/* Puts temp in place of the file at path, which keeps its permissions and attributes. Returns
** 0 or the system's error, after which the file at path is the old one, or old, MAX_PATH long,
** names where that is now. */
static DWORD replaceFile(const wchar_t* path, const wchar_t* temp, const wchar_t* folder,
                         wchar_t* old)
{
    DWORD error;

    if (GetTempFileNameW(folder, L"bmx", 0, old) == 0) {
        old[0] = 0;
        return GetLastError();
    }
    if (ReplaceFileW(path, temp, old, REPLACEFILE_IGNORE_MERGE_ERRORS, NULL, NULL)) {
        DeleteFileW(old);
        old[0] = 0;
        return 0;
    }
    error = GetLastError();
    /* Only with this error has the old file been moved to the backup name. */
    if (error != ERROR_UNABLE_TO_MOVE_REPLACEMENT_2) {
        DeleteFileW(old);
        old[0] = 0;
    }
    else if (MoveFileExW(old, path, 0)) {
        old[0] = 0;
    }
    return error;
}

int ctrlFileWrite(const char* path, int replace, const void* bytes, UInt32 size,
                  char* errText, int errTextLen)
{
    wchar_t wide[1024];
    wchar_t folder[1024];
    wchar_t temp[MAX_PATH];
    wchar_t old[MAX_PATH] = L"";
    wchar_t* leaf;
    HANDLE  file;
    DWORD   wrote = 0;
    DWORD   error = 0;
    int     exists;

    if (!PathToWide(path, wide, 1024) || GetFullPathNameW(wide, 1024, folder, &leaf) == 0 ||
        leaf == NULL)
    {
        return writeFailed(errText, errTextLen, ERROR_INVALID_NAME);
    }
    exists = GetFileAttributesW(wide) != INVALID_FILE_ATTRIBUTES;
    if (exists && !replace) {
        return CTRL_FILE_EXISTS;
    }
    *leaf = 0;
    if (GetTempFileNameW(folder, L"bmx", 0, temp) == 0) {
        return writeFailed(errText, errTextLen, GetLastError());
    }
    file = CreateFileW(temp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        error = GetLastError();
    }
    else {
        if (!WriteFile(file, bytes, size, &wrote, NULL) || wrote != size) {
            error = GetLastError();
            error = error != 0 ? error : ERROR_DISK_FULL;
        }
        if (!CloseHandle(file) && error == 0) {
            error = GetLastError();
        }
    }
    if (error == 0 && exists) {
        error = replaceFile(wide, temp, folder, old);
    }
    else if (error == 0 && !MoveFileExW(temp, wide, replace ? MOVEFILE_REPLACE_EXISTING : 0)) {
        error = GetLastError();
    }
    if (error == 0) {
        return CTRL_FILE_WRITTEN;
    }
    DeleteFileW(temp);
    if (old[0] != 0) {
        char moved[MAX_PATH * 3];
        int  length;

        writeFailed(errText, errTextLen, error);
        WideToUtf8(old, moved, sizeof(moved));
        length = (int)strlen(errText);
        snprintf(errText + length, (size_t)(errTextLen - length),
                 "; the file that was there is now %s", moved);
        return CTRL_FILE_FAILED_MOVED;
    }
    return !replace && error == ERROR_ALREADY_EXISTS ? CTRL_FILE_EXISTS
                                                     : writeFailed(errText, errTextLen, error);
}

Int64 ctrlFileTimeNow(void)
{
    FILETIME now;

    GetSystemTimeAsFileTime(&now);
    return fileTimeValue(&now);
}
