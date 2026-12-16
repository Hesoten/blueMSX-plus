/*****************************************************************************
**
** The spectrum of the whole output.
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
#ifndef SPECTRUM_H
#define SPECTRUM_H

#include "ChannelTile.h"

namespace sound {

const int SPECTRUM_BARS = 48;

struct SpectrumMemory {
    int   bars = 0;
    float level[SPECTRUM_BARS] = {}, peak[SPECTRUM_BARS] = {}, hold[SPECTRUM_BARS] = {};
    double at = -1;     /* feedSeconds when they last followed the sound; -1: take the present at once */
};

/* Of the sound heard now. */
void drawSpectrum(const PanelContext& k, const Box& box, SpectrumMemory& m);

}

#endif
