/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/VideoChips/Common.h,v $
**
** $Revision: 1.57 $
**
** $Date: 2009-04-08 02:52:32 $
**
** More info: http://www.bluemsx.com
**
** Copyright (C) 2003-2006 Daniel Vik
**
** Modified 2026 by Hesoten for blueMSX+ fork.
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

#ifndef BORDER_WIDTH
#define BORDER_WIDTH   8
#endif

#define DISPLAY_WIDTH  256
#define SCREEN_WIDTH   (2 * BORDER_WIDTH + DISPLAY_WIDTH)
#define SCREEN_HEIGHT  240


#define UPDATE_TABLE_4() if ((++scroll & 0x1f) == 0) charTable += jump[page ^= 1];
#define UPDATE_TABLE_5() if ((++scroll & 0x7f) == 0) charTable += jump[page ^= 1];
#define UPDATE_TABLE_6() if ((++scroll & 0xff) == 0) charTable += jump[page ^= 1];
#define UPDATE_TABLE_7() if ((++scroll & 0xff) == 0) charTable += jump[page ^= 1] * pairStep;
#define UPDATE_TABLE_8() if ((++scroll & 0xff) == 0) charTable += jump[page ^= 1] * pairStep;
#define UPDATE_TABLE_10() if ((++scroll & 0xff) == 0) charTable += jump[page ^= 1] * pairStep;
#define UPDATE_TABLE_12() if ((++scroll & 0xff) == 0) charTable += jump[page ^= 1] * pairStep;


#ifdef MAX_VIDEO_WIDTH_320

static UInt32 ca;
static UInt32 cb;
static UInt32 cr;

#define CM1 ((COLMASK_R << COLSHIFT_R) | (COLMASK_B << COLSHIFT_B))
#define CM2 (COLMASK_G << COLSHIFT_G)

#define MIX_COLOR(a, b) ( ca = a, cb = b,   \
    (Pixel)(((((ca & CM1) + (cb & CM1)) / 2) & CM1) | ((((ca & CM2) + (cb & CM2)) / 2) & CM2)))

#endif


static int jumpTable[] =  { -128, -128, -0x8080, 0x7f80 };
static int jumpTable4[] = {  -32, -32,  -0x8020, 0x7fe0 };

static void RefreshLineReset(VDP* vdp)
{
    VdpRender* r = &vdp->render;

    r->blank.linePtr     = NULL;
    r->line0.linePtr     = NULL;
    r->line0Plus.linePtr = NULL;
    r->line0Mix.linePtr  = NULL;
    r->tx80.linePtr      = NULL;
    r->line1.linePtr     = NULL;
    r->line2.linePtr     = NULL;
    r->line3.linePtr     = NULL;
    r->line4.linePtr     = NULL;
    r->line5.linePtr     = NULL;
    r->line6.linePtr     = NULL;
    r->line7.linePtr     = NULL;
    r->line8.linePtr     = NULL;
    r->line10.linePtr    = NULL;
    r->line12.linePtr    = NULL;
    r->linePtrStart      = NULL;
    r->linePtrStartLine  = -1;
    r->displayOrigin     = NULL;
    r->displayDotStep    = 1;
}

Pixel *RefreshBorder(VDP* vdp, int Y, Pixel bgColor, int line512, int borderExtra)
{
    FrameBuffer* frameBuffer = vdpDrawFrame(vdp);
    int lineSize = line512 ? 2 : 1;
    Pixel *linePtr;
    int offset;

    if (frameBuffer == NULL) {
        return NULL;
    }

    vdp->render.linePtrStartLine = Y;
    Y -= vdp->displayOffest;

    /* The light guns follow the machine VDP's raster. */
    if (!vdp->secondary) {
        frameBufferSetScanline(Y);
    }

    linePtr = frameBufferGetLine(frameBuffer, Y);

    if (frameBufferGetDoubleWidth(frameBuffer, Y) && !line512) {
        for(offset = 256 + 16; offset < 512 + 16; offset++) {
            linePtr[offset] = 0;
        }
    }

    frameBufferSetDoubleWidth(frameBuffer, Y, line512);
    frameBuffer->line[Y].hAdjust = vdp->HAdjust + borderExtra;

    for (offset = lineSize * (BORDER_WIDTH + vdp->HAdjust + borderExtra) - 1; offset >= 0; offset--) {
        *linePtr++ = bgColor;
    }

    vdp->render.displayOrigin  = linePtr;
    vdp->render.displayDotStep = lineSize;
    vdp->render.sprFirstDot    = 0;
    vdp->render.sprEndDot      = 0;
    vdp->render.sprShift       = 0;

    return vdp->render.linePtrStart = linePtr;
}

Pixel *RefreshBorder6(VDP* vdp, int Y, Pixel bgColor1, Pixel bgColor2, int line512, int borderExtra)
{
    FrameBuffer* frameBuffer = vdpDrawFrame(vdp);
    int lineSize = line512 ? 2 : 1;
    Pixel *linePtr;
    int offset;

    if (frameBuffer == NULL) {
        return NULL;
    }

    vdp->render.linePtrStartLine = Y;
    Y -= vdp->displayOffest;

    /* The light guns follow the machine VDP's raster. */
    if (!vdp->secondary) {
        frameBufferSetScanline(Y);
    }

    linePtr = frameBufferGetLine(frameBuffer, Y);

    if (frameBufferGetDoubleWidth(frameBuffer, Y) && !line512) {
        for(offset = 256 + 16; offset < 512 + 16; offset++) {
            linePtr[offset] = 0;
        }
    }

    frameBufferSetDoubleWidth(frameBuffer, Y, line512);
    frameBuffer->line[Y].hAdjust = vdp->HAdjust + borderExtra;

    for (offset = lineSize * (BORDER_WIDTH + vdp->HAdjust + borderExtra) - 1; offset >= 0; offset -= 2) {
        *linePtr++ = bgColor1;
        *linePtr++ = bgColor2;
    }

    vdp->render.displayOrigin  = linePtr;
    vdp->render.displayDotStep = lineSize;
    /* No sprite dots until a renderer draws them from dot 0 with the screen on;
    ** a screen still off at the line end skips the set overlay as a whole. */
    vdp->render.sprFirstDot    = 0;
    vdp->render.sprEndDot      = 0;
    vdp->render.sprShift       = 0;

    return vdp->render.linePtrStart = linePtr;
}

static void RefreshRightBorder(VDP* vdp, int Y, Pixel bgColor, int line512, int borderExtra) {
    FrameBuffer* frameBuffer = vdpDrawFrame(vdp);
    int lineSize = line512 ? 2 : 1;
    Pixel *linePtr;
    int offset;

    if (frameBuffer == NULL) {
        return;
    }

    Y -= vdp->displayOffest;

    if (!displayEnable) {
        return;
    }
    
    linePtr = frameBufferGetLine(frameBuffer, Y);

    for(offset = lineSize * (BORDER_WIDTH - vdp->HAdjust + borderExtra); offset > 0; offset--) {
        linePtr[lineSize * SCREEN_WIDTH - offset] = bgColor;
    }
}

static void RefreshRightBorder6(VDP* vdp, int Y, Pixel bgColor1, Pixel bgColor2) {
    FrameBuffer* frameBuffer = vdpDrawFrame(vdp);
    Pixel *linePtr;
    int offset;

    if (frameBuffer == NULL) {
        return;
    }

    Y -= vdp->displayOffest;

    if (!displayEnable) {
        return;
    }
    
    linePtr = frameBufferGetLine(frameBuffer, Y);

    for(offset = 2 * (BORDER_WIDTH - vdp->HAdjust); offset > 0; offset-= 2) {
        linePtr[2 * SCREEN_WIDTH - offset] = bgColor1;
        linePtr[2 * SCREEN_WIDTH - offset + 1] = bgColor2;
    }
}

static void RefreshLineBlank(VDP* vdp, int Y, int X, int X2)
{
    VdpLineState* st = &vdp->render.blank;
    Pixel* linePtrBlank = st->linePtr;
    Pixel bgColor = vdp->palette[0];
    int rightBorder;

    if (X == -1) {
        X++;
        linePtrBlank = RefreshBorder(vdp, Y, bgColor, 0, 0);
    }

    if (linePtrBlank == NULL) {
        goto done;
    }

    rightBorder = X2 == 33;
    if (rightBorder) {
        X2--;
    }

    while (X < X2) {
        linePtrBlank[0] = bgColor;
        linePtrBlank[1] = bgColor;
        linePtrBlank[2] = bgColor;
        linePtrBlank[3] = bgColor;
        linePtrBlank[4] = bgColor;
        linePtrBlank[5] = bgColor;
        linePtrBlank[6] = bgColor;
        linePtrBlank[7] = bgColor;
        linePtrBlank += 8; 
        X++;
    }

    if (rightBorder) {
        RefreshRightBorder(vdp, Y, bgColor, 0, 0);
    }
done:
    st->linePtr = linePtrBlank;
}

static void RefreshLine0(VDP* vdp, int Y, int X, int X2)
{
    VdpLineState* st = &vdp->render.line0;
    Pixel* linePtr0    = st->linePtr;
    int    patternBase = st->patternBase;
    int    pattern     = st->pattern;
    int    x           = st->x;
    int    y           = st->y;
    int    shift       = st->shift;

    int    hScroll     = st->hScroll;

    int    rightBorder;

    if (X == -1) {
        int i;

        X++;
        linePtr0 = RefreshBorder(vdp, Y, vdp->palette[vdp->BGColor], 0, vdp->hAdjustSc0);
  
        hScroll    = vdpHScroll(vdp) % 6;

        y = Y - vdp->firstLine + vdpVScroll(vdp) - vdp->scr0splitLine;
        x = 0;
        patternBase = vdp->chrGenBase & ((-1 << 11) | (y & 7));
        shift = 0;

        for (i = 0; i < hScroll; i++) {
            *linePtr0++ = vdp->palette[vdp->BGColor];
        }
    }

    if (linePtr0 == NULL) {
        goto done;
    }

    rightBorder = X2 == 33;
    if (rightBorder) {
        X2--;
    }

    if (!vdp->screenOn || !vdp->drawArea) {
        Pixel bgColor = vdp->palette[vdp->BGColor];
        while (X < X2) {
            linePtr0[0] = bgColor;
            linePtr0[1] = bgColor;
            linePtr0[2] = bgColor;
            linePtr0[3] = bgColor;
            linePtr0[4] = bgColor;
            linePtr0[5] = bgColor;
            linePtr0[6] = bgColor;
            linePtr0[7] = bgColor;
            linePtr0 += 8; 
            X++;
        }
    }
    else {
        Pixel color[2];
        
        color[0] = vdp->palette[vdp->BGColor];
        color[1] = vdp->palette[vdp->FGColor];

        while (X < X2) {
            if (X == 0 || X == 31) {
                if (X == 31) linePtr0 -= hScroll;
                linePtr0[0] = color[0];
                linePtr0[1] = color[0];
                linePtr0[2] = color[0];
                linePtr0[3] = color[0];
                linePtr0[4] = color[0];
                linePtr0[5] = color[0];
                linePtr0[6] = color[0];
                linePtr0[7] = color[0];
                linePtr0 += 8; 
                X++;
            }
            else {
                int j;
                for (j = 0; j < 4; j++) {
                    if (shift <= 2) { 
                        int charIdx = 0xc00 + 40 * (y / 8) + x++;
                        UInt8* charTable = vdp->vramDisp + (vdp->chrTabBase & ((-1 << 12) | charIdx));
                        pattern = vdp->vramDisp[patternBase | ((int)*charTable * 8)];
                        shift = 8; 
                    }

                    linePtr0[0] = color[(pattern >> --shift) & 1];
                    linePtr0[1] = color[(pattern >> --shift) & 1];
                    linePtr0 += 2; 
                }
                X++;
            }
        }
    }
    if (rightBorder) {
        RefreshRightBorder(vdp, Y, vdp->palette[vdp->BGColor], 0, -vdp->hAdjustSc0);
    }
done:
    st->linePtr     = linePtr0;
    st->patternBase = patternBase;
    st->pattern     = pattern;
    st->x           = x;
    st->y           = y;
    st->shift       = shift;
    st->hScroll     = hScroll;
}


static void RefreshLine0Plus(VDP* vdp, int Y, int X, int X2)
{
    VdpLineState* st = &vdp->render.line0Plus;
    Pixel* linePtr0p   = st->linePtr;
    int    patternBase = st->patternBase;
    int    pattern     = st->pattern;
    int    x           = st->x;
    int    y           = st->y;
    int    shift       = st->shift;

    int    hScroll     = st->hScroll;

    int    rightBorder;

    if (X == -1) {
        int i;

        X++;
        linePtr0p = RefreshBorder(vdp, Y, vdp->palette[vdp->BGColor], 0, vdp->hAdjustSc0);

        hScroll    = vdpHScroll(vdp) % 6;

        y = Y - vdp->firstLine + vdpVScroll(vdp) - vdp->scr0splitLine;
        x = 0;
        patternBase =  (-1 << 13) | ((y & 0xc0) << 5) | (y & 7);
        shift = 0;

        for (i = 0; i < hScroll; i++) {
            *linePtr0p++ = vdp->palette[vdp->BGColor];
        }
    }

    if (linePtr0p == NULL) {
        goto done;
    }

    rightBorder = X2 == 33;
    if (rightBorder) {
        X2--;
    }

    if (!vdp->screenOn || !vdp->drawArea) {
        Pixel bgColor = vdp->palette[vdp->BGColor];
        while (X < X2) {
            linePtr0p[0] = bgColor;
            linePtr0p[1] = bgColor;
            linePtr0p[2] = bgColor;
            linePtr0p[3] = bgColor;
            linePtr0p[4] = bgColor;
            linePtr0p[5] = bgColor;
            linePtr0p[6] = bgColor;
            linePtr0p[7] = bgColor;
            linePtr0p += 8; 
            X++;
        }
    }
    else {
        Pixel color[2];
        
        color[0] = vdp->palette[vdp->BGColor];
        color[1] = vdp->palette[vdp->FGColor];

        while (X < X2) {
            if (X == 0 || X == 31) {
                if (X == 31) linePtr0p -= hScroll;
                linePtr0p[0] = color[0];
                linePtr0p[1] = color[0];
                linePtr0p[2] = color[0];
                linePtr0p[3] = color[0];
                linePtr0p[4] = color[0];
                linePtr0p[5] = color[0];
                linePtr0p[6] = color[0];
                linePtr0p[7] = color[0];
                linePtr0p += 8; 
                X++;
            }
            else {
                int j;
                for (j = 0; j < 4; j++) {
                    if (shift <= 2) { 
                        int charIdx = 0xc00 + 40 * (y / 8) + x++;
                        UInt8* charTable = vdp->vramDisp + (vdp->chrTabBase & ((-1 << 12) | charIdx));
                        pattern = vdp->vramDisp[vdp->chrGenBase & (patternBase | ((int)*charTable * 8))];
                        shift = 8; 
                    }

                    linePtr0p[0] = color[(pattern >> --shift) & 1];
                    linePtr0p[1] = color[(pattern >> --shift) & 1];
                    linePtr0p += 2; 
                }
                X++;
            }
        }
    }
    if (rightBorder) {
        RefreshRightBorder(vdp, Y, vdp->palette[vdp->BGColor], 0, -vdp->hAdjustSc0);
    }
done:
    st->linePtr     = linePtr0p;
    st->patternBase = patternBase;
    st->pattern     = pattern;
    st->x           = x;
    st->y           = y;
    st->shift       = shift;
    st->hScroll     = hScroll;
}

static void RefreshLine0Mix(VDP* vdp, int Y, int X, int X2)
{
    VdpLineState* st = &vdp->render.line0Mix;
    Pixel* linePtr0m   = st->linePtr;
    int    patternBase = st->patternBase;
    int    pattern     = st->pattern;
    int    x           = st->x;
    int    y           = st->y;
    int    shift       = st->shift;

    int    hScroll     = st->hScroll;

    int    rightBorder;

    if (X == -1) {
        int i;

        X++;
        linePtr0m = RefreshBorder(vdp, Y, vdp->palette[vdp->BGColor], 0, vdp->hAdjustSc0);

        hScroll    = vdpHScroll(vdp) % 6;

        y = Y - vdp->firstLine + vdpVScroll(vdp) - vdp->scr0splitLine;
        x = 0;
        patternBase = vdp->chrGenBase & ((-1 << 11) | (y & 7));
        shift = 0;

        for (i = 0; i < hScroll; i++) {
            *linePtr0m++ = vdp->palette[vdp->BGColor];
        }
    }

    if (linePtr0m == NULL) {
        goto done;
    }

    rightBorder = X2 == 33;
    if (rightBorder) {
        X2--;
    }

    if (!vdp->screenOn || !vdp->drawArea) {
        Pixel bgColor = vdp->palette[vdp->BGColor];
        while (X < X2) {
            linePtr0m[0] = bgColor;
            linePtr0m[1] = bgColor;
            linePtr0m[2] = bgColor;
            linePtr0m[3] = bgColor;
            linePtr0m[4] = bgColor;
            linePtr0m[5] = bgColor;
            linePtr0m[6] = bgColor;
            linePtr0m[7] = bgColor;
            linePtr0m += 8; 
            X++;
        }
    }
    else {
        Pixel bgColor = vdp->palette[vdp->BGColor];
        Pixel fgColor = vdp->palette[vdp->FGColor];

        while (X < X2) {
            if (X == 0 || X == 31) {
                if (X == 31) linePtr0m -= hScroll;
                linePtr0m[0] = bgColor;
                linePtr0m[1] = bgColor;
                linePtr0m[2] = bgColor;
                linePtr0m[3] = bgColor;
                linePtr0m[4] = bgColor;
                linePtr0m[5] = bgColor;
                linePtr0m[6] = bgColor;
                linePtr0m[7] = bgColor;
                linePtr0m += 8; 
                X++;
            }
            else {
                int j;
                for (j = 0; j < 4; j++) {
                    if (++shift >= 3) {
                        linePtr0m[0] = bgColor;
                        linePtr0m[1] = bgColor;
                        shift = 0;
                    }
                    else {
                        linePtr0m[0] = fgColor;
                        linePtr0m[1] = fgColor;
                    }
                    linePtr0m += 2; 
                }
                X++;
            }
        }
    }
    if (rightBorder) {
        RefreshRightBorder(vdp, Y, vdp->palette[vdp->BGColor], 0, -vdp->hAdjustSc0);
    }
done:
    st->linePtr     = linePtr0m;
    st->patternBase = patternBase;
    st->pattern     = pattern;
    st->x           = x;
    st->y           = y;
    st->shift       = shift;
    st->hScroll     = hScroll;
}

