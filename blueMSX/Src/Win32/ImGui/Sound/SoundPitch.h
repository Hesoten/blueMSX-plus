/*****************************************************************************
**
** The pitch a sound channel is set to, for the tool windows.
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
#ifndef SOUND_PITCH_H
#define SOUND_PITCH_H

#include <stddef.h>
extern "C" {
#include "SoundState.h"
}

namespace sound {

/* Above this a tone is taken as inaudible. */
const float AUDIBLE_HZ = 16000.0f;

/* Frequencies in Hz, 0 when the registers give none. */
float psgToneHz(const SoundPsgState& s, int channel);
/* How often the noise generator moves on, also with no channel using it. */
float psgNoiseHz(const SoundPsgState& s);
/* How often the envelope runs from end to end in a second. */
float psgSweepHz(const SoundPsgState& s);
/* How often an envelope that repeats does so; 0 for one that ends. */
float psgEnvelopeHz(const SoundPsgState& s);
/* A wave of several parts that are nearly the same sounds that much higher. parts: how many it had at the last call, 0 at
** first; kept so that a wave rewritten a little does not jump between two octaves. */
float sccToneHz(const SoundSccState& s, int channel, int& parts);

/* What is heard as a channel's note, for operators at multiples of a base tone, given as twice their factor:
** the highest tone that both are multiples of, or the carrier's while the modulator is too weak to matter. */
float fmToneHz(float baseHz, int modulator, int carrier, bool weak);
/* An OPLL channel's tone at a factor of 1, and twice the factor of a MULT setting. */
float opllBaseHz(const SoundOpllState& s, int channel);
int   oplMultiple(int multi);

/* Fractional MIDI note number, 69 for 440 Hz. */
float noteOfHz(float hz);
/* "C#4"; hz 0: "--". */
void  noteName(float hz, char* out, size_t size);
/* "440.4 Hz", from 10000 Hz on "12.3 kHz". */
void  frequencyText(float hz, char* out, size_t size);

}

#endif
