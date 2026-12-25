/*****************************************************************************
**
** Conversions of the emulation speed setting.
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
#include "Emulator.h"
#include <math.h>

/* emulation.speed is a log scale: 0 is 10%, 50 is 100% (3.579 MHz) and 100 is 1000%. */
int emulatorLogFrequencyToHz(int logFrequency) {
    if (logFrequency < 0)   logFrequency = 0;
    if (logFrequency > 100) logFrequency = 100;
    return (int)(3579545 * pow(2.0, (logFrequency - 50) / 15.0515));
}

/* Percent of the stock clock, clamped to the 10 to 1000 the property accepts. */
int emulatorPercentToLogFrequency(int percent) {
    if (percent < 10)   percent = 10;
    if (percent > 1000) percent = 1000;
    return (int)(50.0 + 15.0515 * log((double)percent / 100.0) / log(2.0) + 0.5);
}
