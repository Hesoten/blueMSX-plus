/*****************************************************************************
**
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
/* Pitch-preserving time stretch (WSOLA) of a mono float stream. */
#ifndef TIME_STRETCH_H
#define TIME_STRETCH_H

typedef struct TimeStretch TimeStretch;

TimeStretch* timeStretchCreate(void);
void         timeStretchDestroy(TimeStretch* ts);

#define TIME_STRETCH_HISTORY 1024

/* Drop everything buffered; the next process call continues from the last
** historyCount (at most TIME_STRETCH_HISTORY) samples, silence before them. */
void timeStretchReset(TimeStretch* ts, const float* history, int historyCount);

/* Take inCount samples and give outCount; speed is input per output sample. */
void timeStretchProcess(TimeStretch* ts, const float* in, int inCount,
                        float* out, int outCount, double speed);

#endif /* TIME_STRETCH_H */