/* In the R#12 phase the blink colours bypass the backdrop: colour 0 is
** drawn opaque, and a foreground of 0 takes the blink background colour. */
static void tx80BlinkColors(VDP* vdp, Pixel* color)
{
    int bg = vdp->XBGColor;
    int fg = vdp->XFGColor;

    if (vdp->blinkFlag) {
        color[0] = vdp->palette[bg];
        color[1] = vdp->palette[fg];
        return;
    }
    if (fg == 0) {
        fg = bg;
    }
    color[0] = bg ? vdp->palette[bg] : vdp->palette0;
    color[1] = fg ? vdp->palette[fg] : vdp->palette0;
}

#ifdef MAX_VIDEO_WIDTH_320

static void RefreshLineTx80(VDP* vdp, int Y, int X, int X2)
{

    static int     patternBase;
    static UInt8   colPattern;
    static int     pattern;
    static int     x;
    static int     y;
    static int     shift;
    static Pixel color[2];
    int    rightBorder;

    if (X == -1) {
        X++;
        linePtr0w = RefreshBorder(vdp, Y, vdp->palette[vdp->BGColor], 0, 0);
        y = Y - vdp->firstLine + vdpVScroll(vdp) - vdp->scr0splitLine;
        x = 0;
        patternBase = vdp->chrGenBase & ((-1 << 11) | (y & 7));
        shift = 0;
    }

    if (linePtr0w == NULL) {
        return;
    }

    rightBorder = X2 == 33;
    if (rightBorder) {
        X2--;
    }

    if (!vdp->screenOn || !vdp->drawArea) {
        Pixel bgColor = vdp->palette[vdp->BGColor];
        while (X < X2) {
            int j;
            for (j = 0; j < 1; j++) {
                linePtr0w[0] = bgColor;
                linePtr0w[1] = bgColor;
                linePtr0w[2] = bgColor;
                linePtr0w[3] = bgColor;
                linePtr0w[4] = bgColor;
                linePtr0w[5] = bgColor;
                linePtr0w[6] = bgColor;
                linePtr0w[7] = bgColor;
                linePtr0w += 8; 
            }
            X++;
        }
    }
    else {
        while (X < X2) {
            if (X == 0 || X == 31) {
                Pixel bgColor = vdp->palette[vdp->BGColor];
                int j;
                for (j = 0; j < 1; j++) {
                    linePtr0w[0] = bgColor;
                    linePtr0w[1] = bgColor;
                    linePtr0w[2] = bgColor;
                    linePtr0w[3] = bgColor;
                    linePtr0w[4] = bgColor;
                    linePtr0w[5] = bgColor;
                    linePtr0w[6] = bgColor;
                    linePtr0w[7] = bgColor;
                    linePtr0w += 8; 
                }
                X++;
            }
            else {
                int j;
                for (j = 0; j < 8; j++) {
                    if (shift <= 2) { 
                        int charIdx = 80 * (y / 8) + x;
                        UInt8*  charTable   = vdp->vramDisp + (vdp->chrTabBase & ((-1 << 12) | charIdx));
                        pattern = vdp->vramDisp[patternBase | ((int)*charTable * 8)];
                        shift = 8; 

                        if ((x & 0x07) == 0) {
                            colPattern = vdp->vramDisp[vdp->colTabBase & ((-1 << 9) | (charIdx / 8))];
                        }
                        if (colPattern & 0x80) {
                            tx80BlinkColors(vdp, color);
                        }
                        else {
                            color[0] = vdp->palette[vdp->BGColor];
                            color[1] = vdp->palette[vdp->FGColor];
                        }
                        colPattern <<= 1;

                        x++;
                    }

                    linePtr0w[0] = MIX_COLOR(color[(pattern >> --shift) & 1], color[(pattern >> --shift) & 1]);
                    linePtr0w += 1; 
                }
                X++;
            }
        }
    }
    if (rightBorder) {
        RefreshRightBorder(vdp, Y, vdp->palette[vdp->BGColor], 0, 0);
    }
}

#else

static void RefreshLineTx80(VDP* vdp, int Y, int X, int X2)
{
    VdpLineState* st = &vdp->render.tx80;
    Pixel* linePtr0w   = st->linePtr;
    int    patternBase = st->patternBase;
    UInt8  colPattern  = st->colPattern;
    int    pattern     = st->pattern;
    int    x           = st->x;
    int    y           = st->y;
    int    shift       = st->shift;
    Pixel* color       = st->color;
    int    rightBorder;

    int    hScroll     = st->hScroll;

    if (X == -1) {
        int i;

        X++;
        linePtr0w = RefreshBorder(vdp, Y, vdp->palette[vdp->BGColor], 1, vdp->hAdjustSc0);
        y = Y - vdp->firstLine + vdpVScroll(vdp) - vdp->scr0splitLine;
        x = 0;
        patternBase = vdp->chrGenBase & ((-1 << 11) | (y & 7));
        shift = 0;

        hScroll    = vdpHScroll(vdp) % 6;

        for (i = 0; i < hScroll; i++) {
            *linePtr0w++ = vdp->palette[vdp->BGColor];
        }
    }

    if (linePtr0w == NULL) {
        goto done;
    }

    rightBorder = X2 == 33;
    if (rightBorder) {
        X2--;
    }

    if (!vdp->screenOn || !vdp->drawArea) {
        Pixel bgColor = vdp->palette[vdp->BGColor];
        while (X < X2) {
            int j;
            for (j = 0; j < 2; j++) {
                linePtr0w[0] = bgColor;
                linePtr0w[1] = bgColor;
                linePtr0w[2] = bgColor;
                linePtr0w[3] = bgColor;
                linePtr0w[4] = bgColor;
                linePtr0w[5] = bgColor;
                linePtr0w[6] = bgColor;
                linePtr0w[7] = bgColor;
                linePtr0w += 8; 
            }
            X++;
        }
    }
    else {
        while (X < X2) {
            if (X == 0 || X == 31) {
                Pixel bgColor = vdp->palette[vdp->BGColor];
                int j;

                if (X == 31) linePtr0w -= hScroll;

                for (j = 0; j < 2; j++) {
                    linePtr0w[0] = bgColor;
                    linePtr0w[1] = bgColor;
                    linePtr0w[2] = bgColor;
                    linePtr0w[3] = bgColor;
                    linePtr0w[4] = bgColor;
                    linePtr0w[5] = bgColor;
                    linePtr0w[6] = bgColor;
                    linePtr0w[7] = bgColor;
                    linePtr0w += 8; 
                }
                X++;
            }
            else {
                int j;
                for (j = 0; j < 8; j++) {
                    if (shift <= 2) { 
                        int charIdx = 80 * (y / 8) + x;
                        UInt8*  charTable   = vdp->vramDisp + (vdp->chrTabBase & ((-1 << 12) | charIdx));
                        pattern = vdp->vramDisp[patternBase | ((int)*charTable * 8)];
                        shift = 8; 

                        if ((x & 0x07) == 0) {
                            colPattern = vdp->vramDisp[vdp->colTabBase & ((-1 << 9) | (charIdx / 8))];
                        }
                        if (colPattern & 0x80) {
                            tx80BlinkColors(vdp, color);
                        }
                        else {
                            color[0] = vdp->palette[vdp->BGColor];
                            color[1] = vdp->palette[vdp->FGColor];
                        }
                        colPattern <<= 1;

                        x++;
                    }

                    linePtr0w[0] = color[(pattern >> --shift) & 1];
                    linePtr0w[1] = color[(pattern >> --shift) & 1];
                    linePtr0w += 2;
                }
                X++;
            }
        }
    }
    if (rightBorder) {
        RefreshRightBorder(vdp, Y, vdp->palette[vdp->BGColor], 1, -vdp->hAdjustSc0);
    }
done:
    st->linePtr     = linePtr0w;
    st->patternBase = patternBase;
    st->colPattern  = colPattern;
    st->pattern     = pattern;
    st->x           = x;
    st->y           = y;
    st->shift       = shift;
    st->hScroll     = hScroll;
}

#endif


static void RefreshLine1(VDP* vdp, int Y, int X, int X2)
{
    VdpLineState* st = &vdp->render.line1;
    Pixel* linePtr1    = st->linePtr;
    UInt8* sprLine     = st->sprLine;
    UInt8* charTable   = st->charTable;
    int    patternBase = st->patternBase;
    int    hScroll     = st->hScroll;
    int    hScroll512  = st->hScroll512;
    int*   jump        = st->jump;
    int    page        = st->page;
    int    scroll      = st->scroll;
    UInt8  charPattern;
    UInt8  colPattern;
    UInt8  col;
    Pixel color[2];
    int    y;
    int    rightBorder;

    if (X == -1) {
        X++;
        linePtr1 = RefreshBorder(vdp, Y, vdp->palette[vdp->BGColor], 0, 0);
        sprLine = getSpritesLine(vdp, Y);

        hScroll    = vdpHScroll(vdp) & 7;
        hScroll512 = 0;//vdpHScroll512(vdp);
        jump       = jumpTable4 + hScroll512 * 2;
        page       = (vdp->chrTabBase / 0x8000) & 1;
        scroll     = hScroll >> 3;

        y = Y - vdp->firstLine + vdpVScroll(vdp);
        charTable   = vdp->vramDisp + (vdp->chrTabBase & ((-1 << 10) | (32 * (y / 8)))) + scroll;
        patternBase = vdp->chrGenBase & ((-1 << 11) | (y & 7));

        if (hScroll512) {
            if (scroll & 0x20) charTable += jump[page ^= 1];
            if (vdp->chrTabBase & (1 << 15)) charTable += jump[page ^= 1] + 32;
        }

        if (vdpIsEdgeMasked(vdp->vdpRegs)) {
            Pixel bgColor = vdp->palette[vdp->BGColor];
            linePtr1[0] = bgColor;
            linePtr1[1] = bgColor;
            linePtr1[2] = bgColor;
            linePtr1[3] = bgColor;
            linePtr1[4] = bgColor;
            linePtr1[5] = bgColor;
            linePtr1[6] = bgColor;
            linePtr1[7] = bgColor;
            X++;
            sprLine += sprLine != NULL ? 8 : 0;
            linePtr1 += 8;
        }

        if (!vdp->screenOn || !vdp->drawArea) {
            Pixel bgColor = vdp->palette[vdp->BGColor];

            switch (hScroll & 7) {
            case 1: *linePtr1++ = bgColor; 
            case 2: *linePtr1++ = bgColor; 
            case 3: *linePtr1++ = bgColor; 
            case 4: *linePtr1++ = bgColor; 
            case 5: *linePtr1++ = bgColor; 
            case 6: *linePtr1++ = bgColor; 
            case 7: *linePtr1++ = bgColor;  charTable++; UPDATE_TABLE_4();
            }
        }
        else {
            if (vdpIsEdgeMasked(vdp->vdpRegs)) {
                colPattern = vdp->vramDisp[vdp->colTabBase & ((*charTable / 8) | (-1 << 6))];
                color[0] = vdp->palette[colPattern & 0x0f];
                color[1] = vdp->palette[colPattern >> 4];
                charPattern = vdp->vramDisp[patternBase | ((int)*charTable * 8)];

                switch (hScroll & 7) {
                case 1: col = *sprLine++; *linePtr1++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 6) & 1]; 
                case 2: col = *sprLine++; *linePtr1++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 5) & 1]; 
                case 3: col = *sprLine++; *linePtr1++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 4) & 1]; 
                case 4: col = *sprLine++; *linePtr1++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 3) & 1]; 
                case 5: col = *sprLine++; *linePtr1++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 2) & 1]; 
                case 6: col = *sprLine++; *linePtr1++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 1) & 1]; 
                case 7: col = *sprLine++; *linePtr1++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 0) & 1]; charTable++; UPDATE_TABLE_4();
                }
            }
            else {
                Pixel bgColor = vdp->palette[vdp->BGColor];

                switch (hScroll & 7) {
                case 1: col = *sprLine++; *linePtr1++ = bgColor; 
                case 2: col = *sprLine++; *linePtr1++ = bgColor; 
                case 3: col = *sprLine++; *linePtr1++ = bgColor; 
                case 4: col = *sprLine++; *linePtr1++ = bgColor; 
                case 5: col = *sprLine++; *linePtr1++ = bgColor; 
                case 6: col = *sprLine++; *linePtr1++ = bgColor; 
                case 7: col = *sprLine++; *linePtr1++ = bgColor; 
                }
            }
        }
    }

    if (linePtr1 == NULL) {
        goto done;
    }

    rightBorder = X2 == 33;
    if (rightBorder) {
        X2--;
    }

    if (!vdp->screenOn || !vdp->drawArea) {
        Pixel bgColor = vdp->palette[vdp->BGColor];
        while (X < X2) {
            linePtr1[0] = bgColor;
            linePtr1[1] = bgColor;
            linePtr1[2] = bgColor;
            linePtr1[3] = bgColor;
            linePtr1[4] = bgColor;
            linePtr1[5] = bgColor;
            linePtr1[6] = bgColor;
            linePtr1[7] = bgColor;
            linePtr1 += 8; 
            X++;
        }
    }
    else {
        while (X < X2) {
            colPattern = vdp->vramDisp[vdp->colTabBase & ((*charTable / 8) | (-1 << 6))];
            color[0] = vdp->palette[colPattern & 0x0f];
            color[1] = vdp->palette[colPattern >> 4];
            charPattern = vdp->vramDisp[patternBase | ((int)*charTable * 8)];

            col = sprLine[0]; linePtr1[0] = col ? vdp->palette[col >> 1] : color[(charPattern >> 7) & 1]; 
            col = sprLine[1]; linePtr1[1] = col ? vdp->palette[col >> 1] : color[(charPattern >> 6) & 1];
            col = sprLine[2]; linePtr1[2] = col ? vdp->palette[col >> 1] : color[(charPattern >> 5) & 1]; 
            col = sprLine[3]; linePtr1[3] = col ? vdp->palette[col >> 1] : color[(charPattern >> 4) & 1];
            col = sprLine[4]; linePtr1[4] = col ? vdp->palette[col >> 1] : color[(charPattern >> 3) & 1]; 
            col = sprLine[5]; linePtr1[5] = col ? vdp->palette[col >> 1] : color[(charPattern >> 2) & 1];
            col = sprLine[6]; linePtr1[6] = col ? vdp->palette[col >> 1] : color[(charPattern >> 1) & 1]; 
            col = sprLine[7]; linePtr1[7] = col ? vdp->palette[col >> 1] : color[(charPattern >> 0) & 1];
            sprLine += 8;
            charTable++; 
            linePtr1 += 8; 
            X++;
        }
    }
    if (rightBorder) {
        spritesLine(vdp, Y);
        RefreshRightBorder(vdp, Y, vdp->palette[vdp->BGColor], 0, 0);
    }
done:
    st->linePtr     = linePtr1;
    st->sprLine     = sprLine;
    st->charTable   = charTable;
    st->patternBase = patternBase;
    st->hScroll     = hScroll;
    st->hScroll512  = hScroll512;
    st->jump        = jump;
    st->page        = page;
    st->scroll      = scroll;
}


