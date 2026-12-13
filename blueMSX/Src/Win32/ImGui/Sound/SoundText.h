/*****************************************************************************
**
** Text of the sound windows.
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
#ifndef SOUND_TEXT_H
#define SOUND_TEXT_H

#include "imgui.h"

namespace sound {

/* The text of the Audio Viewer and the Detailed Mixer: titles, names of channels, what is said about them, scales. px at
** 96 DPI and a zoom of 100 %; a line of each is a whole number of screen px high there and at 200 %. */
constexpr float TEXT_HEADING = 13.5f, TEXT_NAME = 12, TEXT_SMALL = 11.25f, TEXT_MARK = 10.5f;
/* What else the two have alike, in the same px: the window's top row, the gap between panels and round them, and a chip's
** heading with a square of its colour HEADING_PAD from the left and its title HEADING_TITLE further. */
constexpr float TOP_ROW_HEIGHT = 46, TOP_ROW_PAD = 9, PANEL_GAP = 8, PANEL_CORNER = 7;
constexpr float HEADING_HEIGHT = 25, HEADING_PAD = 8, HEADING_MARK = 8, HEADING_TITLE = 13;

/* em: px at 96 DPI and a zoom of 100 %. Widths are screen px. */
float labelWidth(float em, const char* s);
/* From x on, with its capitals centred on cy. Returns its width. */
float drawLabel(ImDrawList* dl, float x, float cy, float em, ImU32 colour, const char* s);
/* Where drawLabel puts the foot of its capitals, so that labels of other sizes can stand on it. */
float labelBaseline(float cy, float em);
/* From x on, the foot of its capitals at base. Returns its width. */
float drawLabelOn(ImDrawList* dl, float x, float base, float em, ImU32 colour, const char* s);

}

#endif
