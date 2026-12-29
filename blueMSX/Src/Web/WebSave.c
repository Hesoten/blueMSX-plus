/*****************************************************************************
**
** Saves SRAM and flash memory while the machine runs.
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
/* Save files are also written while the machine runs, because the page can close at any time.
** A device keeps using the buffer it passes to sramLoad, so the linker option --wrap redirects
** sramLoad here to record the buffers. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <emscripten.h>
#include "MsxTypes.h"
#include "AmdFlash.h"
#include "Emulator.h"
#include "RTC.h"
#include "sramLoader.h"

typedef struct {
    char   name[512];
    UInt8* data;
    int    length;
    char   header[256];
    int    headerLength;
    UInt32 sum;
} SaveMemory;

static SaveMemory saves[32];
static int        saveCount;

static UInt32 sumOf(const UInt8* data, int length)
{
    UInt32 sum = 2166136261u;
    UInt32 word;

    for (; length >= 4; length -= 4, data += 4) {
        memcpy(&word, data, 4);
        sum = (sum ^ word) * 16777619u;
        sum ^= sum >> 15;
    }
    while (length-- > 0) sum = (sum ^ *data++) * 16777619u;
    return sum;
}

/* The memory of devices without a save file, as it was when they were created. */
typedef struct {
    char   name[512];
    UInt8* data;
    int    length;
} UnsavedMemory;

static UnsavedMemory unsaved[32];
static int           unsavedCount;

static void addUnsaved(const char* name, const UInt8* data, int length)
{
    UnsavedMemory* u = &unsaved[unsavedCount];

    if (unsavedCount == sizeof(unsaved) / sizeof(unsaved[0]) || (u->data = malloc(length)) == NULL) {
        return;
    }
    snprintf(u->name, sizeof(u->name), "%s", name);
    memcpy(u->data, data, length);
    u->length = length;
    unsavedCount++;
}

static int saveFileExists(const char* name)
{
    int size;
    return sramFileStatus(name, &size) != SRAM_FILE_MISSING;
}

/* Devices save when the machine ends, even if the program never wrote to them. No file is
** created for these, because it would replace one that was imported in the meantime. */
void __real_sramSave(const char* name, UInt8* data, int length, void* header, int headerLength);

void __wrap_sramSave(const char* name, UInt8* data, int length, void* header, int headerLength)
{
    int i;

    for (i = 0; i < unsavedCount; i++) {
        const UnsavedMemory* u = &unsaved[i];
        if (strcmp(u->name, name) == 0 && length <= u->length && memcmp(u->data, data, length) == 0 && !saveFileExists(name)) {
            return;
        }
    }
    __real_sramSave(name, data, length, header, headerLength);
}

void __real_sramLoad(const char* name, UInt8* data, int length, void* header, int headerLength);

void __wrap_sramLoad(const char* name, UInt8* data, int length, void* header, int headerLength)
{
    SaveMemory* s = &saves[saveCount];
    int exists = saveFileExists(sramReadFilename(name));

    __real_sramLoad(name, data, length, header, headerLength);
    if (!exists && name[0] != 0) addUnsaved(name, data, length);
    if (name[0] == 0 || saveCount == sizeof(saves) / sizeof(saves[0]) || headerLength > (int)sizeof(s->header)) {
        return;
    }
    saveCount++;
    snprintf(s->name, sizeof(s->name), "%s", name);
    s->data   = data;
    s->length = length;
    if (headerLength > 0) memcpy(s->header, header, headerLength);
    s->headerLength = headerLength;
    s->sum = sumOf(data, length);
}

/* A flash saves itself, because only it knows which file and which part of it to write. */
static AmdFlash* flashes[16];
static int       flashCount;

AmdFlash* __real_amdFlashCreate(AmdType type, int flashSize, int sectorSize, UInt32 writeProtectMask,
                                void* romData, int size, const char* sramFilename, int persistMode);

AmdFlash* __wrap_amdFlashCreate(AmdType type, int flashSize, int sectorSize, UInt32 writeProtectMask,
                                void* romData, int size, const char* sramFilename, int persistMode)
{
    int before = saveCount;
    AmdFlash* flash = __real_amdFlashCreate(type, flashSize, sectorSize, writeProtectMask, romData, size, sramFilename, persistMode);

    if (flashCount < (int)(sizeof(flashes) / sizeof(flashes[0]))) {
        saveCount = before;     /* drops the record of its sramLoad */
        flashes[flashCount++] = flash;
    }
    return flash;
}

static RTC* clockIc;            /* NULL while the machine has none */

RTC* __real_rtcCreate(int enable, char* cmosName);
void __real_rtcDestroy(RTC* rtc);

RTC* __wrap_rtcCreate(int enable, char* cmosName)
{
    return clockIc = __real_rtcCreate(enable, cmosName);
}

void __wrap_rtcDestroy(RTC* rtc)
{
    clockIc = NULL;
    __real_rtcDestroy(rtc);
}

/* Writes the save files whose memory changed and returns their number, without the file of the
** clock, whose time always changes. The devices exist only while the machine is on. */
EMSCRIPTEN_KEEPALIVE int webSaveSram(void)
{
    int written = 0;
    int i;

    if (emulatorGetState() == EMU_STOPPED) {
        return 0;
    }
    if (clockIc != NULL) rtcSave(clockIc);
    for (i = 0; i < saveCount; i++) {
        SaveMemory* s = &saves[i];
        UInt32 sum = sumOf(s->data, s->length);
        if (sum != s->sum) {
            s->sum = sum;
            sramSave(s->name, s->data, s->length, s->header, s->headerLength);
            written++;
        }
    }
    for (i = 0; i < flashCount; i++) {
        written += amdFlashSave(flashes[i]);
    }
    return written;
}