static void RefreshLine2(VDP* vdp, int Y, int X, int X2)
{
    VdpLineState* st = &vdp->render.line2;
    Pixel* linePtr2    = st->linePtr;
    UInt8* sprLine     = st->sprLine;
    UInt8* charTable   = st->charTable;
    int    base        = st->base;
    int    hScroll     = st->hScroll;
    int    hScroll512  = st->hScroll512;
    int*   jump        = st->jump;
    int    page        = st->page;
    int    scroll      = st->scroll;
    UInt8  charPattern;
    UInt8  colPattern;
    UInt8  col;
    Pixel color[2];
    int    index;
    int    rightBorder;

    if (X == -1) {
        int y;

        X++;
        linePtr2 = RefreshBorder(vdp, Y, vdp->palette[vdp->BGColor], 0, 0);
        sprLine = getSpritesLine(vdp, Y);

        if (linePtr2 == NULL) {
            goto done;
        }

        hScroll    = vdpHScroll(vdp);
        hScroll512 = 0;//vdpHScroll512(vdp);
        jump       = jumpTable4 + hScroll512 * 2;
        page       = (vdp->chrTabBase / 0x8000) & 1;
        scroll     = hScroll >> 3;

        y = Y - vdp->firstLine + vdpVScroll(vdp);

        charTable   = vdp->vramDisp + (vdp->chrTabBase & ((-1 << 10) | (32 * (y / 8)))) + scroll;
        base        = (-1 << 13) | ((y & 0xc0) << 5) | (y & 7);

        if (hScroll512) {
            if (scroll & 0x20) charTable += jump[page ^= 1];
            if (vdp->chrTabBase & (1 << 15)) charTable += jump[page ^= 1] + 32;
        }

        if (vdpIsEdgeMasked(vdp->vdpRegs)) {
            Pixel bgColor = vdp->palette[vdp->BGColor];
            linePtr2[0] = bgColor;
            linePtr2[1] = bgColor;
            linePtr2[2] = bgColor;
            linePtr2[3] = bgColor;
            linePtr2[4] = bgColor;
            linePtr2[5] = bgColor;
            linePtr2[6] = bgColor;
            linePtr2[7] = bgColor;
            charTable++; 
            UPDATE_TABLE_4(); 
            X++;
            sprLine += sprLine != NULL ? 8 : 0;
            linePtr2 += 8;
        }

        index       = base | ((int)*charTable * 8);
        colPattern = vdp->vramDisp[vdp->colTabBase & index];
        color[0]   = vdp->palette[colPattern & 0x0f];
        color[1]   = vdp->palette[colPattern >> 4];
        charPattern = vdp->vramDisp[vdp->chrGenBase & index];

        if (!vdp->screenOn || !vdp->drawArea) {
            Pixel bgColor = vdp->palette[vdp->BGColor];

            switch (hScroll & 7) {
            case 1: *linePtr2++ = bgColor; 
            case 2: *linePtr2++ = bgColor; 
            case 3: *linePtr2++ = bgColor; 
            case 4: *linePtr2++ = bgColor; 
            case 5: *linePtr2++ = bgColor; 
            case 6: *linePtr2++ = bgColor; 
            case 7: *linePtr2++ = bgColor;  charTable++; UPDATE_TABLE_4();
            }
        }
        else {
            if (vdpIsEdgeMasked(vdp->vdpRegs)) {
                switch (hScroll & 7) {
                case 1: col = *sprLine++; *linePtr2++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 6) & 1]; 
                case 2: col = *sprLine++; *linePtr2++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 5) & 1]; 
                case 3: col = *sprLine++; *linePtr2++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 4) & 1]; 
                case 4: col = *sprLine++; *linePtr2++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 3) & 1]; 
                case 5: col = *sprLine++; *linePtr2++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 2) & 1]; 
                case 6: col = *sprLine++; *linePtr2++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 1) & 1]; 
                case 7: col = *sprLine++; *linePtr2++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 0) & 1]; charTable++; UPDATE_TABLE_4();
                }
            }
            else {
                Pixel bgColor = vdp->palette[vdp->BGColor];

                switch (hScroll & 7) {
                case 1: col = *sprLine++; *linePtr2++ = bgColor; 
                case 2: col = *sprLine++; *linePtr2++ = bgColor; 
                case 3: col = *sprLine++; *linePtr2++ = bgColor; 
                case 4: col = *sprLine++; *linePtr2++ = bgColor; 
                case 5: col = *sprLine++; *linePtr2++ = bgColor; 
                case 6: col = *sprLine++; *linePtr2++ = bgColor; 
                case 7: col = *sprLine++; *linePtr2++ = bgColor; charTable++; UPDATE_TABLE_4();
                }
            }
        }
    }

    if (linePtr2 == NULL) {
        goto done;
    }

    rightBorder = X2 == 33;
    if (rightBorder) {
        X2--;
    }

    if (!vdp->screenOn || !vdp->drawArea) {
        Pixel bgColor = vdp->palette[vdp->BGColor];
        while (X < X2) {
            linePtr2[0] = bgColor;
            linePtr2[1] = bgColor;
            linePtr2[2] = bgColor;
            linePtr2[3] = bgColor;
            linePtr2[4] = bgColor;
            linePtr2[5] = bgColor;
            linePtr2[6] = bgColor;
            linePtr2[7] = bgColor;
            linePtr2 += 8; 
            X++;
        }
    }
    else {
        while (X < X2) {
            index       = base | ((int)*charTable * 8);
            colPattern = vdp->vramDisp[vdp->colTabBase & index];
            color[0]   = vdp->palette[colPattern & 0x0f];
            color[1]   = vdp->palette[colPattern >> 4];
            charPattern = vdp->vramDisp[vdp->chrGenBase & index];

            linePtr2[0] = (col = sprLine[0]) ? vdp->palette[col >> 1] : color[(charPattern >> 7) & 1]; 
            linePtr2[1] = (col = sprLine[1]) ? vdp->palette[col >> 1] : color[(charPattern >> 6) & 1];
            linePtr2[2] = (col = sprLine[2]) ? vdp->palette[col >> 1] : color[(charPattern >> 5) & 1];
            linePtr2[3] = (col = sprLine[3]) ? vdp->palette[col >> 1] : color[(charPattern >> 4) & 1];
            linePtr2[4] = (col = sprLine[4]) ? vdp->palette[col >> 1] : color[(charPattern >> 3) & 1];
            linePtr2[5] = (col = sprLine[5]) ? vdp->palette[col >> 1] : color[(charPattern >> 2) & 1];
            linePtr2[6] = (col = sprLine[6]) ? vdp->palette[col >> 1] : color[(charPattern >> 1) & 1];
            linePtr2[7] = (col = sprLine[7]) ? vdp->palette[col >> 1] : color[(charPattern >> 0) & 1];
            sprLine += 8;
            charTable++;
            UPDATE_TABLE_4();
            linePtr2 += 8; 
            X++;
        }
    }
    if (rightBorder) {
        spritesLine(vdp, Y);
        RefreshRightBorder(vdp, Y, vdp->palette[vdp->BGColor], 0, 0);
    }
done:
    st->linePtr    = linePtr2;
    st->sprLine    = sprLine;
    st->charTable  = charTable;
    st->base       = base;
    st->hScroll    = hScroll;
    st->hScroll512 = hScroll512;
    st->jump       = jump;
    st->page       = page;
    st->scroll     = scroll;
}

/* palette[0] is the backdrop in Multicolor, but a sprite of colour 0
** (drawn only with TP set, col == 1) keeps the true colour 0. */
static Pixel multiSpriteColor(VDP* vdp, UInt8 col)
{
    return col == 1 ? vdp->palette0 : vdp->palette[col >> 1];
}

static void RefreshLine3(VDP* vdp, int Y, int X, int X2)
{
    VdpLineState* st = &vdp->render.line3;
    Pixel* linePtr3 = st->linePtr;
    UInt8* sprLine  = st->sprLine;
    int    rightBorder;

    if (X == -1) {
        X++;
        linePtr3 = RefreshBorder(vdp, Y, vdp->palette[vdp->BGColor], 0, 0);
        sprLine = getSpritesLine(vdp, Y);
    }

    if (linePtr3 == NULL) {
        goto done;
    }

    rightBorder = X2 == 33;
    if (rightBorder) {
        X2--;
    }


    if (!vdp->screenOn || !vdp->drawArea) {
        Pixel bgColor = vdp->palette[vdp->BGColor];
        while (X < X2) {
            linePtr3[0] = bgColor;
            linePtr3[1] = bgColor;
            linePtr3[2] = bgColor;
            linePtr3[3] = bgColor;
            linePtr3[4] = bgColor;
            linePtr3[5] = bgColor;
            linePtr3[6] = bgColor;
            linePtr3[7] = bgColor;
            linePtr3 += 8; 
            X++;
        }
    }
    else {
        int    y = Y - vdp->firstLine + vdpVScroll(vdp);
        UInt8* charTable   = vdp->vramDisp + (vdp->chrTabBase & ((-1 << 10) | (32 * (y / 8)))) + X;
        int    patternBase = vdp->chrGenBase & ((-1 << 11) | ((y >> 2) & 7));

        while (X < X2) {
            UInt8  colPattern = vdp->vramDisp[patternBase | ((int)*charTable * 8)];
            Pixel fc = vdp->palette[colPattern >> 4];
            Pixel bc = vdp->palette[colPattern & 0x0f];
            UInt8 col;

            col = sprLine[0]; linePtr3[0] = col ? multiSpriteColor(vdp, col) : fc;
            col = sprLine[1]; linePtr3[1] = col ? multiSpriteColor(vdp, col) : fc;
            col = sprLine[2]; linePtr3[2] = col ? multiSpriteColor(vdp, col) : fc;
            col = sprLine[3]; linePtr3[3] = col ? multiSpriteColor(vdp, col) : fc;
            col = sprLine[4]; linePtr3[4] = col ? multiSpriteColor(vdp, col) : bc;
            col = sprLine[5]; linePtr3[5] = col ? multiSpriteColor(vdp, col) : bc;
            col = sprLine[6]; linePtr3[6] = col ? multiSpriteColor(vdp, col) : bc;
            col = sprLine[7]; linePtr3[7] = col ? multiSpriteColor(vdp, col) : bc;
            sprLine += 8;
            charTable++; 
            linePtr3 += 8; 
            X++;
        }
    }
    if (rightBorder) {
        spritesLine(vdp, Y);
        RefreshRightBorder(vdp, Y, vdp->palette[vdp->BGColor], 0, 0);
    }
done:
    st->linePtr = linePtr3;
    st->sprLine = sprLine;
}

#if 1

static void RefreshLine4(VDP* vdp, int Y, int X, int X2)
{
    VdpLineState* st = &vdp->render.line4;
    Pixel* linePtr4    = st->linePtr;
    UInt8* sprLine     = st->sprLine;
    UInt8* charTable   = st->charTable;
    int    base        = st->base;
    int    hScroll     = st->hScroll;
    int    hScroll512  = st->hScroll512;
    int*   jump        = st->jump;
    int    page        = st->page;
    int    scroll      = st->scroll;
    UInt8  charPattern;
    UInt8  colPattern;
    UInt8  col;
    Pixel color[2];
    int    index;
    int    rightBorder;

    if (X == -1) {
        int y;

        X++;
        linePtr4 = RefreshBorder(vdp, Y, vdp->palette[vdp->BGColor], 0, 0);
        sprLine = getSpritesLine(vdp, Y);

        if (linePtr4 == NULL) {
            goto done;
        }

        //hScroll    =  ((((int)(vdp->vdpRegs[26] & 0x3F & ~(~vdpHScroll512(vdp) << 5))) << 3) - (int)(vdp->vdpRegs[27] & 0x07) & 0xffffffff);
        hScroll    = vdpHScroll(vdp);
        hScroll512 = vdpHScroll512(vdp);
        jump       = jumpTable4 + hScroll512 * 2;
        page       = (vdp->chrTabBase / 0x8000) & 1;
        scroll     = hScroll >> 3;

        y = Y - vdp->firstLine + vdpVScroll(vdp);
        charTable   = vdp->vramDisp + (vdp->chrTabBase & ((-1 << 10) | (32 * (y / 8)))) + scroll;
        base        = (-1 << 13) | ((y & 0xc0) << 5) | (y & 7);

        if (hScroll512) {
            if (scroll & 0x20) charTable += jump[page ^= 1];
            if (vdp->chrTabBase & (1 << 15)) charTable += jump[page ^= 1] + 32;
        }

        if (vdpIsEdgeMasked(vdp->vdpRegs)) {
            Pixel bgColor = vdp->palette[vdp->BGColor];
            linePtr4[0] = bgColor;
            linePtr4[1] = bgColor;
            linePtr4[2] = bgColor;
            linePtr4[3] = bgColor;
            linePtr4[4] = bgColor;
            linePtr4[5] = bgColor;
            linePtr4[6] = bgColor;
            linePtr4[7] = bgColor;
            charTable++; 
            UPDATE_TABLE_4(); 
            X++;
            sprLine += sprLine != NULL ? 8 : 0;
            linePtr4 += 8;
            vdp->render.sprFirstDot = 8;
        }

        index       = base | ((int)*charTable * 8);
        colPattern = vdp->vramDisp[vdp->colTabBase & index];
        color[0]   = vdp->palette[colPattern & 0x0f];
        color[1]   = vdp->palette[colPattern >> 4];
        charPattern = vdp->vramDisp[vdp->chrGenBase & index];

        if (!vdp->screenOn || !vdp->drawArea) {
            Pixel bgColor = vdp->palette[vdp->BGColor];

            switch (hScroll & 7) {
            case 1: *linePtr4++ = bgColor; 
            case 2: *linePtr4++ = bgColor; 
            case 3: *linePtr4++ = bgColor; 
            case 4: *linePtr4++ = bgColor; 
            case 5: *linePtr4++ = bgColor; 
            case 6: *linePtr4++ = bgColor; 
            case 7: *linePtr4++ = bgColor;  charTable++; UPDATE_TABLE_4();
            }
        }
        else {
            vdp->render.sprEndDot = 256;
            switch (hScroll & 7) {
            case 1: col = *sprLine++; *linePtr4++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 6) & 1]; 
            case 2: col = *sprLine++; *linePtr4++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 5) & 1]; 
            case 3: col = *sprLine++; *linePtr4++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 4) & 1]; 
            case 4: col = *sprLine++; *linePtr4++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 3) & 1]; 
            case 5: col = *sprLine++; *linePtr4++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 2) & 1]; 
            case 6: col = *sprLine++; *linePtr4++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 1) & 1]; 
            case 7: col = *sprLine++; *linePtr4++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 0) & 1]; charTable++; UPDATE_TABLE_4();
            }
        }
    }

    if (linePtr4 == NULL) {
        goto done;
    }

    rightBorder = X2 == 33;
    if (rightBorder) {
        X2--;
    }

    if (!vdp->screenOn || !vdp->drawArea) {
        Pixel bgColor = vdp->palette[vdp->BGColor];
        while (X < X2) {
            linePtr4[0] = bgColor;
            linePtr4[1] = bgColor;
            linePtr4[2] = bgColor;
            linePtr4[3] = bgColor;
            linePtr4[4] = bgColor;
            linePtr4[5] = bgColor;
            linePtr4[6] = bgColor;
            linePtr4[7] = bgColor;
            linePtr4 += 8; 
            X++;
        }
    }
    else {
        while (X < X2) {
            index       = base | ((int)*charTable * 8);
            colPattern = vdp->vramDisp[vdp->colTabBase & index];
            color[0]   = vdp->palette[colPattern & 0x0f];
            color[1]   = vdp->palette[colPattern >> 4];
            charPattern = vdp->vramDisp[vdp->chrGenBase & index];

            linePtr4[0] = (col = sprLine[0]) ? vdp->palette[col >> 1] : color[(charPattern >> 7) & 1]; 
            linePtr4[1] = (col = sprLine[1]) ? vdp->palette[col >> 1] : color[(charPattern >> 6) & 1];
            linePtr4[2] = (col = sprLine[2]) ? vdp->palette[col >> 1] : color[(charPattern >> 5) & 1];
            linePtr4[3] = (col = sprLine[3]) ? vdp->palette[col >> 1] : color[(charPattern >> 4) & 1];
            linePtr4[4] = (col = sprLine[4]) ? vdp->palette[col >> 1] : color[(charPattern >> 3) & 1];
            linePtr4[5] = (col = sprLine[5]) ? vdp->palette[col >> 1] : color[(charPattern >> 2) & 1];
            linePtr4[6] = (col = sprLine[6]) ? vdp->palette[col >> 1] : color[(charPattern >> 1) & 1];
            linePtr4[7] = (col = sprLine[7]) ? vdp->palette[col >> 1] : color[(charPattern >> 0) & 1];
            sprLine += 8;
            charTable++;
            UPDATE_TABLE_4();
            linePtr4 += 8; 
            X++;
        }
    }
    if (rightBorder) {
        colorSpritesLine(vdp, Y, 0);
        RefreshRightBorder(vdp, Y, vdp->palette[vdp->BGColor], 0, 0);
    }
done:
    st->linePtr    = linePtr4;
    st->sprLine    = sprLine;
    st->charTable  = charTable;
    st->base       = base;
    st->hScroll    = hScroll;
    st->hScroll512 = hScroll512;
    st->jump       = jump;
    st->page       = page;
    st->scroll     = scroll;
}


#else

