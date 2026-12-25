/*****************************************************************************
**
** Samples of a cartridge's sound chip, read from WAV files.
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
#include "CartridgeSamples.h"
#include "ArchFile.h"
#include "AudioMixer.h"
#include "Board.h"
#include "IsFileExtension.h"
#include "RomLoader.h"
#include "WavParser.h"
#include "ziphelper.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char* const sampleNames[] = { "playball", "nettou_yakyuu" };

/* Whether the last part of path is <name>_<number>.wav, in upper or lower case and without
** leading zeros. */
static int isSampleOf(const char* path, const char* name)
{
    path = zipEntryLeaf(path);
    for (; *name != 0; name++, path++) {
        if (tolower((unsigned char)*path) != *name) {
            return 0;
        }
    }
    if (*path++ != '_' || !isdigit((unsigned char)*path) || (*path == '0' && isdigit((unsigned char)path[1]))) {
        return 0;
    }
    while (isdigit((unsigned char)*path)) {
        path++;
    }
    return strlen(path) == 4 && isFileExtension(path, ".wav");
}

int cartridgeSampleIsFile(const char* path)
{
    int i;

    for (i = 0; i < (int)(sizeof(sampleNames) / sizeof(sampleNames[0])); i++) {
        if (isSampleOf(path, sampleNames[i])) {
            return 1;
        }
    }
    return 0;
}

static int zipHasSamples(const char* zip, const char* name)
{
    int   count;
    int   found = 0;
    char* list = zipGetFileList(zip, ".wav", &count);
    char* entry;

    for (entry = list; count > 0 && !found; count--) {
        found = isSampleOf(entry, name);
        entry += strlen(entry) + 1;
    }
    free(list);
    return found;
}

void cartridgeSamplesLoad(CartridgeSample* samples, int count, RomType device, const char* image, const char* name)
{
    char zip[512];
    int inZip = 1;
    int reported = 0;
    int i;

    if (isFileExtension(image, ".zip") && zipHasSamples(image, name)) {
        snprintf(zip, sizeof(zip), "%s", image);
    }
    else {
        romPathBeside(image, 1, "_voice.zip", zip, sizeof(zip));
        inZip = archFileExists(zip);
    }

    for (i = 0; i < count; i++) {
        char   leaf[64];
        char   path[512];
        int    size = 0;
        UInt8* file;

        samples[i].data = NULL;
        samples[i].size = 0;

        snprintf(leaf, sizeof(leaf), "%s_%d.wav", name, i);
        if (inZip) {
            snprintf(path, sizeof(path), "%s/%s", zip, leaf);
            file = zipLoadFileByLeaf(zip, leaf, &size);
        }
        else {
            romPathBeside(image, 0, leaf, path, sizeof(path));
            file = romLoad(path, NULL, &size);
        }
        if (file != NULL) {
            samples[i].data = wavToSamples(file, size, AUDIO_SAMPLERATE, &samples[i].size);
        }
        if (samples[i].data == NULL && !reported) {
            reported = 1;
            boardReportDeviceFile(device, path, file != NULL ? DEVICE_FILE_UNUSABLE : DEVICE_FILE_MISSING);
        }
        free(file);
    }
}

void cartridgeSamplesFree(CartridgeSample* samples, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        free(samples[i].data);
        samples[i].data = NULL;
        samples[i].size = 0;
    }
}
