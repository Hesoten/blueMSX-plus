/*****************************************************************************
**
** The cassette deck of the web build.
** Copyright (C) 2026 Hesoten
** See https://github.com/Hesoten/blueMSX-plus for change history.
**
** Redistribution and use in source and binary forms, with or without
** modification, are permitted provided that the following conditions are met:
**
** 1. Redistributions of source code must retain the above copyright notice,
**    this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above copyright notice,
**    this list of conditions and the following disclaimer in the documentation
**    and/or other materials provided with the distribution.
**
** 3. Neither the name of the copyright holder nor the names of its
**    contributors may be used to endorse or promote products derived from
**    this software without specific prior written permission.
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
** AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
** IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
** ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
** LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
** CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
** SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
** INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
** CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
** ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
** POSSIBILITY OF SUCH DAMAGE.
**
******************************************************************************
*/
/* The core keeps a tape in memory and writes its file when a save ends and when the tape is
** ejected. Themes, save states and the end of emulation also use tapeInsert, so the linker
** option --wrap redirects it here (see the Makefile). */
#include <stdio.h>
#include <string.h>
#include <emscripten.h>
#include "MsxTypes.h"
#include "Board.h"
#include "Casette.h"
#include "Properties.h"
#include "TapeSignal.h"
#include "Web.h"

static UInt32 tapeWrites;       /* changes whenever the MSX writes to the tape */
static UInt32 writesBefore;     /* tapeWrites when the tape was inserted */
static UInt64 savedT;           /* end of the last waveform save to a CAS file, in T-states */
static int    leftAt;           /* position of the tape that was ejected last */
static struct { int position, writable; } nextTape;

int  __real_tapeInsert(char* name, const char* inZip);
void __real_tapeSetReadOnly(int readOnly);
UInt8 __real_tapeWrite(UInt8 value);
void __real_tapeFlush(void);
int  __real_tapeSignalUpdateWav(const char* name);
int  __real_tapeSignalSaveCas(const char* name, const UInt8* marker, int markerSize, int align8);

UInt8 __wrap_tapeWrite(UInt8 value)
{
    UInt8 ok;
    if (webReplaying()) return 1;
    ok = __real_tapeWrite(value);
    if (ok) tapeWrites++;
    return ok;
}
/* The BIOS patch calls this at the end of a save, and only then is the file written. */
void __wrap_tapeFlush(void)
{
    __real_tapeFlush();
    if (tapeWrites != writesBefore) tapeWrites++;
}
int __wrap_tapeSignalUpdateWav(const char* name)
{
    if (tapeSignalRecordDirty()) tapeWrites++;
    return __real_tapeSignalUpdateWav(name);
}
int __wrap_tapeSignalSaveCas(const char* name, const UInt8* marker, int markerSize, int align8)
{
    tapeWrites++;
    savedT = tapeSignalGetPosT();
    return __real_tapeSignalSaveCas(name, marker, markerSize, align8);
}

/* Commits a recording in progress to the tape, as every seek does. */
static void endTapeSave(void) { tapeSignalSetPosT(tapeSignalGetPosT()); }

/* Returns the position in the unit of tapeSetCurrentPos. driving is tapeSignalIsDriving from
** before any seek, because a seek clears it. When it is 0, a CAS tape uses the byte position of
** the BIOS patch. */
static int tapePosition(int driving)
{
    if (!tapeSignalIsActive() || (!driving && !tapeIsSignalOnly() && !tapeSignalRecordDirty())) return tapeGetCurrentPos();
    /* A waveform saved to a CAS file has no byte positions until the file is read again. The end
    ** of the tape is returned, so that the next save overwrites nothing. */
    if (!tapeIsSignalOnly() && tapeSignalRecordDirty() && tapeSignalGetPosT() >= savedT) return 0x7fffffff;
    return tapeSignalGetPosAsByte();
}