static void RefreshLine4(VDP* vdp, int Y, int X, int X2)
{
    static UInt8*  sprLine;
    static UInt8*  charTable;
    static int     base;
    static int     hScroll;
    static int     hScroll512;
    static int*    jump;
    static int     page;
    static int     scroll;
    UInt8  charPattern;
    UInt8  colPattern;
    UInt8  col;
    Pixel color[2];
    int    index;
    int    rightBorder;

    if (X == -1) {
        int y;

        X++;
        linePtr4 = RefreshBorder(vdp, Y, vdp->palette[vdp->BGColor], 0, 0);
        sprLine = getSpritesLine(vdp, Y);

        if (linePtr4 == NULL) {
            return;
        }

        hScroll    =  ((((int)(vdp->vdpRegs[26] & 0x3F & ~(~vdpHScroll512(vdp) << 5))) << 3) - (int)(vdp->vdpRegs[27] & 0x07) & 0xffffffff);
        hScroll    = vdpHScroll(vdp);
        hScroll512 = vdpHScroll512(vdp);
        jump       = jumpTable4 + hScroll512 * 2;
        page       = (vdp->chrTabBase / 0x8000) & 1;
        scroll     = hScroll >> 3;

        y = Y - vdp->firstLine + vdpVScroll(vdp);
        charTable   = vdp->vramDisp + (vdp->chrTabBase & ((-1 << 10) | (32 * (y / 8)))) + scroll;
        base        = (-1 << 13) | ((y & 0xc0) << 5) | (y & 7);

        if (hScroll512) {
            if (scroll & 0x20) charTable += jump[page ^= 1];
            if (vdp->chrTabBase & (1 << 15)) charTable += jump[page ^= 1] + 32;
        }

        index       = base | ((int)*charTable * 8);
        colPattern = vdp->vramDisp[vdp->colTabBase & index];
        color[0]   = vdp->palette[colPattern & 0x0f];
        color[1]   = vdp->palette[colPattern >> 4];
        charPattern = vdp->vramDisp[vdp->chrGenBase & index];
    }

    if (linePtr4 == NULL || X2 <= 0) {
        return;
    }

#define BRK_4 24
    if (X < BRK_4 && X2 >= BRK_4) colorSpritesLine(vdp, Y, 0);

    rightBorder = X2 == 33;
    if (rightBorder) {
        X2--;
    }

    if (!vdp->screenOn || !vdp->drawArea) {
        Pixel bgColor = vdp->palette[vdp->BGColor];
        while (X < X2) {
            linePtr4[0] = bgColor;
            linePtr4[1] = bgColor;
            linePtr4[2] = bgColor;
            linePtr4[3] = bgColor;
            linePtr4[4] = bgColor;
            linePtr4[5] = bgColor;
            linePtr4[6] = bgColor;
            linePtr4[7] = bgColor;
            linePtr4 += 8; 
            X++;
        }
    }
    else {
        if (X == 0) {
            if (vdpIsEdgeMasked(vdp->vdpRegs)) {
                Pixel bgColor = vdp->palette[vdp->BGColor];
                linePtr4[0] = bgColor;
                linePtr4[1] = bgColor;
                linePtr4[2] = bgColor;
                linePtr4[3] = bgColor;
                linePtr4[4] = bgColor;
                linePtr4[5] = bgColor;
                linePtr4[6] = bgColor;
                linePtr4[7] = bgColor;
                X++;
                sprLine += sprLine != NULL ? 8 : 0;
                linePtr4 += 8;
            }

            if (!vdp->screenOn || !vdp->drawArea) {
                Pixel bgColor = vdp->palette[vdp->BGColor];

                switch (hScroll & 7) {
                case 1: *linePtr4++ = bgColor; 
                case 2: *linePtr4++ = bgColor; 
                case 3: *linePtr4++ = bgColor; 
                case 4: *linePtr4++ = bgColor; 
                case 5: *linePtr4++ = bgColor; 
                case 6: *linePtr4++ = bgColor; 
                case 7: *linePtr4++ = bgColor;  charTable++; UPDATE_TABLE_4();
                }
            }
            else {
                if (vdpIsEdgeMasked(vdp->vdpRegs)) {
                    switch (hScroll & 7) {
                    case 1: col = *sprLine++; *linePtr4++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 6) & 1]; 
                    case 2: col = *sprLine++; *linePtr4++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 5) & 1]; 
                    case 3: col = *sprLine++; *linePtr4++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 4) & 1]; 
                    case 4: col = *sprLine++; *linePtr4++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 3) & 1]; 
                    case 5: col = *sprLine++; *linePtr4++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 2) & 1]; 
                    case 6: col = *sprLine++; *linePtr4++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 1) & 1]; 
                    case 7: col = *sprLine++; *linePtr4++ = col ? vdp->palette[col >> 1] : color[(charPattern >> 0) & 1]; charTable++; UPDATE_TABLE_4();
                    }
                }
                else {
                    Pixel bgColor = vdp->palette[vdp->BGColor];

                    switch (hScroll & 7) {
                    case 1: col = *sprLine++; *linePtr4++ = bgColor; 
                    case 2: col = *sprLine++; *linePtr4++ = bgColor; 
                    case 3: col = *sprLine++; *linePtr4++ = bgColor; 
                    case 4: col = *sprLine++; *linePtr4++ = bgColor; 
                    case 5: col = *sprLine++; *linePtr4++ = bgColor; 
                    case 6: col = *sprLine++; *linePtr4++ = bgColor; 
                    case 7: col = *sprLine++; *linePtr4++ = bgColor; charTable++; UPDATE_TABLE_4();
                    }
                }
            }
        }

        while (X < X2) {
            index       = base | ((int)*charTable * 8);
            colPattern = vdp->vramDisp[vdp->colTabBase & index];
            color[0]   = vdp->palette[colPattern & 0x0f];
            color[1]   = vdp->palette[colPattern >> 4];
            charPattern = vdp->vramDisp[vdp->chrGenBase & index];

            linePtr4[0] = (col = sprLine[0]) ? vdp->palette[col >> 1] : color[(charPattern >> 7) & 1]; 
            linePtr4[1] = (col = sprLine[1]) ? vdp->palette[col >> 1] : color[(charPattern >> 6) & 1];
            linePtr4[2] = (col = sprLine[2]) ? vdp->palette[col >> 1] : color[(charPattern >> 5) & 1];
            linePtr4[3] = (col = sprLine[3]) ? vdp->palette[col >> 1] : color[(charPattern >> 4) & 1];
            linePtr4[4] = (col = sprLine[4]) ? vdp->palette[col >> 1] : color[(charPattern >> 3) & 1];
            linePtr4[5] = (col = sprLine[5]) ? vdp->palette[col >> 1] : color[(charPattern >> 2) & 1];
            linePtr4[6] = (col = sprLine[6]) ? vdp->palette[col >> 1] : color[(charPattern >> 1) & 1];
            linePtr4[7] = (col = sprLine[7]) ? vdp->palette[col >> 1] : color[(charPattern >> 0) & 1];
            sprLine += 8;
            charTable++;
            UPDATE_TABLE_4();
            linePtr4 += 8; 
            X++;
        }
    }
    if (rightBorder) {
//        colorSpritesLine(vdp, Y, 0);
        RefreshRightBorder(vdp, Y, vdp->palette[vdp->BGColor], 0, 0);
    }
}

#endif

static void RefreshLine5(VDP* vdp, int Y, int X, int X2)
{
    VdpLineState* st = &vdp->render.line5;
    Pixel* linePtr5   = st->linePtr;
    UInt8* charTable  = st->charTable;
    UInt8* sprLine    = st->sprLine;
    int    hScroll512 = st->hScroll512;
    int*   jump       = st->jump;
    int    page       = st->page;
    int    scroll     = st->scroll;
    int    hScroll    = st->hScroll;
    int    vscroll    = st->vscroll;
    int    chrTabO    = st->chrTabO;
    int col;
    int rightBorder;

    if (X == -1) {
        X++;
        linePtr5 = RefreshBorder(vdp, Y,  vdp->palette[vdp->BGColor], 0, 0);
        sprLine   = getSpritesLine(vdp, Y);

        if (linePtr5 == NULL) {
            goto done;
        }

        hScroll512 = vdpHScroll512(vdp);
        jump       = jumpTable + hScroll512 * 2;
        page       = (vdp->chrTabBase / 0x8000) & 1;
        hScroll    = vdpHScroll(vdp);
        vscroll    = vdpVScroll(vdp);
        chrTabO    = vdp->chrTabBase;
        scroll     = hScroll / 2;

        charTable = vdp->vramDisp + vdpBitmapLine(vdp, Y) + scroll;

        if (hScroll512) {
            if (scroll & 0x80) charTable += jump[page ^= 1];
            if (vdp->chrTabBase & (1 << 15)) charTable += jump[page ^= 1] + 128;
        }
    }

    if (linePtr5 == NULL || X2 <= 0) {
        goto done;
    }

#define BRK_5 24
    if (!vdp->reScroll && X < BRK_5 && X2 >= BRK_5) colorSpritesLine(vdp, Y, 0);

    rightBorder = X2 == 33;
    if (rightBorder) {
        X2--;
    }

    if (!vdp->screenOn || !vdp->drawArea) {
        Pixel bgColor = vdp->palette[vdp->BGColor];
        while (X < X2) {
            linePtr5[0] = bgColor;
            linePtr5[1] = bgColor;
            linePtr5[2] = bgColor;
            linePtr5[3] = bgColor;
            linePtr5[4] = bgColor;
            linePtr5[5] = bgColor;
            linePtr5[6] = bgColor;
            linePtr5[7] = bgColor;
            linePtr5 += 8; 
            X++;
        }
    }
    else {
        if (X == 0) {
            vdp->render.sprEndDot = 256;
        }
        // Update vscroll if needed
        if (vscroll != vdpVScroll(vdp) || chrTabO != vdp->chrTabBase) {
            jump       = jumpTable + hScroll512 * 2;
            page       = (vdp->chrTabBase / 0x8000) & 1;
            hScroll    = vdpHScroll(vdp) + X * 8;
            scroll     = vdpScrollInLine(vdp, hScroll / 2, hScroll512 ? 0xff : 0x7f);
            vscroll    = vdpVScroll(vdp);
            chrTabO    = vdp->chrTabBase;

            charTable = vdp->vramDisp + vdpBitmapLine(vdp, Y) + scroll;

            if (hScroll512) {
                if (scroll & 0x80) charTable += jump[page ^= 1];
                if (vdp->chrTabBase & (1 << 15)) charTable += jump[page ^= 1] + 128;
            }
        }

        if (X == 0 && vdpIsEdgeMasked(vdp->vdpRegs)) {
            Pixel bgColor = vdp->palette[vdp->BGColor];
            linePtr5[0] = bgColor;
            linePtr5[1] = bgColor;
            linePtr5[2] = bgColor;
            linePtr5[3] = bgColor;
            linePtr5[4] = bgColor;
            linePtr5[5] = bgColor;
            linePtr5[6] = bgColor;
            linePtr5[7] = bgColor;

            UPDATE_TABLE_5(); UPDATE_TABLE_5(); UPDATE_TABLE_5(); UPDATE_TABLE_5();
            sprLine   += sprLine != NULL ? 8 : 0;
            linePtr5 += 8;
            charTable += 4;
            X++;
            vdp->render.sprFirstDot = 8;
        }

        if (X == 0 && vdp->screenOn && vdp->drawArea) {
            Pixel bgColor = vdp->palette[vdp->BGColor];
            int i = hScroll & 7;
            int j;

            /* The inserted dots show the backdrop, even under sprites. */
            vdp->render.sprFirstDot = i;
            for (j = 0; j < i; j++) {
                linePtr5[0] = bgColor;
                if ((hScroll ^ j) & 1) {
                    charTable++; UPDATE_TABLE_5();
                }
                sprLine++;
                linePtr5 += 1;
            }
            
            for (;j < 8; j++) {
                if ((hScroll ^ j) & 1) {
                    linePtr5[0] = vdp->palette[(col = sprLine[0]) ? col >> 1 : charTable[0] & 0x0f]; charTable++; UPDATE_TABLE_5();
                }
                else {
                    linePtr5[0] = vdp->palette[(col = sprLine[0]) ? col >> 1 : charTable[0] >> 4];
                }
                sprLine++;
                linePtr5++;
            } 
            X++;
        }

        while (X < X2) {
            if (hScroll & 1) {
                linePtr5[0] = vdp->palette[(col = sprLine[0]) ? col >> 1 : charTable[0] & 0x0f]; UPDATE_TABLE_5();
                linePtr5[1] = vdp->palette[(col = sprLine[1]) ? col >> 1 : charTable[1] >> 4];
                linePtr5[2] = vdp->palette[(col = sprLine[2]) ? col >> 1 : charTable[1] & 0x0f]; UPDATE_TABLE_5();
                linePtr5[3] = vdp->palette[(col = sprLine[3]) ? col >> 1 : charTable[2] >> 4];
                linePtr5[4] = vdp->palette[(col = sprLine[4]) ? col >> 1 : charTable[2] & 0x0f]; UPDATE_TABLE_5();
                linePtr5[5] = vdp->palette[(col = sprLine[5]) ? col >> 1 : charTable[3] >> 4];
                linePtr5[6] = vdp->palette[(col = sprLine[6]) ? col >> 1 : charTable[3] & 0x0f]; UPDATE_TABLE_5();
                linePtr5[7] = vdp->palette[(col = sprLine[7]) ? col >> 1 : charTable[4] >> 4];
            }
            else {     
                linePtr5[0] = vdp->palette[(col = sprLine[0]) ? col >> 1 : charTable[0] >> 4];
                linePtr5[1] = vdp->palette[(col = sprLine[1]) ? col >> 1 : charTable[0] & 0x0f]; UPDATE_TABLE_5();
                linePtr5[2] = vdp->palette[(col = sprLine[2]) ? col >> 1 : charTable[1] >> 4];
                linePtr5[3] = vdp->palette[(col = sprLine[3]) ? col >> 1 : charTable[1] & 0x0f]; UPDATE_TABLE_5();
                linePtr5[4] = vdp->palette[(col = sprLine[4]) ? col >> 1 : charTable[2] >> 4];
                linePtr5[5] = vdp->palette[(col = sprLine[5]) ? col >> 1 : charTable[2] & 0x0f]; UPDATE_TABLE_5();
                linePtr5[6] = vdp->palette[(col = sprLine[6]) ? col >> 1 : charTable[3] >> 4];
                linePtr5[7] = vdp->palette[(col = sprLine[7]) ? col >> 1 : charTable[3] & 0x0f]; UPDATE_TABLE_5();
            }
            sprLine += 8;

            linePtr5 += 8; 
            charTable += 4;
            X++;
        }
    }

    if (rightBorder) {
//        colorSpritesLine(vdp, Y, 0);
        RefreshRightBorder(vdp, Y, vdp->palette[vdp->BGColor], 0, 0);
    }
done:
    st->linePtr    = linePtr5;
    st->charTable  = charTable;
    st->sprLine    = sprLine;
    st->hScroll512 = hScroll512;
    st->jump       = jump;
    st->page       = page;
    st->scroll     = scroll;
    st->hScroll    = hScroll;
    st->vscroll    = vscroll;
    st->chrTabO    = chrTabO;
}

#ifdef MAX_VIDEO_WIDTH_320

