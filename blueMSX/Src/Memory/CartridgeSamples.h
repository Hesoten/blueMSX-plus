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
#ifndef CARTRIDGE_SAMPLES_H
#define CARTRIDGE_SAMPLES_H

#include "MsxTypes.h"
#include "MediaDb.h"

/* 16 bit mono at AUDIO_SAMPLERATE; data is NULL when there is no usable file. */
typedef struct {
    Int16* data;
    UInt32 size;
} CartridgeSample;

/* Reads <name>_0.wav and on, all from the first place that applies: image when it is a zip with
** samples of that name, <image name>_voice.zip beside it, or the folder of image. Only the first
** failure is reported. */
void cartridgeSamplesLoad(CartridgeSample* samples, int count, RomType device, const char* image, const char* name);
/* Whether path is named like a sample of one of the cartridges. */
int cartridgeSampleIsFile(const char* path);
void cartridgeSamplesFree(CartridgeSample* samples, int count);

#endif