int __wrap_tapeInsert(char* name, const char* inZip)
{
    Properties* properties = propGetGlobalProperties();
    const char* leaf;
    char path[512];
    FILE* file;
    int ok;

    if (tapeIsInserted()) {
        int driving = tapeSignalIsDriving();
        endTapeSave();
        leftAt = tapePosition(driving);
        /* Without this the core rewrites a CAS file even when nothing was saved to it. */
        if (tapeWrites == writesBefore) __real_tapeSetReadOnly(1);
    }
    ok = __real_tapeInsert(NULL, NULL);
    writesBefore = tapeWrites;
    if (name == NULL) return ok;

    leaf = strrchr(name, '/');
    snprintf(path, sizeof(path), "/tmp/%s.pos", leaf ? leaf + 1 : name);
    tapeSetDirectory("/tmp", "");
    file = fopen(path, "w");
    if (file != NULL) {
        fprintf(file, "POS:%d", nextTape.position);
        fclose(file);
    }
    ok = __real_tapeInsert(name, inZip);
    __real_tapeSetReadOnly(!nextTape.writable);
    properties->cassette.readOnly = !nextTape.writable;
    snprintf(properties->media.tapes[0].fileName, sizeof(properties->media.tapes[0].fileName), "%s", name);
    return ok;
}

void __wrap_tapeSetReadOnly(int readOnly)
{
    if (readOnly && tapeIsInserted()) {
        int driving = tapeSignalIsDriving();
        endTapeSave();
        if (driving && !tapeIsSignalOnly() && !tapeSignalRecordDirty()) tapeSetCurrentPos(tapeSignalGetPosAsByte());
    }
    __real_tapeSetReadOnly(readOnly);
    webEvent("tapeReadOnly", readOnly, 0);
}

/* Sets the start position of the next tape and whether the MSX may write to it. This also
** applies to the tape of a save state. */
EMSCRIPTEN_KEEPALIVE void webNextTape(int position, int writable)
{
    nextTape.position = position;
    nextTape.writable = writable;
}

/* An empty path ejects the tape. */
EMSCRIPTEN_KEEPALIVE void webInsertTape(const char* path)
{
    char name[512];

    snprintf(name, sizeof(name), "%s", path);
    if (name[0] == 0) propGetGlobalProperties()->media.tapes[0].fileName[0] = 0;
    boardChangeCassette(0, name, "");
}

EMSCRIPTEN_KEEPALIVE void webTapeWritable(int on)
{
    propGetGlobalProperties()->cassette.readOnly = !on;
    tapeSetReadOnly(!on);
}

EMSCRIPTEN_KEEPALIVE UInt32 webTapeWrites(void) { return tapeWrites; }
EMSCRIPTEN_KEEPALIVE int webTapePosition(void)  { return tapeIsInserted() ? tapePosition(tapeSignalIsDriving()) : leftAt; }
EMSCRIPTEN_KEEPALIVE int webTapeLeftAt(void)    { return leftAt; }

EMSCRIPTEN_KEEPALIVE void webTapeSeek(int position)
{
    endTapeSave();
    tapeSetCurrentPos(position);
}

/* Returns one line per file on the tape: position, TapeContentType and name, separated by tabs. */
EMSCRIPTEN_KEEPALIVE const char* webTapeFiles(void)
{
    static char list[1024 * 48];
    Properties* properties = propGetGlobalProperties();
    TapeContent* files;
    int count, i, k, n = 0;

    /* Insert the tape again after a write, because the core lists the files as they were when the
    ** tape was inserted. */
    if (tapeIsInserted() && tapeWrites != writesBefore) {
        char name[512];
        snprintf(name, sizeof(name), "%s", properties->media.tapes[0].fileName);
        webNextTape(webTapePosition(), !properties->cassette.readOnly);
        boardChangeCassette(0, name, "");
    }
    list[0] = 0;
    files = tapeGetContent(&count);
    for (i = 0; i < count && n < (int)sizeof(list) - 48; i++) {
        n += sprintf(list + n, "%d\t%d\t", files[i].pos, files[i].type);
        for (k = 0; k < 6 && files[i].fileName[k] != 0; k++) {
            int c = (UInt8)files[i].fileName[k];
            /* The katakana codes A1 to DF of Japanese machines are U+FF61 to U+FF9F. */
            if (c >= 0xa1 && c <= 0xdf) {
                c += 0xff61 - 0xa1;
                n += sprintf(list + n, "%c%c%c", 0xe0 | c >> 12, 0x80 | (c >> 6 & 63), 0x80 | (c & 63));
            }
            else list[n++] = c < 0x20 || c > 0x7e ? '?' : c;
        }
        list[n++] = '\n';
        list[n]   = 0;
    }
    return list;
}