static void RefreshLine6(VDP* vdp, int Y, int X, int X2)
{
    static int*    jump;
    static int     hScroll512;
    static int     scroll;
    static int     page;
    static UInt8*  charTable;
    static UInt8*  sprLine;
    int col;
    int rightBorder;

    if (X == -1) {
        Pixel bgColor = MIX_COLOR(vdp->palette[(vdp->BGColor >> 2) & 0x03], vdp->palette[vdp->BGColor & 0x03]);
        X++;
        linePtr6 = RefreshBorder(vdp, Y, bgColor, 0, 0);
        sprLine   = getSpritesLine(vdp, Y);

        if (linePtr6 == NULL) {
            return;
        }

        hScroll512 = vdpHScroll512(vdp);
        scroll     = vdpHScroll(vdp);
        jump       = jumpTable + hScroll512 * 2;
        page    = (vdp->chrTabBase / 0x8000) & 1;

        charTable = vdp->vramDisp + vdpBitmapLine(vdp, Y) + scroll / 2;

        if (hScroll512) {
            if (scroll & 0x100) charTable += jump[page ^= 1];
            if (vdp->chrTabBase & (1 << 15)) charTable += jump[page ^= 1] + 128;
        }

        if (vdpIsEdgeMasked(vdp->vdpRegs)) {
            Pixel bgColor = vdp->palette[vdp->BGColor & 0x03];
            linePtr6[0] = bgColor; 
            linePtr6[1] = bgColor; 
            linePtr6[2] = bgColor; 
            linePtr6[3] = bgColor; 
            linePtr6[4] = bgColor; 
            linePtr6[5] = bgColor; 
            linePtr6[6] = bgColor; 
            linePtr6[7] = bgColor; 
            UPDATE_TABLE_6(); UPDATE_TABLE_6(); UPDATE_TABLE_6(); UPDATE_TABLE_6();
            UPDATE_TABLE_6(); UPDATE_TABLE_6(); UPDATE_TABLE_6(); UPDATE_TABLE_6();
            sprLine += sprLine != NULL ? 8 : 0; 
            linePtr6 += 8; 
            charTable += 4;
            X++;
        }
    }

    if (linePtr6 == NULL) {
        return;
    }

    rightBorder = X2 == 33;
    if (rightBorder) {
        X2--;
    }

    if (!vdp->screenOn || !vdp->drawArea) {
        Pixel bgColor = MIX_COLOR(vdp->palette[(vdp->BGColor >> 2) & 0x03], vdp->palette[vdp->BGColor & 0x03]);
        while (X < X2) {
            linePtr6[0] = bgColor; 
            linePtr6[1] = bgColor; 
            linePtr6[2] = bgColor; 
            linePtr6[3] = bgColor; 
            linePtr6[4] = bgColor; 
            linePtr6[5] = bgColor; 
            linePtr6[6] = bgColor; 
            linePtr6[7] = bgColor; 
            linePtr6 += 8; 
            X++;
        }
    }
    else {
        while (X < X2) {
            Pixel c1, c2;
            if (scroll & 1) {
                c1 = vdp->palette[(col = sprLine[0] >> 3) ? (col >> 1) & 3 : (charTable[0] >> 2) & 3];
                c2 = vdp->palette[(col = sprLine[0]  & 7) ? (col >> 1) & 3 : (charTable[0] >> 0) & 3]; UPDATE_TABLE_6(); 
                linePtr6[0] = MIX_COLOR(c1, c2);
                c1 = vdp->palette[(col = sprLine[1] >> 3) ? (col >> 1) & 3 : (charTable[1] >> 6) & 3];
                c2 = vdp->palette[(col = sprLine[1]  & 7) ? (col >> 1) & 3 : (charTable[1] >> 4) & 3]; UPDATE_TABLE_6();
                linePtr6[1] = MIX_COLOR(c1, c2);
                c1 = vdp->palette[(col = sprLine[2] >> 3) ? (col >> 1) & 3 : (charTable[1] >> 2) & 3];
                c2 = vdp->palette[(col = sprLine[2]  & 7) ? (col >> 1) & 3 : (charTable[1] >> 0) & 3]; UPDATE_TABLE_6();
                linePtr6[2] = MIX_COLOR(c1, c2);
                c1 = vdp->palette[(col = sprLine[3] >> 3) ? (col >> 1) & 3 : (charTable[2] >> 6) & 3];
                c2 = vdp->palette[(col = sprLine[3]  & 7) ? (col >> 1) & 3 : (charTable[2] >> 4) & 3]; UPDATE_TABLE_6();
                linePtr6[3] = MIX_COLOR(c1, c2);
                c1 = vdp->palette[(col = sprLine[4] >> 3) ? (col >> 1) & 3 : (charTable[2] >> 2) & 3];
                c2 = vdp->palette[(col = sprLine[4]  & 7) ? (col >> 1) & 3 : (charTable[2] >> 0) & 3]; UPDATE_TABLE_6();
                linePtr6[4] = MIX_COLOR(c1, c2);
                c1 = vdp->palette[(col = sprLine[5] >> 3) ? (col >> 1) & 3 : (charTable[3] >> 6) & 3];
                c2 = vdp->palette[(col = sprLine[5]  & 7) ? (col >> 1) & 3 : (charTable[3] >> 4) & 3]; UPDATE_TABLE_6();
                linePtr6[5] = MIX_COLOR(c1, c2);
                c1 = vdp->palette[(col = sprLine[6] >> 3) ? (col >> 1) & 3 : (charTable[3] >> 2) & 3];
                c2 = vdp->palette[(col = sprLine[6]  & 7) ? (col >> 1) & 3 : (charTable[3] >> 0) & 3]; UPDATE_TABLE_6();
                linePtr6[6] = MIX_COLOR(c1, c2);
                c1 = vdp->palette[(col = sprLine[7] >> 3) ? (col >> 1) & 3 : (charTable[4] >> 6) & 3];
                c2 = vdp->palette[(col = sprLine[7]  & 7) ? (col >> 1) & 3 : (charTable[4] >> 4) & 3]; UPDATE_TABLE_6();
                linePtr6[7] = MIX_COLOR(c1, c2);
            }
            else {
                c1 = vdp->palette[(col = sprLine[0] >> 3) ? (col >> 1) & 3 : (charTable[0] >> 6) & 3];
                c2 = vdp->palette[(col = sprLine[0]  & 7) ? (col >> 1) & 3 : (charTable[0] >> 4) & 3]; UPDATE_TABLE_6();
                linePtr6[0] = MIX_COLOR(c1, c2);
                c1 = vdp->palette[(col = sprLine[1] >> 3) ? (col >> 1) & 3 : (charTable[0] >> 2) & 3];
                c2 = vdp->palette[(col = sprLine[1]  & 7) ? (col >> 1) & 3 : (charTable[0] >> 0) & 3]; UPDATE_TABLE_6();
                linePtr6[1] = MIX_COLOR(c1, c2);
                c1 = vdp->palette[(col = sprLine[2] >> 3) ? (col >> 1) & 3 : (charTable[1] >> 6) & 3];
                c2 = vdp->palette[(col = sprLine[2]  & 7) ? (col >> 1) & 3 : (charTable[1] >> 4) & 3]; UPDATE_TABLE_6();
                linePtr6[2] = MIX_COLOR(c1, c2);
                c1 = vdp->palette[(col = sprLine[3] >> 3) ? (col >> 1) & 3 : (charTable[1] >> 2) & 3];
                c2 = vdp->palette[(col = sprLine[3]  & 7) ? (col >> 1) & 3 : (charTable[1] >> 0) & 3]; UPDATE_TABLE_6();
                linePtr6[3] = MIX_COLOR(c1, c2);
                c1 = vdp->palette[(col = sprLine[4] >> 3) ? (col >> 1) & 3 : (charTable[2] >> 6) & 3];
                c2 = vdp->palette[(col = sprLine[4]  & 7) ? (col >> 1) & 3 : (charTable[2] >> 4) & 3]; UPDATE_TABLE_6();
                linePtr6[4] = MIX_COLOR(c1, c2);
                c1 = vdp->palette[(col = sprLine[5] >> 3) ? (col >> 1) & 3 : (charTable[2] >> 2) & 3];
                c2 = vdp->palette[(col = sprLine[5]  & 7) ? (col >> 1) & 3 : (charTable[2] >> 0) & 3]; UPDATE_TABLE_6();
                linePtr6[5] = MIX_COLOR(c1, c2);
                c1 = vdp->palette[(col = sprLine[6] >> 3) ? (col >> 1) & 3 : (charTable[3] >> 6) & 3];
                c2 = vdp->palette[(col = sprLine[6]  & 7) ? (col >> 1) & 3 : (charTable[3] >> 4) & 3]; UPDATE_TABLE_6();
                linePtr6[6] = MIX_COLOR(c1, c2);
                c1 = vdp->palette[(col = sprLine[7] >> 3) ? (col >> 1) & 3 : (charTable[3] >> 2) & 3];
                c2 = vdp->palette[(col = sprLine[7]  & 7) ? (col >> 1) & 3 : (charTable[3] >> 0) & 3]; UPDATE_TABLE_6();
                linePtr6[7] = MIX_COLOR(c1, c2);
            }
            sprLine += 8; 

            linePtr6 += 8; 
            charTable += 4;
            X++;
        }
    }
    if (rightBorder) {
        Pixel bgColor = MIX_COLOR(vdp->palette[(vdp->BGColor >> 2) & 0x03], vdp->palette[vdp->BGColor & 0x03]);
        colorSpritesLine(vdp, Y, 1);
        RefreshRightBorder(vdp, Y, bgColor, 0, 0);
    }
}

static void RefreshLine7(VDP* vdp, int Y, int X, int X2)
{
    static UInt8*  charTable;
    static UInt8*  sprLine;
    static int     hScroll512;
    static int     page;
    static int*    jump;
    static int     scroll;
    static int     vscroll;
    static int     chrTabO;
    static int     pairStep;
    static int     ofs[9];
    int col;
    int rightBorder;

    if (X == -1) {
        X++;
        linePtr7 = RefreshBorder(vdp, Y, vdp->palette[vdp->BGColor], 0, 0);
        sprLine = getSpritesLine(vdp, Y);

        if (linePtr7 == NULL) {
            return;
        }

        hScroll512 = vdpHScroll512(vdp);
        jump       = jumpTable + hScroll512 * 2;
        page    = (vdp->chrTabBase / 0x8000) & 1;
        scroll     = vdpHScroll(vdp);
        vscroll    = vdpVScroll(vdp);
        chrTabO    = vdp->chrTabBase;
        pairStep   = vdpBitmapBytes(vdp, ofs);

        charTable = vdp->vramDisp + vdpBitmapLine(vdp, Y) + scroll / 2 * pairStep;


        if (hScroll512) {
            if (scroll & 0x100) charTable += jump[page ^= 1] * pairStep;
            if (vdp->chrTabBase & (1 << 15)) charTable += (jump[page ^= 1] + 128) * pairStep;
        }

        if (vdpIsEdgeMasked(vdp->vdpRegs)) {
            Pixel bgColor = vdp->palette[vdp->BGColor];
            linePtr7[0] = bgColor; 
            linePtr7[1] = bgColor; 
            linePtr7[2] = bgColor; 
            linePtr7[3] = bgColor; 
            linePtr7[4] = bgColor; 
            linePtr7[5] = bgColor; 
            linePtr7[6] = bgColor; 
            linePtr7[7] = bgColor; 
            UPDATE_TABLE_7(); UPDATE_TABLE_7(); UPDATE_TABLE_7(); UPDATE_TABLE_7();
            UPDATE_TABLE_7(); UPDATE_TABLE_7(); UPDATE_TABLE_7(); UPDATE_TABLE_7();
            sprLine   += sprLine != NULL ? 8 : 0;
            linePtr7 += 8;
            charTable += ofs[8];
            X++;
        }
    }

    if (linePtr7 == NULL) {
        return;
    }

    rightBorder = X2 == 33;
    if (rightBorder) {
        X2--;
    }

    if (!vdp->screenOn || !vdp->drawArea) {
        Pixel bgColor = vdp->palette[vdp->BGColor];
        while (X < X2) {
            linePtr7[0] = bgColor; 
            linePtr7[1] = bgColor; 
            linePtr7[2] = bgColor; 
            linePtr7[3] = bgColor; 
            linePtr7[4] = bgColor; 
            linePtr7[5] = bgColor; 
            linePtr7[6] = bgColor; 
            linePtr7[7] = bgColor; 
            linePtr7 += 8; 
            X++;
        }
    }
    else {
        // Update vscroll if needed
        if (vscroll != vdpVScroll(vdp) || chrTabO != vdp->chrTabBase) {
            scroll  = vdpScrollInLine(vdp, vdpHScroll(vdp) + X * 8, hScroll512 ? 0x1ff : 0xff);
            page = (vdp->chrTabBase / 0x8000) & 1;
            jump    = jumpTable + hScroll512 * 2;
            vscroll = vdpVScroll(vdp);
            chrTabO  = vdp->chrTabBase;

            pairStep = vdpBitmapBytes(vdp, ofs);

            charTable = vdp->vramDisp + vdpBitmapLine(vdp, Y) + scroll / 2 * pairStep;

            if (hScroll512) {
                if (scroll & 0x100) charTable += jump[page ^= 1] * pairStep;
                if (vdp->chrTabBase & (1 << 15)) charTable += (jump[page ^= 1] + 128) * pairStep;
            }
        }

        while (X < X2) {
            if (scroll & 1) {
                (col = sprLine[0]) ? linePtr7[0] = vdp->palette[col >> 1] :
                (col = charTable[ofs[1]],
                linePtr7[0]  = MIX_COLOR(vdp->palette[col >> 4], vdp->palette[col & 0xf]));
                UPDATE_TABLE_7();
                (col = sprLine[1]) ? linePtr7[1]  = vdp->palette[col >> 1] :
                (col = charTable[ofs[2]],
                linePtr7[1]  = MIX_COLOR(vdp->palette[col >> 4], vdp->palette[col & 0xf]));
                UPDATE_TABLE_7();
                (col = sprLine[2]) ? linePtr7[2]  = vdp->palette[col >> 1] :
                (col = charTable[ofs[3]],
                linePtr7[2]  = MIX_COLOR(vdp->palette[col >> 4], vdp->palette[col & 0xf]));
                UPDATE_TABLE_7();
                (col = sprLine[3]) ? linePtr7[3]  = vdp->palette[col >> 1] :
                (col = charTable[ofs[4]],
                linePtr7[3]  = MIX_COLOR(vdp->palette[col >> 4], vdp->palette[col & 0xf]));
                UPDATE_TABLE_7();
                (col = sprLine[4]) ? linePtr7[4]  = vdp->palette[col >> 1] :
                (col = charTable[ofs[5]],
                linePtr7[4]  = MIX_COLOR(vdp->palette[col >> 4], vdp->palette[col & 0xf]));
                UPDATE_TABLE_7();
                (col = sprLine[5]) ? linePtr7[5]  = vdp->palette[col >> 1] :
                (col = charTable[ofs[6]],
                linePtr7[5] = MIX_COLOR(vdp->palette[col >> 4], vdp->palette[col & 0xf]));
                UPDATE_TABLE_7();
                (col = sprLine[6]) ? linePtr7[6] = vdp->palette[col >> 1] :
                (col = charTable[ofs[7]],
                linePtr7[6] = MIX_COLOR(vdp->palette[col >> 4], vdp->palette[col & 0xf]));
                UPDATE_TABLE_7();
                (col = sprLine[7]) ? linePtr7[7] = vdp->palette[col >> 1] :
                (col = charTable[ofs[8]],
                linePtr7[7] = MIX_COLOR(vdp->palette[col >> 4], vdp->palette[col & 0xf]));
                UPDATE_TABLE_7();
            }
            else {
                (col = sprLine[0]) ? linePtr7[0] = vdp->palette[col >> 1] :
                (col = charTable[ofs[0]],
                linePtr7[0] = MIX_COLOR(vdp->palette[col >> 4], vdp->palette[col & 0xf]));
                UPDATE_TABLE_7();
                (col = sprLine[1]) ? linePtr7[1] = vdp->palette[col >> 1] :
                (col = charTable[ofs[1]],
                linePtr7[1] = MIX_COLOR(vdp->palette[col >> 4], vdp->palette[col & 0xf]));
                UPDATE_TABLE_7();
                (col = sprLine[2]) ? linePtr7[2] = vdp->palette[col >> 1] :
                (col = charTable[ofs[2]],
                linePtr7[2] = MIX_COLOR(vdp->palette[col >> 4], vdp->palette[col & 0xf]));
                UPDATE_TABLE_7();
                (col = sprLine[3]) ? linePtr7[3] = vdp->palette[col >> 1] :
                (col = charTable[ofs[3]],
                linePtr7[3] = MIX_COLOR(vdp->palette[col >> 4], vdp->palette[col & 0xf]));
                UPDATE_TABLE_7();
                (col = sprLine[4]) ? linePtr7[4] = vdp->palette[col >> 1] :
                (col = charTable[ofs[4]],
                linePtr7[4] = MIX_COLOR(vdp->palette[col >> 4], vdp->palette[col & 0xf]));
                UPDATE_TABLE_7();
                (col = sprLine[5]) ? linePtr7[5] = vdp->palette[col >> 1] :
                (col = charTable[ofs[5]],
                linePtr7[5] = MIX_COLOR(vdp->palette[col >> 4], vdp->palette[col & 0xf]));
                UPDATE_TABLE_7();
                (col = sprLine[6]) ? linePtr7[6] = vdp->palette[col >> 1] :
                (col = charTable[ofs[6]],
                linePtr7[6] = MIX_COLOR(vdp->palette[col >> 4], vdp->palette[col & 0xf]));
                UPDATE_TABLE_7();
                (col = sprLine[7]) ? linePtr7[7] = vdp->palette[col >> 1] :
                (col = charTable[ofs[7]],
                linePtr7[7] = MIX_COLOR(vdp->palette[col >> 4], vdp->palette[col & 0xf]));
                UPDATE_TABLE_7();
            }
            sprLine += 8;

            linePtr7 += 8;
            charTable += ofs[8];
            X++;
        }
    }    
    if (rightBorder) {
        colorSpritesLine(vdp, Y, 0);
        RefreshRightBorder(vdp, Y, vdp->palette[vdp->BGColor], 0, 0);
    }
}

#else

