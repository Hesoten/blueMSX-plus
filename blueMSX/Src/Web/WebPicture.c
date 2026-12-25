/*****************************************************************************
**
** The MSX picture as RGBA for the page.
** Copyright (C) 2026 Hesoten
** See https://github.com/Hesoten/blueMSX-plus for change history.
**
** Redistribution and use in source and binary forms, with or without
** modification, are permitted provided that the following conditions are met:
**
** 1. Redistributions of source code must retain the above copyright notice,
**    this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above copyright notice,
**    this list of conditions and the following disclaimer in the documentation
**    and/or other materials provided with the distribution.
**
** 3. Neither the name of the copyright holder nor the names of its
**    contributors may be used to endorse or promote products derived from
**    this software without specific prior written permission.
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
** AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
** IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
** ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
** LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
** CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
** SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
** INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
** CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
** ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
** POSSIBILITY OF SUCH DAMAGE.
**
******************************************************************************
*/
#include <stdlib.h>
#include <string.h>
#include <emscripten.h>
#include "MsxTypes.h"
#include "FrameBuffer.h"
#include "Properties.h"
#include "VDP.h"
#include "VideoManager.h"
#include "Web.h"

static UInt32* picture;
static int     pictureWidth;
static int     pictureHeight;
static int     pictureKind;
static UInt32  frameSeq;
static UInt32  shownSeq;
static UInt32  rgba[0x8000];        /* by color of the frame buffer (RGB555) */

void webFrameDone(void) { frameSeq++; }

/* Returns a number that changes with every frame of the MSX. */
EMSCRIPTEN_KEEPALIVE UInt32 webFrameSeq(void) { return frameSeq; }
EMSCRIPTEN_KEEPALIVE int webFrameWidth(void)  { return pictureWidth; }
EMSCRIPTEN_KEEPALIVE int webFrameHeight(void) { return pictureHeight; }

/* Returns flags for the picture from webFrame: 1 double width, 2 interlaced, 4 50 Hz. */
EMSCRIPTEN_KEEPALIVE int webFrameKind(void) { return pictureKind; }

/* The lines of the picture before conversion. Only changed lines are converted. */
static struct { UInt16 dots[FB_MAX_LINE_WIDTH]; int doubleWidth; } drawn[FB_MAX_LINES];
static int drawnWidth, drawnHeight, drawnKind, same;

static void createPicture(void)
{
    int i;

    picture = malloc(FB_MAX_LINE_WIDTH * FB_MAX_LINES * sizeof(UInt32));
    for (i = 0; i < 0x8000; i++) {
        UInt32 r = i >> 10 & 31, g = i >> 5 & 31, b = i & 31;
        rgba[i] = 0xff000000u | (b << 3 | b >> 2) << 16 | (g << 3 | g >> 2) << 8 | (r << 3 | r >> 2);
    }
}

/* Returns the newest picture as RGBA, or NULL when it is the same as the last two. */
EMSCRIPTEN_KEEPALIVE UInt32* webFrame(void)
{
    FrameBuffer* fb;
    int rate = videoManagerGetActiveAspectRate();
    int wide = 0;
    int down = 0;
    int all, changed;
    int x, y;

    if (shownSeq == frameSeq) {
        return NULL;
    }
    fb = frameBufferGetLastCompletedOf(frameBufferGetActive());
    if (fb == NULL || fb->lines == 0) {
        return NULL;
    }
    shownSeq = frameSeq;
    pictureKind = fb->interlace != INTERLACE_NONE || fb->interlaceRaster ? 2 : 0;
    if (fb->interlace != INTERLACE_NONE) {
        if (propGetGlobalProperties()->video.deInterlace) {
            fb = frameBufferDeinterlace(fb);
        }
        else {
            down = fb->interlace == INTERLACE_ODD;
        }
    }
    if (picture == NULL) {
        createPicture();
    }
    for (y = 0; y < fb->lines; y++) wide |= fb->line[y].doubleWidth != 0;
    if ((rate != 0 ? rate : vdpGetRefreshRate()) == 50) pictureKind |= 4;
    pictureKind  |= wide;
    pictureWidth  = fb->maxWidth << wide;
    pictureHeight = fb->lines;

    all = drawnWidth != pictureWidth || drawnHeight != pictureHeight || drawnKind != pictureKind;
    drawnWidth  = pictureWidth;
    drawnHeight = pictureHeight;
    drawnKind   = pictureKind;
    changed     = all;
    for (y = 0; y < pictureHeight; y++) {
        const LineBuffer* line = &fb->line[y >= down ? y - down : 0];
        UInt32* out = picture + y * pictureWidth;
        int half = wide && !line->doubleWidth;
        int dots = half ? fb->maxWidth : pictureWidth;
        int shift = half ? 0 : line->doubleWidth - wide;
        int size = (dots << shift) * sizeof(UInt16);

        if (!all && drawn[y].doubleWidth == line->doubleWidth && memcmp(drawn[y].dots, line->buffer, size) == 0) {
            continue;
        }
        changed = 1;
        drawn[y].doubleWidth = line->doubleWidth;
        memcpy(drawn[y].dots, line->buffer, size);
        if (half) {
            for (x = 0; x < dots; x++) {
                out[2 * x] = out[2 * x + 1] = rgba[line->buffer[x] & 0x7fff];
            }
        }
        else {
            for (x = 0; x < dots; x++) {
                out[x] = rgba[line->buffer[x << shift] & 0x7fff];
            }
        }
    }
    /* A picture is sent twice, because the page can blend it with the picture before. */
    same = changed ? 0 : same + 1;
    return same < 2 ? picture : NULL;
}

/* Makes the next webFrame return a picture even if it has not changed. */
EMSCRIPTEN_KEEPALIVE void webFrameAgain(void) { drawnWidth = 0; }
