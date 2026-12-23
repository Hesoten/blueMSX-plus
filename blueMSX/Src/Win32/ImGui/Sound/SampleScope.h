/*****************************************************************************
**
** Draws sound samples as an oscilloscope does.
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
#ifndef SAMPLE_SCOPE_H
#define SAMPLE_SCOPE_H

#include "imgui.h"

namespace sound {

/* Takes out the mean. Returns the largest distance from it. */
float centreSamples(float* s, int count);

/* Where in the first search samples of a steady wave to start drawing, so that it stands still: the rise
** through zero after the deepest dip. Two periods of the lowest sound should fit in search. */
float scopeStart(const float* s, int search);

/* Takes out the points of a line left to right that lie within tolerance of the line without them. Returns how many
** are left. */
int   thinLine(ImVec2* at, int count, float tolerance = 0.15f);

/* window samples from start on as a line from a to b, their left and right ends; 1 is half high above. */
void  drawSamples(ImDrawList* dl, ImVec2 a, ImVec2 b, float half, const float* s, float start, int window,
                  float gain, ImU32 colour, float thickness);

/* ---- 20 ms of a chip, a voice or the whole output ---- */

const int SCOPE_WINDOW = 882;                           /* frames across */
const int SCOPE_HALF   = SCOPE_WINDOW + SCOPE_WINDOW / 2;   /* to each side of now, to find where to start */

/* Power of an amplitude that gives its height; 1 is linear, less lifts quiet sounds. */
const float LEVEL_CURVE = 0.5f;
/* The height of an amplitude 0 to 1. Keeps the order of loudness, and full volume full. */
float scopeHeight(float amplitude);

/* SCOPE_WINDOW samples from start on from a to b, half high for 1 after gain. */
void  drawScopeFrom(ImDrawList* dl, ImVec2 a, ImVec2 b, float half, const float* s, float start, float gain, ImU32 colour, float thickness);

/* s NULL: silence. Draws SCOPE_WINDOW of the 2 * SCOPE_HALF samples from a to b, which are centred on the way. full: what fills the
** height. A straight line of the colour resting while silent. */
void  drawScope(ImDrawList* dl, ImVec2 a, ImVec2 b, float* s, float full, ImU32 colour, ImU32 resting, float thickness);

}

#endif