static void RefreshLine6(VDP* vdp, int Y, int X, int X2)
{
    VdpLineState* st = &vdp->render.line6;
    Pixel* linePtr6   = st->linePtr;
    int*   jump       = st->jump;
    int    hScroll512 = st->hScroll512;
    int    scroll     = st->scroll;
    int    page       = st->page;
    UInt8* charTable  = st->charTable;
    UInt8* sprLine    = st->sprLine;
    int col;
    int rightBorder;

    if (X == -1) {
        X++;
        linePtr6 = RefreshBorder6(vdp, Y, vdp->palette[(vdp->BGColor >> 2) & 0x03], vdp->palette[vdp->BGColor & 0x03], 1, 0);
        sprLine   = getSpritesLine(vdp, Y);

        if (linePtr6 == NULL) {
            goto done;
        }

        hScroll512 = vdpHScroll512(vdp);
        scroll     = vdpHScroll(vdp);
        jump       = jumpTable + hScroll512 * 2;
        page    = (vdp->chrTabBase / 0x8000) & 1;

        charTable = vdp->vramDisp + vdpBitmapLine(vdp, Y) + scroll / 2;

        if (hScroll512) {
            if (scroll & 0x100) charTable += jump[page ^= 1];
            if (vdp->chrTabBase & (1 << 15)) charTable += jump[page ^= 1] + 128;
        }
    }

    if (linePtr6 == NULL || X2 <= 0) {
        goto done;
    }

#define BRK_6 24
    if (!vdp->reScroll && X < BRK_6 && X2 >= BRK_6) colorSpritesLine(vdp, Y, 1);

    rightBorder = X2 == 33;
    if (rightBorder) {
        X2--;
    }

    if (!vdp->screenOn || !vdp->drawArea) {
        Pixel bgColor1 = vdp->palette[(vdp->BGColor >> 2) & 0x03];
        Pixel bgColor2 = vdp->palette[vdp->BGColor & 0x03];
        while (X < X2) {
            linePtr6[ 0] = bgColor1;
            linePtr6[ 1] = bgColor2;
            linePtr6[ 2] = bgColor1;
            linePtr6[ 3] = bgColor2;
            linePtr6[ 4] = bgColor1;
            linePtr6[ 5] = bgColor2;
            linePtr6[ 6] = bgColor1;
            linePtr6[ 7] = bgColor2;
            linePtr6[ 8] = bgColor1;
            linePtr6[ 9] = bgColor2;
            linePtr6[10] = bgColor1;
            linePtr6[11] = bgColor2;
            linePtr6[12] = bgColor1;
            linePtr6[13] = bgColor2;
            linePtr6[14] = bgColor1;
            linePtr6[15] = bgColor2;
            linePtr6 += 16; 
            X++;
        }
    }
    else {
        if (X == 0) {
            vdp->render.sprEndDot = 256;
        }
        if (X == 0 && vdpIsEdgeMasked(vdp->vdpRegs)) {
            Pixel bgColor = vdp->palette[vdp->BGColor & 0x03];
            linePtr6[0]  = linePtr6[1]  = bgColor; 
            linePtr6[2]  = linePtr6[3]  = bgColor; 
            linePtr6[4]  = linePtr6[5]  = bgColor; 
            linePtr6[6]  = linePtr6[7]  = bgColor; 
            linePtr6[8]  = linePtr6[9]  = bgColor; 
            linePtr6[10] = linePtr6[11] = bgColor; 
            linePtr6[12] = linePtr6[13] = bgColor; 
            linePtr6[14] = linePtr6[15] = bgColor; 
            UPDATE_TABLE_6(); UPDATE_TABLE_6(); UPDATE_TABLE_6(); UPDATE_TABLE_6();
            UPDATE_TABLE_6(); UPDATE_TABLE_6(); UPDATE_TABLE_6(); UPDATE_TABLE_6();
            sprLine += sprLine != NULL ? 8 : 0; 
            linePtr6 += 16; 
            charTable += 4;
            X++;
            vdp->render.sprFirstDot = 8;
        }

        linePtr6[ 0] = vdp->palette[(col = sprLine[0] >> 3) ? (col >> 1) & 3 : (charTable[0] >> 2) & 3];

        while (X < X2) {
            if (scroll & 1) {
                linePtr6[ 0] = vdp->palette[(col = sprLine[0] >> 3) ? (col >> 1) & 3 : (charTable[0] >> 2) & 3];
                linePtr6[ 1] = vdp->palette[(col = sprLine[0]  & 7) ? (col >> 1) & 3 : (charTable[0] >> 0) & 3]; UPDATE_TABLE_6();
                linePtr6[ 2] = vdp->palette[(col = sprLine[1] >> 3) ? (col >> 1) & 3 : (charTable[1] >> 6) & 3];
                linePtr6[ 3] = vdp->palette[(col = sprLine[1]  & 7) ? (col >> 1) & 3 : (charTable[1] >> 4) & 3]; UPDATE_TABLE_6();
                linePtr6[ 4] = vdp->palette[(col = sprLine[2] >> 3) ? (col >> 1) & 3 : (charTable[1] >> 2) & 3];
                linePtr6[ 5] = vdp->palette[(col = sprLine[2]  & 7) ? (col >> 1) & 3 : (charTable[1] >> 0) & 3]; UPDATE_TABLE_6();
                linePtr6[ 6] = vdp->palette[(col = sprLine[3] >> 3) ? (col >> 1) & 3 : (charTable[2] >> 6) & 3];
                linePtr6[ 7] = vdp->palette[(col = sprLine[3]  & 7) ? (col >> 1) & 3 : (charTable[2] >> 4) & 3]; UPDATE_TABLE_6();
                linePtr6[ 8] = vdp->palette[(col = sprLine[4] >> 3) ? (col >> 1) & 3 : (charTable[2] >> 2) & 3];
                linePtr6[ 9] = vdp->palette[(col = sprLine[4]  & 7) ? (col >> 1) & 3 : (charTable[2] >> 0) & 3]; UPDATE_TABLE_6();
                linePtr6[10] = vdp->palette[(col = sprLine[5] >> 3) ? (col >> 1) & 3 : (charTable[3] >> 6) & 3];
                linePtr6[11] = vdp->palette[(col = sprLine[5]  & 7) ? (col >> 1) & 3 : (charTable[3] >> 4) & 3]; UPDATE_TABLE_6();
                linePtr6[12] = vdp->palette[(col = sprLine[6] >> 3) ? (col >> 1) & 3 : (charTable[3] >> 2) & 3];
                linePtr6[13] = vdp->palette[(col = sprLine[6]  & 7) ? (col >> 1) & 3 : (charTable[3] >> 0) & 3]; UPDATE_TABLE_6();
                linePtr6[14] = vdp->palette[(col = sprLine[7] >> 3) ? (col >> 1) & 3 : (charTable[4] >> 6) & 3];
                linePtr6[15] = vdp->palette[(col = sprLine[7]  & 7) ? (col >> 1) & 3 : (charTable[4] >> 4) & 3]; UPDATE_TABLE_6();
            }
            else {
                linePtr6[ 0] = vdp->palette[(col = sprLine[0] >> 3) ? (col >> 1) & 3 : (charTable[0] >> 6) & 3];
                linePtr6[ 1] = vdp->palette[(col = sprLine[0]  & 7) ? (col >> 1) & 3 : (charTable[0] >> 4) & 3]; UPDATE_TABLE_6();
                linePtr6[ 2] = vdp->palette[(col = sprLine[1] >> 3) ? (col >> 1) & 3 : (charTable[0] >> 2) & 3];
                linePtr6[ 3] = vdp->palette[(col = sprLine[1]  & 7) ? (col >> 1) & 3 : (charTable[0] >> 0) & 3]; UPDATE_TABLE_6();
                linePtr6[ 4] = vdp->palette[(col = sprLine[2] >> 3) ? (col >> 1) & 3 : (charTable[1] >> 6) & 3];
                linePtr6[ 5] = vdp->palette[(col = sprLine[2]  & 7) ? (col >> 1) & 3 : (charTable[1] >> 4) & 3]; UPDATE_TABLE_6();
                linePtr6[ 6] = vdp->palette[(col = sprLine[3] >> 3) ? (col >> 1) & 3 : (charTable[1] >> 2) & 3];
                linePtr6[ 7] = vdp->palette[(col = sprLine[3]  & 7) ? (col >> 1) & 3 : (charTable[1] >> 0) & 3]; UPDATE_TABLE_6();
                linePtr6[ 8] = vdp->palette[(col = sprLine[4] >> 3) ? (col >> 1) & 3 : (charTable[2] >> 6) & 3];
                linePtr6[ 9] = vdp->palette[(col = sprLine[4]  & 7) ? (col >> 1) & 3 : (charTable[2] >> 4) & 3]; UPDATE_TABLE_6();
                linePtr6[10] = vdp->palette[(col = sprLine[5] >> 3) ? (col >> 1) & 3 : (charTable[2] >> 2) & 3];
                linePtr6[11] = vdp->palette[(col = sprLine[5]  & 7) ? (col >> 1) & 3 : (charTable[2] >> 0) & 3]; UPDATE_TABLE_6();
                linePtr6[12] = vdp->palette[(col = sprLine[6] >> 3) ? (col >> 1) & 3 : (charTable[3] >> 6) & 3];
                linePtr6[13] = vdp->palette[(col = sprLine[6]  & 7) ? (col >> 1) & 3 : (charTable[3] >> 4) & 3]; UPDATE_TABLE_6();
                linePtr6[14] = vdp->palette[(col = sprLine[7] >> 3) ? (col >> 1) & 3 : (charTable[3] >> 2) & 3];
                linePtr6[15] = vdp->palette[(col = sprLine[7]  & 7) ? (col >> 1) & 3 : (charTable[3] >> 0) & 3]; UPDATE_TABLE_6();
            }
            sprLine += 8; 

            linePtr6 += 16; 
            charTable += 4;
            X++;
        }
    }
    if (rightBorder) {
//        colorSpritesLine(vdp, Y, 1);
        RefreshRightBorder6(vdp, Y, vdp->palette[(vdp->BGColor >> 2) & 0x03], vdp->palette[vdp->BGColor & 0x03]);
    }
done:
    st->linePtr    = linePtr6;
    st->jump       = jump;
    st->hScroll512 = hScroll512;
    st->scroll     = scroll;
    st->page       = page;
    st->charTable  = charTable;
    st->sprLine    = sprLine;
}

static void RefreshLine7(VDP* vdp, int Y, int X, int X2)
{
    VdpLineState* st = &vdp->render.line7;
    Pixel* linePtr7   = st->linePtr;
    UInt8* charTable  = st->charTable;
    UInt8* sprLine    = st->sprLine;
    int    hScroll512 = st->hScroll512;
    int    page       = st->page;
    int*   jump       = st->jump;
    int    scroll     = st->scroll;
    int    vscroll    = st->vscroll;
    int    chrTabO    = st->chrTabO;
    int    pairStep   = st->pairStep;
    int*   ofs        = st->ofs;
    int col;
    int rightBorder;

    if (X == -1) {
        X++;
        linePtr7 = RefreshBorder(vdp, Y, vdp->palette[vdp->BGColor], 1, 0);
        sprLine = getSpritesLine(vdp, Y);

        if (linePtr7 == NULL) {
            goto done;
        }

        hScroll512 = vdpHScroll512(vdp);
        jump       = jumpTable + hScroll512 * 2;
        page    = (vdp->chrTabBase / 0x8000) & 1;
        scroll     = vdpHScroll(vdp);
        vscroll    = vdpVScroll(vdp);
        chrTabO    = vdp->chrTabBase;
        pairStep   = vdpBitmapBytes(vdp, ofs);

        charTable = vdp->vramDisp + vdpBitmapLine(vdp, Y) + scroll / 2 * pairStep;


        if (hScroll512) {
            if (scroll & 0x100) charTable += jump[page ^= 1] * pairStep;
            if (vdp->chrTabBase & (1 << 15)) charTable += (jump[page ^= 1] + 128) * pairStep;
        }
    }

    if (linePtr7 == NULL || X2 <= 0) {
        goto done;
    }

#define BRK_7 24
    if (!vdp->reScroll && X < BRK_7 && X2 >= BRK_7) colorSpritesLine(vdp, Y, 0);

    rightBorder = X2 == 33;
    if (rightBorder) {
        X2--;
    }

    if (!vdp->screenOn || !vdp->drawArea) {
        Pixel bgColor = vdp->palette[vdp->BGColor];
        while (X < X2) {
            linePtr7[0] = bgColor;
            linePtr7[1] = bgColor;
            linePtr7[2] = bgColor;
            linePtr7[3] = bgColor;
            linePtr7[4] = bgColor;
            linePtr7[5] = bgColor;
            linePtr7[6] = bgColor;
            linePtr7[7] = bgColor;
            linePtr7[8] = bgColor;
            linePtr7[9] = bgColor;
            linePtr7[10] = bgColor;
            linePtr7[11] = bgColor;
            linePtr7[12] = bgColor;
            linePtr7[13] = bgColor;
            linePtr7[14] = bgColor;
            linePtr7[15] = bgColor;
            linePtr7 += 16; 
            X++;
        }
    }
    else {
        if (X == 0) {
            vdp->render.sprEndDot = 256;
        }
        // Update vscroll if needed
        if (vscroll != vdpVScroll(vdp) || chrTabO != vdp->chrTabBase) {
            scroll  = vdpScrollInLine(vdp, vdpHScroll(vdp) + X * 8, hScroll512 ? 0x1ff : 0xff);
            page = (vdp->chrTabBase / 0x8000) & 1;
            jump    = jumpTable + hScroll512 * 2;
            vscroll = vdpVScroll(vdp);
            chrTabO  = vdp->chrTabBase;

            pairStep = vdpBitmapBytes(vdp, ofs);

            charTable = vdp->vramDisp + vdpBitmapLine(vdp, Y) + scroll / 2 * pairStep;

            if (hScroll512) {
                if (scroll & 0x100) charTable += jump[page ^= 1] * pairStep;
                if (vdp->chrTabBase & (1 << 15)) charTable += (jump[page ^= 1] + 128) * pairStep;
            }
        }

        if (X == 0 && vdpIsEdgeMasked(vdp->vdpRegs)) {
            Pixel bgColor = vdp->palette[vdp->BGColor];
            linePtr7[0]  = linePtr7[1]  = bgColor;
            linePtr7[2]  = linePtr7[3]  = bgColor;
            linePtr7[4]  = linePtr7[5]  = bgColor;
            linePtr7[6]  = linePtr7[7]  = bgColor;
            linePtr7[8]  = linePtr7[9]  = bgColor;
            linePtr7[10] = linePtr7[11] = bgColor;
            linePtr7[12] = linePtr7[13] = bgColor;
            linePtr7[14] = linePtr7[15] = bgColor;
            UPDATE_TABLE_7(); UPDATE_TABLE_7(); UPDATE_TABLE_7(); UPDATE_TABLE_7();
            UPDATE_TABLE_7(); UPDATE_TABLE_7(); UPDATE_TABLE_7(); UPDATE_TABLE_7();
            sprLine   += sprLine != NULL ? 8 : 0;
            linePtr7 += 16;
            charTable += ofs[8];
            X++;
            vdp->render.sprFirstDot = 8;
        }

        if (X == 0 && vdp->screenOn && vdp->drawArea) {
            Pixel bgColor = vdp->palette[vdp->BGColor];
            int i = scroll & 7;
            int j;

            for (j = 0; j < i; j++) {
                if ((j ^ i) & 1) charTable += pairStep;
                (col = sprLine[0]) ? linePtr7[0] = linePtr7[1] = vdp->palette[col >> 1] :
                                     (linePtr7[0] = linePtr7[1] = bgColor);
                UPDATE_TABLE_7();
                sprLine++;
                linePtr7 += 2;
            }

            for (;j < 8; j++) {
                if ((j ^ i) & 1) {
                    (col = sprLine[0]) ? linePtr7[0]  = linePtr7[1]  = vdp->palette[col >> 1] :
                    (col = charTable[ofs[1]],
                    linePtr7[0]  = vdp->palette[col >> 4],
                    linePtr7[1]  = vdp->palette[col & 0xf]);
                    UPDATE_TABLE_7();
                    charTable += pairStep;
                }
                else {
                    (col = sprLine[0]) ? linePtr7[0]  = linePtr7[1]  = vdp->palette[col >> 1] :
                    (col = charTable[ofs[0]],
                    linePtr7[0]  = vdp->palette[col >> 4],
                    linePtr7[1]  = vdp->palette[col & 0xf]);
                    UPDATE_TABLE_7();
                }
                sprLine++;
                linePtr7 += 2;
            }
            X++;
        }
        
        while (X < X2) {
            if (scroll & 1) {
                (col = sprLine[0]) ? linePtr7[0]  = linePtr7[1]  = vdp->palette[col >> 1] : 
                (col = charTable[ofs[1]], 
                linePtr7[0]  = vdp->palette[col >> 4],
                linePtr7[1]  = vdp->palette[col & 0xf]);
                UPDATE_TABLE_7();
                (col = sprLine[1]) ? linePtr7[2]  = linePtr7[3]  = vdp->palette[col >> 1] :
                (col = charTable[ofs[2]],  
                linePtr7[2]  = vdp->palette[col >> 4],
                linePtr7[3]  = vdp->palette[col & 0xf]); 
                UPDATE_TABLE_7();
                (col = sprLine[2]) ? linePtr7[4]  = linePtr7[5]  = vdp->palette[col >> 1] : 
                (col = charTable[ofs[3]],
                linePtr7[4]  = vdp->palette[col >> 4],
                linePtr7[5]  = vdp->palette[col & 0xf]);
                UPDATE_TABLE_7();
                (col = sprLine[3]) ? linePtr7[6]  = linePtr7[7]  = vdp->palette[col >> 1] : 
                (col = charTable[ofs[4]],   
                linePtr7[6]  = vdp->palette[col >> 4],
                linePtr7[7]  = vdp->palette[col & 0xf]); 
                UPDATE_TABLE_7();
                (col = sprLine[4]) ? linePtr7[8]  = linePtr7[9]  = vdp->palette[col >> 1] :
                (col = charTable[ofs[5]], 
                linePtr7[8]  = vdp->palette[col >> 4], 
                linePtr7[9]  = vdp->palette[col & 0xf]);
                UPDATE_TABLE_7();
                (col = sprLine[5]) ? linePtr7[10] = linePtr7[11] = vdp->palette[col >> 1] : 
                (col = charTable[ofs[6]],      
                linePtr7[10] = vdp->palette[col >> 4],
                linePtr7[11] = vdp->palette[col & 0xf]); 
                UPDATE_TABLE_7();
                (col = sprLine[6]) ? linePtr7[12] = linePtr7[13] = vdp->palette[col >> 1] : 
                (col = charTable[ofs[7]], 
                linePtr7[12] = vdp->palette[col >> 4], 
                linePtr7[13] = vdp->palette[col & 0xf]);
                UPDATE_TABLE_7();
                (col = sprLine[7]) ? linePtr7[14] = linePtr7[15] = vdp->palette[col >> 1] : 
                (col = charTable[ofs[8]],  
                linePtr7[14] = vdp->palette[col >> 4], 
                linePtr7[15] = vdp->palette[col & 0xf]); 
                UPDATE_TABLE_7();
            }
            else {
                (col = sprLine[0]) ? linePtr7[0]  = linePtr7[1]  = vdp->palette[col >> 1] : 
                (col = charTable[ofs[0]],      
                linePtr7[0]  = vdp->palette[col >> 4],
                linePtr7[1]  = vdp->palette[col & 0xf]);
                UPDATE_TABLE_7();
                (col = sprLine[1]) ? linePtr7[2]  = linePtr7[3]  = vdp->palette[col >> 1] : 
                (col = charTable[ofs[1]], 
                linePtr7[2]  = vdp->palette[col >> 4],
                linePtr7[3]  = vdp->palette[col & 0xf]);
                UPDATE_TABLE_7();
                (col = sprLine[2]) ? linePtr7[4]  = linePtr7[5]  = vdp->palette[col >> 1] :
                (col = charTable[ofs[2]],    
                linePtr7[4]  = vdp->palette[col >> 4], 
                linePtr7[5]  = vdp->palette[col & 0xf]);
                UPDATE_TABLE_7();
                (col = sprLine[3]) ? linePtr7[6]  = linePtr7[7]  = vdp->palette[col >> 1] :
                (col = charTable[ofs[3]],
                linePtr7[6]  = vdp->palette[col >> 4], 
                linePtr7[7]  = vdp->palette[col & 0xf]);
                UPDATE_TABLE_7();
                (col = sprLine[4]) ? linePtr7[8]  = linePtr7[9]  = vdp->palette[col >> 1] : 
                (col = charTable[ofs[4]],      
                linePtr7[8]  = vdp->palette[col >> 4], 
                linePtr7[9]  = vdp->palette[col & 0xf]); 
                UPDATE_TABLE_7();
                (col = sprLine[5]) ? linePtr7[10] = linePtr7[11] = vdp->palette[col >> 1] :
                (col = charTable[ofs[5]], 
                linePtr7[10] = vdp->palette[col >> 4], 
                linePtr7[11] = vdp->palette[col & 0xf]); 
                UPDATE_TABLE_7();
                (col = sprLine[6]) ? linePtr7[12] = linePtr7[13] = vdp->palette[col >> 1] : 
                (col = charTable[ofs[6]],   
                linePtr7[12] = vdp->palette[col >> 4], 
                linePtr7[13] = vdp->palette[col & 0xf]); 
                UPDATE_TABLE_7();
                (col = sprLine[7]) ? linePtr7[14] = linePtr7[15] = vdp->palette[col >> 1] : 
                (col = charTable[ofs[7]], 
                linePtr7[14] = vdp->palette[col >> 4], 
                linePtr7[15] = vdp->palette[col & 0xf]); 
                UPDATE_TABLE_7();
            }
            sprLine += 8; 

            linePtr7 += 16; 
            charTable += ofs[8];
            X++;
        }
    }    
    if (rightBorder) {
//        colorSpritesLine(vdp, Y, 0);
        RefreshRightBorder(vdp, Y, vdp->palette[vdp->BGColor], 1, 0);
    }
done:
    st->linePtr    = linePtr7;
    st->charTable  = charTable;
    st->sprLine    = sprLine;
    st->hScroll512 = hScroll512;
    st->page       = page;
    st->jump       = jump;
    st->scroll     = scroll;
    st->vscroll    = vscroll;
    st->chrTabO    = chrTabO;
    st->pairStep   = pairStep;
}

