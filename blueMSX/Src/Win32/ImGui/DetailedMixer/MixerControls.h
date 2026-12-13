/*****************************************************************************
**
** Faders, knobs, buttons and text of the Detailed Mixer.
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
#ifndef MIXER_CONTROLS_H
#define MIXER_CONTROLS_H

#include <stddef.h>
#include "imgui.h"
#include "Sound/SoundColours.h"

namespace sound {

/* What the controls draw with. Positions are screen px; text sizes px at 96 DPI. */
struct Pen {
    ImDrawList*  dl;
    SoundColours c;
    bool         dark;
    float        scale;     /* screen px per px of the sizes given */

    float px(float v) const { return v * scale; }
    float width(float size, const char* s) const;
    /* With its capitals centred on cy; returns its width. */
    float text(float x, float cy, float size, ImU32 colour, const char* s) const;
    void  centred(float cx, float cy, float size, ImU32 colour, const char* s) const;
};

/* Shrinks a text of a size to fit room, down to three quarters, then cuts it with an ellipsis. Returns the
** size to draw it at. */
float fitText(const Pen& k, char* buf, size_t size, float em, float room);

/* The engine's curve: 100 is unity and each step a third of a dB, with the bottom pulled to silence. */
float volumeGain(int volume);
int   volumeForDb(float db);

/* True when clicked. dim: on, but overridden by something else. */
bool pushButton(const Pen& k, const char* id, const char* label, ImVec2 p, ImVec2 size, float em,
                bool on, unsigned int onFill, unsigned int onText, bool enabled = true, bool dim = false);

/* A fader over 0 to 100 from a to b, upwards with its track or to the right over what is drawn there. A double
** click sets reset. note: a line under the value in its tooltip, or that alone when not enabled. True when the value changed. */
bool fader(const Pen& k, const char* id, ImVec2 a, ImVec2 b, bool horizontal, float thumb, int* value, bool enabled,
           int reset = 100, const char* note = NULL);

/* A pan knob over 0 to 100, 50 in the middle: drag sideways or up and down; a double click
** centres it. True when it was turned. */
bool panKnob(const Pen& k, const char* id, ImVec2 c, float r, int* pan, ImU32 mark);

}

#endif
