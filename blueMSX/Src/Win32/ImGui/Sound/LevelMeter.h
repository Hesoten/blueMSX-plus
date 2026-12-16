/*****************************************************************************
**
** A level meter of small lamps.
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
#ifndef LEVEL_METER_H
#define LEVEL_METER_H

#include "imgui.h"

namespace sound {

const int          METER_SEGMENTS = 18;
const unsigned int METER_MASTER   = 0x59b7ff;   /* the colour of the whole output */

/* From a to b: upwards, or to the right when horizontal. gap: between two lamps, unit: 1 px at 96 DPI.
** hex: 0xRRGGBB, the lamps run from a little cooler to a little warmer than it. dark: on a dark window. */
void drawLevelMeter(ImDrawList* dl, ImVec2 a, ImVec2 b, bool horizontal, float gap, float unit,
                    unsigned int hex, int percent, bool dark = true);

}

#endif