#endif

static void RefreshLine8(VDP* vdp, int Y, int X, int X2)
{
    VdpLineState* st = &vdp->render.line8;
    Pixel* linePtr8   = st->linePtr;
    UInt8* charTable  = st->charTable;
    UInt8* sprLine    = st->sprLine;
    int    hScroll    = st->hScroll;
    int    hScroll512 = st->hScroll512;
    int*   jump       = st->jump;
    int    page       = st->page;
    int    scroll     = st->scroll;
    int    vscroll    = st->vscroll;
    int    chrTabO    = st->chrTabO;
    int    pairStep   = st->pairStep;
    int*   ofs        = st->ofs;
    Pixel* pal256 = vdpIsExtPalette(vdp) ? vdp->paletteExt : vdp->paletteFixed;
    /* EPAL takes sprite colours from palette RAM instead of the fixed table. */
    Pixel* palSpr = vdpIsExtPalette(vdp) ? vdp->paletteExt : vdp->paletteSprite8;
    int col;
    int rightBorder;

    if (X == -1) {
        X++;
        linePtr8 = RefreshBorder(vdp, Y, pal256[vdp->vdpRegs[7]], 0, 0);
        sprLine = getSpritesLine(vdp, Y);

        if (linePtr8 == NULL) {
            goto done;
        }

        hScroll    = vdpHScroll(vdp);
        hScroll512 = vdpHScroll512(vdp);
        jump       = jumpTable + hScroll512 * 2;
        page    = (vdp->chrTabBase / 0x8000) & 1;
        scroll     = hScroll;
        vscroll    = vdpVScroll(vdp);
        chrTabO    = vdp->chrTabBase;
        pairStep   = vdpBitmapBytes(vdp, ofs);

        charTable = vdp->vramDisp + vdpBitmapLine(vdp, Y) + scroll / 2 * pairStep;

        if (hScroll512) {
            if (scroll & 0x100) charTable += jump[page ^= 1] * pairStep;
            if (vdp->chrTabBase & (1 << 15)) charTable += (jump[page ^= 1] + 128) * pairStep;
        }
    }

    if (linePtr8 == NULL || X2 <= 0) {
        goto done;
    }

#define BRK_8 24
    if (!vdp->reScroll && X < BRK_8 && X2 >= BRK_8) colorSpritesLine(vdp, Y, 0);

    rightBorder = X2 == 33;
    if (rightBorder) {
        X2--;
    }

    if (!vdp->screenOn || !vdp->drawArea) {
        Pixel bgColor = pal256[vdp->vdpRegs[7]];
        while (X < X2) {
            linePtr8[0] = bgColor;
            linePtr8[1] = bgColor;
            linePtr8[2] = bgColor;
            linePtr8[3] = bgColor;
            linePtr8[4] = bgColor;
            linePtr8[5] = bgColor;
            linePtr8[6] = bgColor;
            linePtr8[7] = bgColor;
            linePtr8 += 8; 
            X++;
        }
    }
    else {
        if (X == 0) {
            vdp->render.sprEndDot = 256;
        }
        // Update vscroll if needed
        if (vscroll != vdpVScroll(vdp) || chrTabO != vdp->chrTabBase) {
            scroll = vdpScrollInLine(vdp, vdpHScroll(vdp) + X * 8, hScroll512 ? 0x1ff : 0xff);
            page   = (vdp->chrTabBase / 0x8000) & 1;
            jump   = jumpTable + hScroll512 * 2;
            vscroll = vdpVScroll(vdp);
            chrTabO = vdp->chrTabBase;

            pairStep = vdpBitmapBytes(vdp, ofs);

            charTable = vdp->vramDisp + vdpBitmapLine(vdp, Y) + scroll / 2 * pairStep;

            if (hScroll512) {
                if (scroll & 0x100) charTable += jump[page ^= 1] * pairStep;
                if (vdp->chrTabBase & (1 << 15)) charTable += (jump[page ^= 1] + 128) * pairStep;
            }
        }

        if (X == 0 && vdpIsEdgeMasked(vdp->vdpRegs)) {
            Pixel bgColor = pal256[vdp->vdpRegs[7]];
            linePtr8[0] = bgColor;
            linePtr8[1] = bgColor;
            linePtr8[2] = bgColor;
            linePtr8[3] = bgColor;
            linePtr8[4] = bgColor;
            linePtr8[5] = bgColor;
            linePtr8[6] = bgColor;
            linePtr8[7] = bgColor;
            UPDATE_TABLE_8(); UPDATE_TABLE_8(); UPDATE_TABLE_8(); UPDATE_TABLE_8();
            UPDATE_TABLE_8(); UPDATE_TABLE_8(); UPDATE_TABLE_8(); UPDATE_TABLE_8();
            sprLine   += sprLine != NULL ? 8 : 0; 
            charTable += ofs[8];
            linePtr8 += 8; 
            X++; 
            vdp->render.sprFirstDot = 8;
        }

        while (X < X2) {
            if (scroll & 1) {
                col = sprLine[0]; linePtr8[0] = col ? palSpr[col >> 1] :
                pal256[charTable[ofs[1]]]; UPDATE_TABLE_8();
                col = sprLine[1]; linePtr8[1] = col ? palSpr[col >> 1] :
                pal256[charTable[ofs[2]]]; UPDATE_TABLE_8();
                col = sprLine[2]; linePtr8[2] = col ? palSpr[col >> 1] :
                pal256[charTable[ofs[3]]]; UPDATE_TABLE_8();
                col = sprLine[3]; linePtr8[3] = col ? palSpr[col >> 1] :
                pal256[charTable[ofs[4]]]; UPDATE_TABLE_8();
                col = sprLine[4]; linePtr8[4] = col ? palSpr[col >> 1] :
                pal256[charTable[ofs[5]]]; UPDATE_TABLE_8();
                col = sprLine[5]; linePtr8[5] = col ? palSpr[col >> 1] :
                pal256[charTable[ofs[6]]]; UPDATE_TABLE_8();
                col = sprLine[6]; linePtr8[6] = col ? palSpr[col >> 1] :
                pal256[charTable[ofs[7]]]; UPDATE_TABLE_8();
                col = sprLine[7]; linePtr8[7] = col ? palSpr[col >> 1] :
                pal256[charTable[ofs[8]]]; UPDATE_TABLE_8();
            }
            else {
                col = sprLine[0]; linePtr8[0] = col ? palSpr[col >> 1] :
                pal256[charTable[ofs[0]]]; UPDATE_TABLE_8();
                col = sprLine[1]; linePtr8[1] = col ? palSpr[col >> 1] :
                pal256[charTable[ofs[1]]]; UPDATE_TABLE_8();
                col = sprLine[2]; linePtr8[2] = col ? palSpr[col >> 1] :
                pal256[charTable[ofs[2]]]; UPDATE_TABLE_8();
                col = sprLine[3]; linePtr8[3] = col ? palSpr[col >> 1] :
                pal256[charTable[ofs[3]]]; UPDATE_TABLE_8();
                col = sprLine[4]; linePtr8[4] = col ? palSpr[col >> 1] :
                pal256[charTable[ofs[4]]]; UPDATE_TABLE_8();
                col = sprLine[5]; linePtr8[5] = col ? palSpr[col >> 1] :
                pal256[charTable[ofs[5]]]; UPDATE_TABLE_8();
                col = sprLine[6]; linePtr8[6] = col ? palSpr[col >> 1] :
                pal256[charTable[ofs[6]]]; UPDATE_TABLE_8();
                col = sprLine[7]; linePtr8[7] = col ? palSpr[col >> 1] :
                pal256[charTable[ofs[7]]]; UPDATE_TABLE_8();
            }
            sprLine += 8; 

            charTable += ofs[8]; linePtr8 += 8; X++;
        }
    }

    if (rightBorder) {
//        colorSpritesLine(vdp, Y, 0);
        RefreshRightBorder(vdp, Y, pal256[vdp->vdpRegs[7]], 0, 0);
    }
done:
    st->linePtr    = linePtr8;
    st->charTable  = charTable;
    st->sprLine    = sprLine;
    st->hScroll    = hScroll;
    st->hScroll512 = hScroll512;
    st->jump       = jump;
    st->page       = page;
    st->scroll     = scroll;
    st->vscroll    = vscroll;
    st->chrTabO    = chrTabO;
    st->pairStep   = pairStep;
}

