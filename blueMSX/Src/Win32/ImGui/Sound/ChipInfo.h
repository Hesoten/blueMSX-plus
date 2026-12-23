/*****************************************************************************
**
** Names, colours and order of the sound chips, for the tool windows.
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
#ifndef CHIP_INFO_H
#define CHIP_INFO_H

#include <stddef.h>
#include "imgui.h"
extern "C" {
#include "AudioMixer.h"
}

namespace sound {

/* Names the kind of chip in the settings: "scc", or "y8960:opll" for a block. The slot is left out, so
** that a cartridge is the same one in another slot. */
void         chipSettingName(const MixerInstanceInfo& i, char* out, size_t size);

/* MIXER_CHANNEL_*; a Y8960 block takes the colours and headings of the type it stands in for. */
int          lookType(const MixerInstanceInfo& i);
/* 0xRRGGBB, for dark or light panels. */
unsigned int chipColor(const MixerInstanceInfo& i, bool dark = true);
/* That as ImGui takes it. */
inline ImU32 rgb(unsigned int hex, int alpha = 255)
{
    return IM_COL32(hex >> 16 & 255, hex >> 8 & 255, hex & 255, alpha);
}
/* The engine playing a type that has several, else "". */
const char*  engineName(int type);
/* The name of one of the engines of a type: a PROP_YM2413_BACKEND_* or PROP_Y8950_BACKEND_*. */
const char*  engineNameOf(int type, int engine);

/* info holds all count chips present, as one's title depends on the others. */
void         chipTitle(const MixerInstanceInfo* info, int count, int i, char* out, size_t size);
void         chipShortTitle(const MixerInstanceInfo* info, int count, int i, char* out, size_t size);

/* Music chips by type, then PCM and the machine's own noises; then by slot. */
bool         instanceBefore(const MixerInstanceInfo& a, const MixerInstanceInfo& b);

/* The built-in sounds of an OPLL, 1 to 15; 0 is the one a program defines. */
const char*  opllPatchName(int patch);

enum { CLASS_MAIN, CLASS_RHYTHM, CLASS_WAVE, CLASS_ADPCM };
int          voiceClassOf(const MixerVoiceInfo& v);
const char*  className(int type, int cls);
unsigned int classColor(int type, int cls, bool dark = true);

}

#endif
