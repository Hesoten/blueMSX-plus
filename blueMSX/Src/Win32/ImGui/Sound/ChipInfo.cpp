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
#include <stdio.h>
#include <string.h>
#include "ChipInfo.h"
extern "C" {
#include "Properties.h"
#include "Y8950.h"
#include "YM2413.h"
}

namespace sound {

static const char* typeName(int type)
{
    switch (type) {
    case MIXER_CHANNEL_PSG:        return "PSG";
    case MIXER_CHANNEL_SCC:        return "SCC";
    case MIXER_CHANNEL_MSXMUSIC:   return "MSX-MUSIC";
    case MIXER_CHANNEL_MSXAUDIO:   return "MSX-AUDIO";
    case MIXER_CHANNEL_MOONSOUND:  return "MoonSound";
    case MIXER_CHANNEL_YAMAHA_SFG: return "SFG";
    case MIXER_CHANNEL_KEYBOARD:   return "KEYCLICK";
    case MIXER_CHANNEL_PCM:        return "PCM";
    case MIXER_CHANNEL_IO:         return "I/O";
    case MIXER_CHANNEL_MIDI:       return "MIDI";
    case MIXER_CHANNEL_CASSETTE:   return "CAS";
    case MIXER_CHANNEL_OPNA_FM:    return "OPNA";
    case MIXER_CHANNEL_OPNA_SSG:   return "OPNA";
    case MIXER_CHANNEL_Y8960:      return "Y8960";
    }
    return "?";
}

void chipSettingName(const MixerInstanceInfo& i, char* out, size_t size)
{
    snprintf(out, size, i.name[0] ? "%s:%s" : "%s", typeName(i.type), i.name);
    for (char* c = out; *c; c++) {
        if (*c >= 'A' && *c <= 'Z') *c += 'a' - 'A';
        if (*c == ',' || *c == ' ') *c = '_';
    }
}

/* For a panel showing only ALL, too narrow for the full name. */
static const char* shortName(int type)
{
    switch (type) {
    case MIXER_CHANNEL_MSXMUSIC:  return "MUSIC";
    case MIXER_CHANNEL_MSXAUDIO:  return "AUDIO";
    case MIXER_CHANNEL_MOONSOUND: return "MOON";
    }
    return typeName(type);
}

static unsigned int typeColor(int type)
{
    switch (type) {
    case MIXER_CHANNEL_PSG:        return 0x5fe39a;
    case MIXER_CHANNEL_SCC:        return 0x4cc9ff;
    case MIXER_CHANNEL_MSXMUSIC:   return 0xff8a65;
    case MIXER_CHANNEL_MSXAUDIO:   return 0xf2d05a;
    case MIXER_CHANNEL_MOONSOUND:  return 0xffb547;
    case MIXER_CHANNEL_YAMAHA_SFG: return 0x7fa8ff;
    case MIXER_CHANNEL_KEYBOARD:   return 0xc5ccd6;
    case MIXER_CHANNEL_PCM:        return 0x3fd8c8;
    case MIXER_CHANNEL_IO:         return 0x9fb4cc;
    case MIXER_CHANNEL_MIDI:       return 0xe08cff;
    case MIXER_CHANNEL_CASSETTE:   return 0xd9a066;
    case MIXER_CHANNEL_OPNA_FM:    return 0xff7a7a;
    case MIXER_CHANNEL_OPNA_SSG:   return typeColor(MIXER_CHANNEL_PSG);
    }
    return 0xc5ccd6;
}

/* A Y8960 block takes the colours and voice headings of the chip it stands in for. */
int lookType(const MixerInstanceInfo& i)
{
    static const struct { const char* name; int type; } blocks[] = {
        { "SCC", MIXER_CHANNEL_SCC }, { "OPLL", MIXER_CHANNEL_MSXMUSIC }, { "OPL2", MIXER_CHANNEL_MSXAUDIO },
        { "SSG", MIXER_CHANNEL_PSG }, { "OPM", MIXER_CHANNEL_YAMAHA_SFG },
        { "PCM", MIXER_CHANNEL_PCM }, { "KEYCLICK", MIXER_CHANNEL_KEYBOARD }
    };
    for (size_t k = 0; i.type == MIXER_CHANNEL_Y8960 && k < sizeof(blocks) / sizeof(blocks[0]); k++) {
        if (!strcmp(i.name, blocks[k].name)) {
            return blocks[k].type;
        }
    }
    return i.type;
}

static const char* plainShortName(const MixerInstanceInfo& i)
{
    return i.name[0] ? i.name : shortName(i.type);
}

/* A Y8960 block without voices sits beside the machine's own PCM and key
** click, so its narrow title keeps the chip's name; so does a block named
** like another chip present, which leaves no room for its own name. */
static const char* shortChipName(const MixerInstanceInfo* info, int count, int i)
{
    if (info[i].type == MIXER_CHANNEL_Y8960) {
        switch (lookType(info[i])) {
        case MIXER_CHANNEL_PCM:      return "Y8960 PCM";
        case MIXER_CHANNEL_KEYBOARD: return "Y8960 KCLK";
        }
        for (int k = 0; k < count; k++) {
            if (info[k].index >= 1 && info[k].type != MIXER_CHANNEL_Y8960 &&
                !strcmp(plainShortName(info[k]), info[i].name)) {
                return typeName(MIXER_CHANNEL_Y8960);
            }
        }
    }
    return plainShortName(info[i]);
}

static unsigned int typeColorOnLight(int type)
{
    switch (type) {
    case MIXER_CHANNEL_PSG:
    case MIXER_CHANNEL_OPNA_SSG:   return 0x1f9d5c;
    case MIXER_CHANNEL_SCC:        return 0x0f86c4;
    case MIXER_CHANNEL_MSXMUSIC:
    case MIXER_CHANNEL_OPNA_FM:    return 0xd2552b;
    case MIXER_CHANNEL_MSXAUDIO:   return 0xa8870a;
    case MIXER_CHANNEL_MOONSOUND:
    case MIXER_CHANNEL_CASSETTE:   return 0xc47a10;
    case MIXER_CHANNEL_YAMAHA_SFG: return 0x3f68c8;
    case MIXER_CHANNEL_PCM:        return 0x14958a;
    case MIXER_CHANNEL_MIDI:       return 0xa348c8;
    }
    return 0x6b7480;
}

unsigned int chipColor(const MixerInstanceInfo& i, bool dark)
{
    return dark ? typeColor(lookType(i)) : typeColorOnLight(lookType(i));
}

const char* engineName(int type)
{
    return engineNameOf(type, type == MIXER_CHANNEL_MSXMUSIC ? ym2413BackendActiveGet() : y8950BackendActiveGet());
}

const char* engineNameOf(int type, int engine)
{
    if (type == MIXER_CHANNEL_MSXMUSIC) {
        switch (engine) {
        case PROP_YM2413_BACKEND_OPENMSX:   return "openMSX";
        case PROP_YM2413_BACKEND_OPENMSX_2: return "original blueMSX";
        case PROP_YM2413_BACKEND_EMU2413:   return "emu2413";
        case PROP_YM2413_BACKEND_NUKED:     return "Nuked OPLL";
        }
    }
    if (type == MIXER_CHANNEL_MSXAUDIO) {
        switch (engine) {
        case PROP_Y8950_BACKEND_FMOPL:   return "original blueMSX";
        case PROP_Y8950_BACKEND_EMU8950: return "emu8950";
        case PROP_Y8950_BACKEND_OPENMSX: return "openMSX";
        }
    }
    return "";
}

const char* opllPatchName(int patch)
{
    static const char* const names[16] = {
        "User", "Violin", "Guitar", "Piano", "Flute", "Clarinet", "Oboe", "Trumpet", "Organ", "Horn", "Synth",
        "Harpsichord", "Vibraphone", "Synth bass", "Acoustic bass", "Electric guitar"
    };
    return names[patch & 15];
}

static int voiceClass(const char* n)
{
    if (!strcmp(n, "BD") || !strcmp(n, "HH") || !strcmp(n, "SD") || !strcmp(n, "TOM") || !strcmp(n, "CYM")) {
        return CLASS_RHYTHM;
    }
    if (n[0] == 'W' && n[1] >= '0' && n[1] <= '9') {
        return CLASS_WAVE;
    }
    if (!strcmp(n, "ADPCM")) {
        return CLASS_ADPCM;
    }
    return CLASS_MAIN;
}

/* The chip's own grouping where it gives one, else one read from the name. */
int voiceClassOf(const MixerVoiceInfo& v)
{
    switch (v.group) {
    case MIXER_VOICE_RHYTHM: return CLASS_RHYTHM;
    case MIXER_VOICE_WAVE:   return CLASS_WAVE;
    case MIXER_VOICE_ADPCM:  return CLASS_ADPCM;
    case -1:                 return voiceClass(v.name);
    }
    return CLASS_MAIN;
}

const char* className(int type, int cls)
{
    switch (cls) {
    case CLASS_RHYTHM: return "RHYTHM";
    case CLASS_WAVE:   return "WAVE";
    case CLASS_ADPCM:  return "ADPCM";
    }
    switch (type) {
    case MIXER_CHANNEL_PSG:      return "TONE";
    case MIXER_CHANNEL_OPNA_SSG: return "TONE";
    case MIXER_CHANNEL_SCC:      return "WAVETABLE";
    }
    return "FM";
}

unsigned int classColor(int type, int cls, bool dark)
{
    switch (cls) {
    case CLASS_RHYTHM: return dark ? 0xff6fb5 : 0xc0307a;
    case CLASS_WAVE:   return dark ? 0xa990ff : 0x6a4fd0;
    case CLASS_ADPCM:  return dark ? 0x3fd8c8 : 0x117f75;
    }
    return dark ? typeColor(type) : typeColorOnLight(type);
}

/* The music chips in type order, then PCM and the machine's own noises. */
static int typeRank(int type)
{
    switch (type) {
    case MIXER_CHANNEL_PCM:      return MIXER_CHANNEL_TYPE_COUNT;
    case MIXER_CHANNEL_KEYBOARD: return MIXER_CHANNEL_TYPE_COUNT + 1;
    case MIXER_CHANNEL_IO:       return MIXER_CHANNEL_TYPE_COUNT + 2;
    case MIXER_CHANNEL_CASSETTE: return MIXER_CHANNEL_TYPE_COUNT + 3;
    default:                     return type;
    }
}

/* A Y8960 block that stands in for PCM or key click goes with those; its music blocks stay together. */
static int chipRank(const MixerInstanceInfo& i)
{
    int r = typeRank(lookType(i));
    return r >= MIXER_CHANNEL_TYPE_COUNT ? r : typeRank(i.type);
}

bool instanceBefore(const MixerInstanceInfo& a, const MixerInstanceInfo& b)
{
    int ra = chipRank(a);
    int rb = chipRank(b);

    if (ra != rb)           return ra < rb;
    if (a.type != b.type)   return a.type < b.type;
    if (a.slot != b.slot)   return a.slot < b.slot;
    if (a.sslot != b.sslot) return a.sslot < b.sslot;
    return a.index < b.index;
}

/* The slot only tells chips of one type apart, and one named within its
** device needs it only beside another of that name. */
static bool slotShown(const MixerInstanceInfo* info, int count, int i)
{
    for (int k = 0; info[i].slot >= 0 && k < count; k++) {
        if (k != i && info[k].index >= 1 && info[k].type == info[i].type &&
            (!info[i].name[0] || !strcmp(info[k].name, info[i].name))) {
            return true;
        }
    }
    return false;
}

static void addIndex(const MixerInstanceInfo& i, char* out, size_t size)
{
    if (i.index > 1 && !i.name[0]) {
        size_t len = strlen(out);
        snprintf(out + len, size - len, " %d", i.index);
    }
}

void chipTitle(const MixerInstanceInfo* info, int count, int i, char* out, size_t size)
{
    char kind[48];

    snprintf(kind, sizeof(kind), info[i].name[0] ? "%s %s" : "%s", typeName(info[i].type), info[i].name);
    if (slotShown(info, count, i)) {
        snprintf(out, size, "%s (Slot %d-%d)", kind, info[i].slot, info[i].sslot);
    }
    else {
        snprintf(out, size, "%s", kind);
    }
    addIndex(info[i], out, size);
}

void chipShortTitle(const MixerInstanceInfo* info, int count, int i, char* out, size_t size)
{
    snprintf(out, size, "%s", shortChipName(info, count, i));
    if (slotShown(info, count, i)) {
        size_t len = strlen(out);
        snprintf(out + len, size - len, " %d-%d", info[i].slot, info[i].sslot);
    }
    addIndex(info[i], out, size);
}

}