static void RefreshLine10(VDP* vdp, int Y, int X, int X2)
{
    VdpLineState* st = &vdp->render.line10;
    Pixel* linePtr10 = st->linePtr;
    UInt8* charTable = st->charTable;
    UInt8* sprLine = st->sprLine;
    int hScroll512 = st->hScroll512;
    int* jump = st->jump;
    int page = st->page;
    int scroll = st->scroll;
    int vscroll = st->vscroll;
    int hscroll = st->hscroll;
    int chrTabO = st->chrTabO;
    int pairStep = st->pairStep;
    int* ofs = st->ofs;
    /* A dot flagged as colour takes its index from the whole byte once the
    ** extended palette is on, and from four bits of it otherwise. */
    Pixel* yaePal  = vdpIsExtPalette(vdp) ? vdp->paletteExt : vdp->palette;
    int    yaeShift = vdpIsExtPalette(vdp) ? 0 : 4;
    int col;
    UInt8 t0, t1, t2, t3;
    int y, J, K;
    int rightBorder;

    if (X == -1) {
        X++;
        linePtr10 = RefreshBorder(vdp, Y, vdpBackdropYjk(vdp), 0, 0);
        sprLine = getSpritesLine(vdp, Y);

        if (linePtr10 == NULL) {
            goto done;
        }

        hScroll512 = vdpHScroll512(vdp);
        jump       = jumpTable + hScroll512 * 2;
        page    = (vdp->chrTabBase / 0x8000) & 1;
        hscroll    = vdpHScroll(vdp);
        scroll     = hscroll & ~3;
        vscroll    = vdpVScroll(vdp);
        chrTabO    = vdp->chrTabBase;
        pairStep   = vdpBitmapBytes(vdp, ofs);

        charTable = vdp->vramDisp + vdpBitmapLine(vdp, Y) + scroll / 2 * pairStep;

        if (hScroll512) {
            if (scroll & 0x100) charTable += jump[page ^= 1] * pairStep;
            if (vdp->chrTabBase & (1 << 15)) charTable += (jump[page ^= 1] + 128) * pairStep;
        }
    }

    if (linePtr10 == NULL || X2 <= 0) {
        goto done;
    }

#define BRK_10 24
    if (!vdp->reScroll && X < BRK_10 && X2 >= BRK_10) colorSpritesLine(vdp, Y, 0);

rightBorder = X2 == 33;
    if (rightBorder) {
        X2--;
    }

    if (!vdp->screenOn || !vdp->drawArea) {
        Pixel bgColor = vdpBackdropYjk(vdp);
        while (X < X2) {
            linePtr10[0] = bgColor;
            linePtr10[1] = bgColor;
            linePtr10[2] = bgColor;
            linePtr10[3] = bgColor;
            linePtr10[4] = bgColor;
            linePtr10[5] = bgColor;
            linePtr10[6] = bgColor;
            linePtr10[7] = bgColor;
            linePtr10 += 8; 
            X++;
        }
    }
    else {
        // Update vscroll if needed
        if (vscroll != vdpVScroll(vdp) || chrTabO != vdp->chrTabBase) {
            hscroll = vdpHScroll(vdp);
            scroll = (hscroll & ~3) + X * 8;
            page   = (vdp->chrTabBase / 0x8000) & 1;
            jump   = jumpTable + hScroll512 * 2;
            /* Past X = 0 the column includes the four dots read at X = 0. */
            if (vdpIsV9968(vdp)) {
                scroll = (scroll + (X ? 4 : 0)) & (hScroll512 ? 0x1ff : 0xff);
            }
            vscroll = vdpVScroll(vdp);
            chrTabO  = vdp->chrTabBase;

            pairStep = vdpBitmapBytes(vdp, ofs);

            charTable = vdp->vramDisp + vdpBitmapLine(vdp, Y) + scroll / 2 * pairStep;
            if (!vdpIsV9968(vdp)) {
                charTable += ofs[4];
            }

            if (hScroll512) {
                if (scroll & 0x100) charTable += jump[page ^= 1] * pairStep;
                if (vdp->chrTabBase & (1 << 15)) charTable += (jump[page ^= 1] + 128) * pairStep;
            }
        }

        if (X == 0) {
            if (vdpIsEdgeMasked(vdp->vdpRegs)) {
                Pixel bgColor = vdpBackdropYjk(vdp);
                linePtr10[0] = bgColor;
                linePtr10[1] = bgColor;
                linePtr10[2] = bgColor;
                linePtr10[3] = bgColor;
                linePtr10[4] = bgColor;
                linePtr10[5] = bgColor;
                linePtr10[6] = bgColor;
                linePtr10[7] = bgColor;
                UPDATE_TABLE_10(); UPDATE_TABLE_10(); UPDATE_TABLE_10(); UPDATE_TABLE_10();
                UPDATE_TABLE_10(); UPDATE_TABLE_10(); UPDATE_TABLE_10(); UPDATE_TABLE_10();
                sprLine   += sprLine != NULL ? 8 : 0; 
                charTable += ofs[8]; 
                linePtr10 += 8;
                X++; 
                vdp->render.sprFirstDot = 8;
            }

            t0 = charTable[ofs[0]];              UPDATE_TABLE_10();
            t1 = charTable[ofs[1]];   UPDATE_TABLE_10();
            t2 = charTable[ofs[2]];              UPDATE_TABLE_10();
            t3 = charTable[ofs[3]]; UPDATE_TABLE_10();


            K=(t0 & 0x07) | ((t1 & 0x07) << 3);
            J=(t2 & 0x07) | ((t3 & 0x07) << 3);

            if (vdp->screenOn && vdp->drawArea) {
                vdp->render.sprShift = hscroll & 3;
                vdp->render.sprEndDot = 256;
                switch (hscroll & 3) {
                case 0:
                    col = sprLine[0]; y = t0 >> 3; *linePtr10++ = col ? vdp->palette[col >> 1] : y & 1 ? yaePal[t0 >> yaeShift] : vdp->yjkColor[y][J][K];
                case 1:
                    col = sprLine[1]; y = t1 >> 3; *linePtr10++ = col ? vdp->palette[col >> 1] : y & 1 ? yaePal[t1 >> yaeShift] : vdp->yjkColor[y][J][K];
                case 2:
                    col = sprLine[2]; y = t2 >> 3; *linePtr10++ = col ? vdp->palette[col >> 1] : y & 1 ? yaePal[t2 >> yaeShift] : vdp->yjkColor[y][J][K];
                case 3:
                    col = sprLine[3]; y = t3 >> 3; *linePtr10++ = col ? vdp->palette[col >> 1] : y & 1 ? yaePal[t3 >> yaeShift] : vdp->yjkColor[y][J][K];
                }
                sprLine += 4;
                charTable += ofs[4];
            }
        }
        while (X < X2) {
            t0 = charTable[ofs[0]];              UPDATE_TABLE_10();
            t1 = charTable[ofs[1]];   UPDATE_TABLE_10();
            t2 = charTable[ofs[2]];              UPDATE_TABLE_10();
            t3 = charTable[ofs[3]]; UPDATE_TABLE_10();

            K=(t0 & 0x07) | ((t1 & 0x07) << 3);
            J=(t2 & 0x07) | ((t3 & 0x07) << 3);

            col = sprLine[0]; y = t0 >> 3; linePtr10[0] = col ? vdp->palette[col >> 1] : y & 1 ? yaePal[t0 >> yaeShift] : vdp->yjkColor[y][J][K];
            col = sprLine[1]; y = t1 >> 3; linePtr10[1] = col ? vdp->palette[col >> 1] : y & 1 ? yaePal[t1 >> yaeShift] : vdp->yjkColor[y][J][K];
            col = sprLine[2]; y = t2 >> 3; linePtr10[2] = col ? vdp->palette[col >> 1] : y & 1 ? yaePal[t2 >> yaeShift] : vdp->yjkColor[y][J][K];
            col = sprLine[3]; y = t3 >> 3; linePtr10[3] = col ? vdp->palette[col >> 1] : y & 1 ? yaePal[t3 >> yaeShift] : vdp->yjkColor[y][J][K];

            t0 = charTable[ofs[4]];        UPDATE_TABLE_10();
            t1 = charTable[ofs[5]];  UPDATE_TABLE_10();
            t2 = charTable[ofs[6]];        UPDATE_TABLE_10();
            t3 = charTable[ofs[7]];  UPDATE_TABLE_10();

            K=(t0 & 0x07) | ((t1 & 0x07) << 3);
            J=(t2 & 0x07) | ((t3 & 0x07) << 3);

            if (X == 31) {
                switch (hscroll & 3) {
                case 3:
                    y = t2 >> 3; col = sprLine[6]; linePtr10[6] = col ? vdp->palette[col >> 1] : y & 1 ? yaePal[t2 >> yaeShift] : vdp->yjkColor[y][J][K];
                case 2:
                    y = t1 >> 3; col = sprLine[5]; linePtr10[5] = col ? vdp->palette[col >> 1] : y & 1 ? yaePal[t1 >> yaeShift] : vdp->yjkColor[y][J][K];
                case 1:
                    y = t0 >> 3; col = sprLine[4]; linePtr10[4] = col ? vdp->palette[col >> 1] : y & 1 ? yaePal[t0 >> yaeShift] : vdp->yjkColor[y][J][K];
                }
            }
            else {
                col = sprLine[4]; y = t0 >> 3; linePtr10[4] = col ? vdp->palette[col >> 1] : y & 1 ? yaePal[t0 >> yaeShift] : vdp->yjkColor[y][J][K];
                col = sprLine[5]; y = t1 >> 3; linePtr10[5] = col ? vdp->palette[col >> 1] : y & 1 ? yaePal[t1 >> yaeShift] : vdp->yjkColor[y][J][K];
                col = sprLine[6]; y = t2 >> 3; linePtr10[6] = col ? vdp->palette[col >> 1] : y & 1 ? yaePal[t2 >> yaeShift] : vdp->yjkColor[y][J][K];
                col = sprLine[7]; y = t3 >> 3; linePtr10[7] = col ? vdp->palette[col >> 1] : y & 1 ? yaePal[t3 >> yaeShift] : vdp->yjkColor[y][J][K];
                sprLine += 8; 
            }

            charTable += ofs[8]; linePtr10 += 8;
            X++;
        }
    }

    if (rightBorder) {
//        colorSpritesLine(vdp, Y, 0);
        RefreshRightBorder(vdp, Y, vdpBackdropYjk(vdp), 0, 0);
    }
done:
    st->linePtr    = linePtr10;
    st->charTable  = charTable;
    st->sprLine    = sprLine;
    st->hScroll512 = hScroll512;
    st->jump       = jump;
    st->page       = page;
    st->scroll     = scroll;
    st->vscroll    = vscroll;
    st->hscroll    = hscroll;
    st->chrTabO    = chrTabO;
    st->pairStep   = pairStep;
}

static void RefreshLine12(VDP* vdp, int Y, int X, int X2)
{
    VdpLineState* st = &vdp->render.line12;
    Pixel* linePtr12 = st->linePtr;
    UInt8* charTable = st->charTable;
    UInt8* sprLine = st->sprLine;
    int hScroll512 = st->hScroll512;
    int* jump = st->jump;
    int page = st->page;
    int scroll = st->scroll;
    int vscroll = st->vscroll;
    int hscroll = st->hscroll;
    int chrTabO = st->chrTabO;
    int pairStep = st->pairStep;
    int* ofs = st->ofs;
    int col;
    UInt8 t0, t1, t2, t3;
    int J, K;
    int rightBorder;

    if (X == -1) {
        X++;
        linePtr12 = RefreshBorder(vdp, Y, vdpBackdropYjk(vdp), 0, 0);
        sprLine = getSpritesLine(vdp, Y);

        if (linePtr12 == NULL) {
            goto done;
        }

        hScroll512 = vdpHScroll512(vdp);
        jump       = jumpTable + hScroll512 * 2;
        page    = (vdp->chrTabBase / 0x8000) & 1;
        hscroll    = vdpHScroll(vdp);
        scroll     = hscroll & ~3;
        vscroll    = vdpVScroll(vdp);
        chrTabO    = vdp->chrTabBase;
        pairStep   = vdpBitmapBytes(vdp, ofs);

        charTable = vdp->vramDisp + vdpBitmapLine(vdp, Y) + scroll / 2 * pairStep;

        if (hScroll512) {
            if (scroll & 0x100) charTable += jump[page ^= 1] * pairStep;
            if (vdp->chrTabBase & (1 << 15)) charTable += (jump[page ^= 1] + 128) * pairStep;
        }
    }

    if (linePtr12 == NULL || X2 <= 0) {
        goto done;
    }

#define BRK_12 24
    if (!vdp->reScroll && X < BRK_12 && X2 >= BRK_12) colorSpritesLine(vdp, Y, 0);

    rightBorder = X2 == 33;
    if (rightBorder) {
        X2--;
    }

    if (!vdp->screenOn || !vdp->drawArea) {
        Pixel bgColor = vdpBackdropYjk(vdp);
        while (X < X2) {
            linePtr12[0] = bgColor;
            linePtr12[1] = bgColor;
            linePtr12[2] = bgColor;
            linePtr12[3] = bgColor;
            linePtr12[4] = bgColor;
            linePtr12[5] = bgColor;
            linePtr12[6] = bgColor;
            linePtr12[7] = bgColor;
            linePtr12 += 8; 
            X++;
        }
    }
    else {
        // Update vscroll if needed
        if (vscroll != vdpVScroll(vdp) || chrTabO != vdp->chrTabBase) {
            hscroll = vdpHScroll(vdp);
            scroll = (hscroll & ~3) + X * 8;
            page   = (vdp->chrTabBase / 0x8000) & 1;
            jump   = jumpTable + hScroll512 * 2;
            /* Past X = 0 the column includes the four dots read at X = 0. */
            if (vdpIsV9968(vdp)) {
                scroll = (scroll + (X ? 4 : 0)) & (hScroll512 ? 0x1ff : 0xff);
            }
            vscroll = vdpVScroll(vdp);
            chrTabO  = vdp->chrTabBase;

            pairStep = vdpBitmapBytes(vdp, ofs);

            charTable = vdp->vramDisp + vdpBitmapLine(vdp, Y) + scroll / 2 * pairStep;
            if (!vdpIsV9968(vdp)) {
                charTable += ofs[4];
            }

            if (hScroll512) {
                if (scroll & 0x100) charTable += jump[page ^= 1] * pairStep;
                if (vdp->chrTabBase & (1 << 15)) charTable += (jump[page ^= 1] + 128) * pairStep;
            }
        }

        if (X == 0) {
            if (vdpIsEdgeMasked(vdp->vdpRegs)) {
                Pixel bgColor = vdpBackdropYjk(vdp);
                linePtr12[0] = bgColor;
                linePtr12[1] = bgColor;
                linePtr12[2] = bgColor;
                linePtr12[3] = bgColor;
                linePtr12[4] = bgColor;
                linePtr12[5] = bgColor;
                linePtr12[6] = bgColor;
                linePtr12[7] = bgColor;
                UPDATE_TABLE_12(); UPDATE_TABLE_12(); UPDATE_TABLE_12(); UPDATE_TABLE_12();
                UPDATE_TABLE_12(); UPDATE_TABLE_12(); UPDATE_TABLE_12(); UPDATE_TABLE_12();
                sprLine   += sprLine != NULL ? 8 : 0; 
                charTable += ofs[8]; 
                linePtr12 += 8;
                X++; 
                vdp->render.sprFirstDot = 8;
            }

            t0 = charTable[ofs[0]];              UPDATE_TABLE_12();
            t1 = charTable[ofs[1]];   UPDATE_TABLE_12();
            t2 = charTable[ofs[2]];              UPDATE_TABLE_12();
            t3 = charTable[ofs[3]]; UPDATE_TABLE_12();

            K=(t0 & 0x07) | ((t1 & 0x07) << 3);
            J=(t2 & 0x07) | ((t3 & 0x07) << 3);

            if (vdp->screenOn && vdp->drawArea) {
                vdp->render.sprShift = hscroll & 3;
                vdp->render.sprEndDot = 256;
                switch (hscroll & 3) {
                case 0:
                    col = sprLine[0]; *linePtr12++ = col ? vdp->palette[col >> 1] : vdp->yjkColor[t0 >> 3][J][K];
                case 1:
                    col = sprLine[1]; *linePtr12++ = col ? vdp->palette[col >> 1] : vdp->yjkColor[t1 >> 3][J][K];
                case 2:
                    col = sprLine[2]; *linePtr12++ = col ? vdp->palette[col >> 1] : vdp->yjkColor[t2 >> 3][J][K];
                case 3:
                    col = sprLine[3]; *linePtr12++ = col ? vdp->palette[col >> 1] : vdp->yjkColor[t3 >> 3][J][K];
                }
                sprLine += 4;
                charTable += ofs[4];
            }
        }

        while (X < X2) {
            t0 = charTable[ofs[0]];         UPDATE_TABLE_12();
            t1 = charTable[ofs[1]];   UPDATE_TABLE_12();
            t2 = charTable[ofs[2]];         UPDATE_TABLE_12();
            t3 = charTable[ofs[3]]; UPDATE_TABLE_12();

            K=(t0 & 0x07) | ((t1 & 0x07) << 3);
            J=(t2 & 0x07) | ((t3 & 0x07) << 3);

            col = sprLine[0]; linePtr12[0] = col ? vdp->palette[col >> 1] : vdp->yjkColor[t0 >> 3][J][K];
            col = sprLine[1]; linePtr12[1] = col ? vdp->palette[col >> 1] : vdp->yjkColor[t1 >> 3][J][K];
            col = sprLine[2]; linePtr12[2] = col ? vdp->palette[col >> 1] : vdp->yjkColor[t2 >> 3][J][K];
            col = sprLine[3]; linePtr12[3] = col ? vdp->palette[col >> 1] : vdp->yjkColor[t3 >> 3][J][K];

            t0 = charTable[ofs[4]];        UPDATE_TABLE_12();
            t1 = charTable[ofs[5]];  UPDATE_TABLE_12();
            t2 = charTable[ofs[6]];        UPDATE_TABLE_12();
            t3 = charTable[ofs[7]];  UPDATE_TABLE_12();

            K=(t0 & 0x07) | ((t1 & 0x07) << 3);
            J=(t2 & 0x07) | ((t3 & 0x07) << 3);

            if (X == 31) {
                switch (hscroll & 3) {
                case 3:
                    col = sprLine[6]; linePtr12[6] = col ? vdp->palette[col >> 1] : vdp->yjkColor[t2 >> 3][J][K];
                case 2:
                    col = sprLine[5]; linePtr12[5] = col ? vdp->palette[col >> 1] : vdp->yjkColor[t1 >> 3][J][K];
                case 1:
                    col = sprLine[4]; linePtr12[4] = col ? vdp->palette[col >> 1] : vdp->yjkColor[t0 >> 3][J][K];
                }
            }
            else {
                col = sprLine[4]; linePtr12[4] = col ? vdp->palette[col >> 1] : vdp->yjkColor[t0 >> 3][J][K];
                col = sprLine[5]; linePtr12[5] = col ? vdp->palette[col >> 1] : vdp->yjkColor[t1 >> 3][J][K];
                col = sprLine[6]; linePtr12[6] = col ? vdp->palette[col >> 1] : vdp->yjkColor[t2 >> 3][J][K];
                col = sprLine[7]; linePtr12[7] = col ? vdp->palette[col >> 1] : vdp->yjkColor[t3 >> 3][J][K];
                sprLine += 8; 
            }

            charTable += ofs[8]; linePtr12 += 8;
            X++;
        }
    }

    if (rightBorder) {
//        colorSpritesLine(vdp, Y, 0);
        RefreshRightBorder(vdp, Y, vdpBackdropYjk(vdp), 0, 0);
    }
done:
    st->linePtr    = linePtr12;
    st->charTable  = charTable;
    st->sprLine    = sprLine;
    st->hScroll512 = hScroll512;
    st->jump       = jump;
    st->page       = page;
    st->scroll     = scroll;
    st->vscroll    = vscroll;
    st->hscroll    = hscroll;
    st->chrTabO    = chrTabO;
    st->pairStep   = pairStep;
}

/* Where the active area of line Y begins, or NULL if the line has not been
** started or another line was drawn since. */
static Pixel* RefreshLineStart(VDP* vdp, int Y)
{
    return vdp->render.linePtrStartLine == Y ? vdp->render.linePtrStart : NULL;
}

/* How many entries of the active area the renderer has written. A mode this
** does not know about answers none. */
static int RefreshLineDrawn(VDP* vdp)
{
    Pixel* cur = NULL;

    VdpRender* r = &vdp->render;

    if      (vdp->RefreshLine == RefreshLine0)     cur = r->line0.linePtr;
    else if (vdp->RefreshLine == RefreshLine0Plus) cur = r->line0Plus.linePtr;
    else if (vdp->RefreshLine == RefreshLine0Mix)  cur = r->line0Mix.linePtr;
    else if (vdp->RefreshLine == RefreshLineTx80)  cur = r->tx80.linePtr;
    else if (vdp->RefreshLine == RefreshLine1)     cur = r->line1.linePtr;
    else if (vdp->RefreshLine == RefreshLine2)     cur = r->line2.linePtr;
    else if (vdp->RefreshLine == RefreshLine3)     cur = r->line3.linePtr;
    else if (vdp->RefreshLine == RefreshLine4)     cur = r->line4.linePtr;
    else if (vdp->RefreshLine == RefreshLine5)     cur = r->line5.linePtr;
    else if (vdp->RefreshLine == RefreshLine6)     cur = r->line6.linePtr;
    else if (vdp->RefreshLine == RefreshLine7)     cur = r->line7.linePtr;
    else if (vdp->RefreshLine == RefreshLine8)     cur = r->line8.linePtr;
    else if (vdp->RefreshLine == RefreshLine10)    cur = r->line10.linePtr;
    else if (vdp->RefreshLine == RefreshLine12)    cur = r->line12.linePtr;

    return cur == NULL || r->linePtrStart == NULL ? 0 : (int)(cur - r->linePtrStart);
}
