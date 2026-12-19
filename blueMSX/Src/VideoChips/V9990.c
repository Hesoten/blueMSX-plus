/*****************************************************************************
**
** Yamaha V9990 video chip.
** Parts follow or are adapted from openMSX's V9990 implementation.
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
#include "V9990.h"
#include "V9990Render.h"
#include "V9990Cmd.h"
#include "Board.h"
#include "SaveState.h"
#include "FrameBuffer.h"
#include "VideoManager.h"
#include "Emulator.h"
#include "DebugDeviceManager.h"
#include "Language.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_MSC_VER)
#include <intrin.h>
#endif

#define IRQ_VI          0x01
#define IRQ_HI          0x02
#define IRQ_CE          0x04

#define P_VRAM_DATA     0x00
#define P_PALETTE_DATA  0x01
#define P_COMMAND_DATA  0x02
#define P_REGISTER_DATA 0x03
#define P_REGISTER_SEL  0x04
#define P_STATUS        0x05
#define P_INT_FLAG      0x06
#define P_SYSTEM_CTRL   0x07

#define R_VRAM_WRITE    0
#define R_VRAM_READ     3
#define R_SCREEN_MODE0  6
#define R_SCREEN_MODE1  7
#define R_CONTROL       8
#define R_INT_ENABLE    9
#define R_INT_LINE_LO   10
#define R_INT_LINE_HI   11
#define R_INT_X         12
#define R_PALETTE_CTRL  13
#define R_PALETTE_PTR   14
#define R_BACKDROP      15
#define R_DISPLAY_ADJ   16
#define R_SCROLL_AY_LO  17
#define R_SCROLL_AY_HI  18
#define R_SCROLL_AX_LO  19
#define R_SCROLL_AX_HI  20
#define R_SCROLL_BY_LO  21
#define R_SCROLL_BY_HI  22
#define R_SCROLL_BX_LO  23
#define R_SCROLL_BX_HI  24
#define R_SPRITE_BASE   25
#define R_PRIORITY      27
#define R_CURSOR_PAL    28
#define R_CMD_OPCODE    52
#define R_CMD_BORDER_LO 53
#define R_CMD_BORDER_HI 54

#define REG_R  1
#define REG_W  2
#define REG_RW (REG_R | REG_W)

/* The frame buffer window is the V9938's: 8 + 256 + 8 samples of 8 UC, 240 lines.
** Overscan frames widen it to their whole 2304 UC display. */
#define V9990_FB_WIDTH      272
#define V9990_FB_WIDE_WIDTH 288
#define V9990_FB_LINES      240
#define V9990_FB_WINDOW_UC  (8 * V9990_FB_WIDTH)

/* Four-times-wide lines must fit a frame buffer line. */
typedef char V9990FbLineFits[(V9990_FB_WIDE_WIDTH << 2) <= FB_MAX_LINE_WIDTH ? 1 : -1];

/* B5 and B6 show 640 dots over the whole window, at 10/17 dot per sample. */
#define V9990_HS_DOTS      640
#define V9990_HS_DOT_W     17
#define V9990_HS_SAMPLE_W  10

/* A command timing slot that lasts to the next frame start. */
#define COMMAND_NO_END  0x7fffffff

static const UInt8 regAccess[64] = {
    REG_W,  REG_W,  REG_W,  REG_W,  REG_W,  REG_W,  REG_RW, REG_RW,
    REG_RW, REG_RW, REG_RW, REG_RW, REG_RW, REG_W,  REG_W,  REG_RW,
    REG_RW, REG_RW, REG_RW, REG_RW, REG_RW, REG_RW, REG_RW, REG_RW,
    REG_RW, REG_RW, REG_RW, REG_RW, REG_W,  0,      0,      0,
    REG_W,  REG_W,  REG_W,  REG_W,  REG_W,  REG_W,  REG_W,  REG_W,
    REG_W,  REG_W,  REG_W,  REG_W,  REG_W,  REG_W,  REG_W,  REG_W,
    REG_W,  REG_W,  REG_W,  REG_W,  REG_W,  REG_R,  REG_R,  0,
    0,      0,      0,      0,      0,      0,      0,      0
};

static const UInt8 regWriteMask[32] = {
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0x87, 0xff, 0x83, 0x0f, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xdf, 0x07, 0xff, 0xff, 0xc1, 0x07,
    0x3f, 0xcf, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff
};

static const UInt8 paletteMask[4] = { 0x9f, 0x1f, 0x1f, 0x00 };

struct V9990 {
    UInt8* vram;
    UInt8  regs[64];
    UInt8  palette[256];
    UInt8  regSelect;
    UInt8  readBuffer;
    UInt8  pending;
    UInt8  mcs;
    UInt8  systemReset;

    /* Display mode, recomputed at the line start after R#6, R#7 or MCS change. */
    V9990Mode mode;
    UInt8  modeR6;
    int    modeMcs;
    int    modePending;
    UInt32 modeApplyTime;

    /* Latched at frame start. */
    UInt32 frameStartTime;
    int    secondField;
    int    latchPal;
    int    latchIl;
    int    latchSm;
    int    latchSm1;
    UInt8  latchAdjust;
    UInt8  latchControl;
    UInt8  latchScrollAYHi;
    UInt8  latchScrollBYHi;
    V9990Mode frameMode;

    /* Derived from the latches. lineZero is the first line start after the
    ** frame start; it is half a line in the second interlace field. */
    UInt32 lineTicks;
    UInt32 lineZero;
    UInt32 frameTicks;
    int    frameLines;
    int    displayStartLine;
    int    displayEndLine;
    int    windowTopLine;
    int    fbLines;

    /* The line that shows image row SCAY: the display start, or the line
    ** of an R#17 write during the display. R#21 does the same for SCBY. */
    int    scrollLineA;
    int    scrollLineB;

    /* Lines from lineZero; lines before renderLine are in the frame buffer. */
    FrameBufferData* frameBufferData;
    int    videoHandle;
    int    showOnDisplay;

    /* A source that shows this chip's picture through a compositor, or -1. */
    int    presenter;
    int    superimpose;
    /* Latched at frame start: ysMask keeps bit 15 (YS) only while the
    ** presenter superimposes with R#8 YSE; blank is the blanking colour. */
    UInt16 ysMask;
    UInt16 blank;
    /* Nonzero if the frame that the last flip completed has keys. */
    int    frameKeyed;
    int    loading;
    int    renderLine;

    /* R#13 and the palette as the last displayed line drew them, for debug
    ** captures; picMode is the mode then. Off the emulator thread only the
    ** debugger's writes change them, as they change the live ones. */
    int    picValid;
    V9990Mode picMode;
    UInt8  picR13;
    UInt8  picPalette[256];

    V9990Cmd* cmd;

    BoardTimer* timerFrame;
    BoardTimer* timerVi;
    BoardTimer* timerHi;
    BoardTimer* timerCe;
    int    viArmed;
    UInt32 viTime;
    int    hiArmed;
    UInt32 hiTime;

    int    debugHandle;
};

/* The chip takes ports 0x60-0x6F, so there is at most one. */
static V9990* theV9990 = NULL;

/* Debug captures read theV9990 on the emulator thread, so it is set only
** once the chip is complete; x86/x64 keep stores in order. */
#if defined(_MSC_VER)
#define PUBLISH_BARRIER() _ReadWriteBarrier()
#elif defined(__GNUC__)
#define PUBLISH_BARRIER() __sync_synchronize()
#else
#define PUBLISH_BARRIER()
#endif

UInt32 v9990MapAddress(V9990Mode mode, UInt32 address)
{
    address &= V9990_VRAM_MASK;

    switch (mode) {
    case V9990_MODE_P1:
    case V9990_MODE_STANDBY:
        return address;
    case V9990_MODE_P2:
        if (address < 0x78000) {
            return V9990_MAP_BX(address);
        }
        if (address < 0x7c000) {
            return address - 0x3c000;
        }
        return address;
    default:
        return V9990_MAP_BX(address);
    }
}

static V9990Mode calcMode(V9990* v9990)
{
    UInt8 r6 = v9990->regs[R_SCREEN_MODE0];
    UInt8 r7 = v9990->regs[R_SCREEN_MODE1];
    int dckm = (r6 >> 4) & 3;

    switch (r6 >> 6) {
    case 0: return V9990_MODE_P1;
    case 1: return V9990_MODE_P2;
    case 3: return V9990_MODE_STANDBY;
    }

    if (v9990->mcs) {
        switch (dckm) {
        case 0: return V9990_MODE_B0;
        case 1: return V9990_MODE_B2;
        case 2: return V9990_MODE_B4;
        }
        return V9990_MODE_P1;
    }
    if ((r7 & 0x01) && dckm >= 2) {
        return (r7 & 0x40) ? V9990_MODE_B6 : V9990_MODE_B5;
    }
    switch (dckm) {
    case 0: return V9990_MODE_B1;
    case 1: return V9990_MODE_B3;
    case 2: return V9990_MODE_B7;
    }
    return V9990_MODE_P1;
}

static int isOverscan(V9990Mode mode)
{
    return mode == V9990_MODE_B0 || mode == V9990_MODE_B2 || mode == V9990_MODE_B4;
}

static int isHighScan(V9990Mode mode)
{
    return mode == V9990_MODE_B5 || mode == V9990_MODE_B6;
}

/* Lines from the overscan display start to the non-overscan one: in overscan,
** IL and cursor Y still count from the non-overscan display. */
static int overscanYOffset(V9990* v9990)
{
    return isOverscan(v9990->frameMode) ? (v9990->latchPal ? 41 : 14) : 0;
}

/* Frame buffer samples of 8 UC per line in this frame. */
static int frameWidth(V9990* v9990)
{
    return isOverscan(v9990->frameMode) ? V9990_FB_WIDE_WIDTH : V9990_FB_WIDTH;
}

/* Overscan display start in UC from the line start. */
static int overscanStart(V9990* v9990)
{
    return v9990->latchSm ? 366 : 372;
}

static int isBitmap(V9990Mode mode)
{
    return mode != V9990_MODE_P1 && mode != V9990_MODE_P2 && mode != V9990_MODE_STANDBY;
}

/* Dot width in UC of a line drawn in mode. B5 and B6 lines in a frame
** that is not high-scan are drawn as B7. */
static int dotUc(V9990Mode mode)
{
    switch (mode) {
    case V9990_MODE_B0: return 12;
    case V9990_MODE_P1:
    case V9990_MODE_B1:
    case V9990_MODE_STANDBY: return 8;
    case V9990_MODE_B2: return 6;
    case V9990_MODE_P2:
    case V9990_MODE_B3: return 4;
    case V9990_MODE_B4: return 3;
    default: return 2;
    }
}

/* A set-adjust nibble of 0 is the nominal position; 8-15 move right or down
** by 8-1 units and 1-7 move left or up by 1-7 units. */
static int adjustOffset(int nibble)
{
    return (nibble & 8) ? 16 - nibble : -nibble;
}

static void updateIrq(V9990* v9990)
{
    if (v9990->pending & v9990->regs[R_INT_ENABLE] & 0x07) {
        boardSetInt(BOARD_INT_V9990);
    }
    else {
        boardClearInt(BOARD_INT_V9990);
    }
}

static void raiseIrq(V9990* v9990, UInt8 flag)
{
    v9990->pending |= flag;
    updateIrq(v9990);
}

/* B5 and B6 run at their own line counts (about 57.6 and 51.1 Hz). */
static int frameRate(V9990* v9990)
{
    if (isHighScan(v9990->frameMode)) {
        return (boardFrequency() + v9990->frameTicks / 2) / v9990->frameTicks;
    }
    return v9990->latchPal ? 50 : 60;
}

static void reportRates(V9990* v9990, int handle)
{
    if (handle >= 0) {
        /* Interlaced, two fields together take a whole number of lines. */
        UInt32 ticks = v9990->frameLines * v9990->lineTicks;
        if (v9990->latchIl) {
            videoManagerSetFramePeriod(handle, 2 * ticks + v9990->lineTicks, 2);
        }
        else {
            videoManagerSetFramePeriod(handle, ticks, 1);
        }
        videoManagerSetRefreshRate(handle, frameRate(v9990));
        videoManagerSetAspectRate(handle, isHighScan(v9990->frameMode) ? 60 : 0);
    }
}

static void calcFrameGeometry(V9990* v9990)
{
    V9990Mode mode = v9990->frameMode;
    int il = v9990->latchIl;
    int topErase;
    int topBorder;
    int displayLines;
    int lines;
    int windowTop;

    if (mode == V9990_MODE_B5) {
        v9990->lineTicks = 848;
        topErase = 25; topBorder = 0; displayLines = 400; lines = 440;
        windowTop = topErase;
        il = 0;
    }
    else if (mode == V9990_MODE_B6) {
        v9990->lineTicks = 800;
        topErase = 33; topBorder = 0; displayLines = 480; lines = 525;
        windowTop = topErase;
        il = 0;
    }
    else {
        int overscan = isOverscan(mode);
        v9990->lineTicks = v9990->latchSm ? 1365 : 1368;
        /* The window does not follow the top erase of the PAL interlace and
        ** SM1 timings, so the picture moves on screen as it does on a CRT. */
        windowTop = 15;
        if (v9990->latchPal) {
            topErase     = il ? 14 : 15;
            topBorder    = overscan ? 0 : 41;
            displayLines = overscan ? 290 : 212;
            lines        = il ? 312 : 313;
        }
        else {
            int sm1 = !il && v9990->latchSm1;
            topErase     = sm1 ? 16 : 15;
            topBorder    = overscan ? 0 : 14;
            displayLines = overscan ? 240 : 212;
            lines        = sm1 ? 263 : 262;
        }
    }

    /* An interlace field is half a line longer. The first field ends mid-line,
    ** so the second one starts with the other half of that line. */
    if (il) {
        UInt32 lateHalf = (v9990->lineTicks + 1) / 2;
        v9990->lineZero   = v9990->secondField ? lateHalf : 0;
        v9990->frameTicks = lines * v9990->lineTicks +
                            (v9990->secondField ? lateHalf : v9990->lineTicks / 2);
    }
    else {
        v9990->lineZero   = 0;
        v9990->frameTicks = lines * v9990->lineTicks;
    }

    v9990->frameLines       = lines;
    v9990->displayStartLine = topErase + topBorder + adjustOffset(v9990->latchAdjust >> 4);
    v9990->displayEndLine   = v9990->displayStartLine + displayLines;

    /* The 240 lines are centred on the nominal display, as in the V9938:
    ** 14 border lines above a 212-line display. B5 and B6 fill the window
    ** with their 400 or 480 lines, as a monitor does, at a 4:3 aspect. */
    if (isHighScan(mode)) {
        v9990->windowTopLine = windowTop;
        v9990->fbLines       = displayLines;
    }
    else {
        v9990->windowTopLine = windowTop + topBorder + (displayLines - V9990_FB_LINES) / 2;
        v9990->fbLines       = V9990_FB_LINES;
    }

    reportRates(v9990, v9990->videoHandle);
    reportRates(v9990, v9990->presenter);
}

/* Horizontal display area in UC (42.95 MHz) from the line start, using the
** display mode in effect now. window is where a 2176 UC window centred on the
** nominal display starts (B5/B6: at its start); overscan frames draw wider. */
static void calcHorizontalArea(V9990* v9990, int* left, int* right, int* window)
{
    V9990Mode mode = v9990->mode;
    int blank;
    int border;
    int display;
    int unit;

    if (isHighScan(v9990->frameMode)) {
        blank = 288; border = 0; display = 1280; unit = 8;
    }
    else if (isOverscan(mode)) {
        blank = overscanStart(v9990); border = 0; display = 2304; unit = 12;
    }
    else {
        blank = v9990->latchSm ? 394 : 400; border = 112; display = 2048;
        unit = v9990->modeMcs ? 12 : 8;
    }

    *window = blank + border + (display - V9990_FB_WINDOW_UC) / 2;
    if (isHighScan(v9990->frameMode)) {
        *window = blank;
    }
    *left   = blank + border + adjustOffset(v9990->latchAdjust & 0x0f) * unit;
    *right  = *left + display;
}

static Int32 floorDiv(Int32 n, Int32 d)
{
    return n >= 0 ? n / d : -((-n + d - 1) / d);
}

/* Non-zero when a mode change written to R#6/R#7/P#7 applies by time. */
static int modeDue(V9990* v9990, UInt32 time)
{
    return v9990->modePending && (Int32)(time - v9990->modeApplyTime) >= 0;
}

static void syncMode(V9990* v9990, UInt32 time)
{
    if (modeDue(v9990, time)) {
        v9990->modePending = 0;
        v9990->mode    = calcMode(v9990);
        v9990->modeR6  = v9990->regs[R_SCREEN_MODE0];
        v9990->modeMcs = v9990->mcs;
    }
}

static void scheduleModeChange(V9990* v9990, UInt32 time)
{
    Int32 t;
    Int32 line;

    if (v9990->modePending) {
        return;
    }
    t    = (Int32)(time - v9990->frameStartTime) - (Int32)v9990->lineZero;
    line = floorDiv(t, (Int32)v9990->lineTicks) + 1;

    v9990->modePending   = 1;
    v9990->modeApplyTime = v9990->frameStartTime + v9990->lineZero + line * v9990->lineTicks;
}

static UInt16 paletteColor(V9990* v9990, int index)
{
    return v9990PaletteColor(v9990->palette, index);
}

static void fillLine(UInt16* line, int count, UInt16 color)
{
    int x;

    for (x = 0; x < count; x++) {
        line[x] = color;
    }
}

static void maskLine(UInt16* line, int count, UInt16 mask)
{
    int x;

    if (mask == 0xffff) {
        return;
    }
    for (x = 0; x < count; x++) {
        line[x] &= mask;
    }
}

/* Finds the samples [first, end) of a line whose centres fall in the display,
** where a sample is one dot, and the display dot of sample first. */
static int displaySpan(int count, int ucPerSample, int window, int left, int right,
                       int* first, int* end, int* dot)
{
    *first = floorDiv(left - window - ucPerSample / 2 + ucPerSample - 1, ucPerSample);
    *end   = floorDiv(right - window - ucPerSample / 2 + ucPerSample - 1, ucPerSample);
    if (*first < 0) {
        *first = 0;
    }
    if (*end > count) {
        *end = count;
    }
    *dot = floorDiv(window + *first * ucPerSample + ucPerSample / 2 - left, ucPerSample);
    return *first < *end;
}

/* Image rows since the line that shows the scroll origin. A frame redrawn
** after a state load can start above a restart line. */
static UInt32 scrollRow(V9990* v9990, int scanLine, int restartLine)
{
    return scanLine >= restartLine ? scanLine - restartLine : scanLine - v9990->displayStartLine;
}

/* Layer A rolls at the image height unless R#18 asks for 256 or 512 lines. */
static UInt32 rollMask(V9990* v9990, UInt32 noRoll)
{
    switch (v9990->latchScrollAYHi >> 6) {
    case 0:  return noRoll;
    case 2:  return 0x01ff;
    default: return 0x00ff;
    }
}

/* Mixes two frame buffer colours by weights wa and wb (sum total), each
** channel rounded; the key bit stays only where both colours have it. */
static UInt16 blendColor(UInt16 a, int wa, UInt16 b, int wb, int total)
{
    int r = (((a >> 10) & 0x1f) * wa + ((b >> 10) & 0x1f) * wb + total / 2) / total;
    int g = (((a >> 5) & 0x1f) * wa + ((b >> 5) & 0x1f) * wb + total / 2) / total;
    int c = ((a & 0x1f) * wa + (b & 0x1f) * wb + total / 2) / total;

    return (UInt16)((a & b & 0x8000) | (r << 10) | (g << 5) | c);
}

/* Covers samples [first, end) with dots: sample x starts at origin + x * sampleW
** and dot d at d * dotW (sampleW <= dotW). A sample over two dots gets their
** area-weighted mix; dots outside [dot0, dot0 + n) keep the sample's colour. */
static void expandDots(UInt16* line, int first, int end, int origin, int sampleW,
                       int dotW, const UInt16* dots, int dot0, int n)
{
    int x;

    for (x = first; x < end; x++) {
        int u = origin + x * sampleW;
        int d = floorDiv(u, dotW);
        int f = u - d * dotW;
        UInt16 a;
        UInt16 b;

        d -= dot0;
        a = d >= 0 && d < n ? dots[d] : line[x];
        if (f + sampleW <= dotW) {
            line[x] = a;
            continue;
        }
        b = d + 1 >= 0 && d + 1 < n ? dots[d + 1] : line[x];
        line[x] = blendColor(a, dotW - f, b, f + sampleW - dotW, sampleW);
    }
}

/* Draws the two 32x32 cursors (0 on top) over display dots [dot0, dot0 + n), nonzero if one
** has dots here. X counts display dots, Y non-overscan lines, both wrapping at 1024x512; Y + 1
** is shown (Y + 2 in interlace). who, unless NULL, gets 0x80 + the cursor whose dot shows. */
static int drawCursors(V9990* v9990, UInt16* dots, int dot0, int n, int scanLine, UInt8* who)
{
    UInt32 pattern[2];
    UInt16 color[2];
    UInt8  flags[2];
    int    x[2];
    int    line = scanLine - v9990->displayStartLine;
    int    shown = 0;
    int    bd16Black;
    int    c;
    int    i;

    if (v9990->regs[R_CONTROL] & 0x40) {
        return 0;
    }
    if (v9990->latchIl && (v9990->regs[R_SCREEN_MODE1] & 0x04)) {
        line = 2 * line + (v9990->secondField ? 1 : 0);
    }
    line -= overscanYOffset(v9990);

    for (c = 0; c < 2; c++) {
        UInt32 attr = 0x7fe00 + 8 * c;
        int y = v9990->vram[V9990_MAP_BX(attr)] | ((v9990->vram[V9990_MAP_BX(attr + 2)] & 1) << 8);
        int row = (line - y - (v9990->latchIl ? 2 : 1)) & 511;

        flags[c]   = v9990->vram[V9990_MAP_BX(attr + 6)];
        x[c]       = v9990->vram[V9990_MAP_BX(attr + 4)] | ((flags[c] & 3) << 8);
        pattern[c] = 0;
        if (row >= 32 || (flags[c] & 0x10) || !(flags[c] & 0xe0)) {
            continue;
        }
        for (i = 0; i < 4; i++) {
            pattern[c] = (pattern[c] << 8) |
                         v9990->vram[V9990_MAP_BX(0x7ff00 + 0x80 * c + 4 * row + i)];
        }
        /* EOR complements the image, or the palette colour when CC != 0. */
        color[c] = paletteColor(v9990, ((v9990->regs[R_CURSOR_PAL] & 0x0f) << 2) | (flags[c] >> 6));
        if (flags[c] & 0x20) {
            color[c] ^= 0x7fff;
        }
        shown |= pattern[c] != 0;
    }
    if (!shown) {
        return 0;
    }

    /* A line with cursor dots is not keyed; a superimposed 16-bit YS dot
    ** shows black there. */
    bd16Black = v9990->ysMask == 0xffff && (v9990->modeR6 & 3) == 3;
    for (i = 0; i < n; i++) {
        dots[i] = bd16Black && (dots[i] & 0x8000) ? 0 : dots[i] & 0x7fff;
    }
    color[0] &= 0x7fff;
    color[1] &= 0x7fff;

    for (i = 0; i < n; i++) {
        for (c = 0; c < 2; c++) {
            int bit = (dot0 + i - x[c]) & 1023;

            if (bit < 32 && (pattern[c] & (0x80000000u >> bit))) {
                dots[i] = (flags[c] & 0xc0) ? color[c] : dots[i] ^ 0x7fff;
                if (who != NULL) {
                    who[i] = (UInt8)(0x80 | c);
                }
                break;
            }
        }
    }
    return 1;
}

/* The bitmap row and scroll X that drew each row of theV9990's frame in
** progress, for the frame shot; 0xffff in y for rows not drawn from the bitmap. */
static UInt16 shotRowY[V9990_SHOT_ROWS];
static UInt16 shotRowX[V9990_SHOT_ROWS];
/* The same for each P1/P2 layer, 0xffff in y for rows not drawn from it. */
static UInt16 shotLayerY[2][V9990_SHOT_ROWS];
static UInt16 shotLayerX[2][V9990_SHOT_ROWS];
/* Each row's display dot geometry, as in V9990FrameShot; dotUc 0 until a display span is drawn. */
static Int16  shotDotOrg[V9990_SHOT_ROWS];
static UInt8  shotDotUc[V9990_SHOT_ROWS];
static UInt8  shotSampleUc[V9990_SHOT_ROWS];

/* The sprite split of theV9990's rows, written on the emulator thread only; a row
** belongs to the frame in progress while its stamp is splitEpoch. */
static volatile int splitArmed;
static int    splitArmCount;
static UInt32 splitEpoch = 1;
static UInt32 splitStamp[V9990_SHOT_ROWS];
static UInt16 splitBg[V9990_SHOT_ROWS][V9990_SHOT_WIDTH];
static UInt8  splitHit[V9990_SHOT_ROWS][V9990_SHOT_WIDTH];
static UInt8  splitAttr[512];
static int    splitAttrValid;   /* 0 none, 1 the sprite table, 2 the cursor attributes */

/* Set while the tap runs at theV9990's last displayed line, which is drawn
** but renderLine not yet stepped past. */
static int    atShown;

typedef struct {
    UInt16* bg;
    UInt8*  hit;
    int     filled;
} V9990Split;

/* The row as drawn so far, with no sprite or cursor on it. */
static void splitFill(V9990Split* sp, const UInt16* line, int count)
{
    if (count > V9990_SHOT_WIDTH) {
        count = V9990_SHOT_WIDTH;
    }
    memcpy(sp->bg, line, count * sizeof(UInt16));
    memset(sp->hit, 0xff, count);
    sp->filled = 1;
}

/* expandDots for who: a sample shows a cursor if either dot it covers does. */
static void expandHits(UInt8* hit, int first, int end, int origin, int sampleW,
                       int dotW, const UInt8* who, int dot0, int n)
{
    int x;

    for (x = first; x < end; x++) {
        int u = origin + x * sampleW;
        int d = floorDiv(u, dotW);
        int f = u - d * dotW;
        UInt8 h;

        d -= dot0;
        h = d >= 0 && d < n ? who[d] : 0xff;
        if (h == 0xff && f + sampleW > dotW && d + 1 >= 0 && d + 1 < n) {
            h = who[d + 1];
        }
        hit[x] = h;
    }
}

/* Draws the bitmap image over the samples of a line that the display
** [0, displayW) covers, in the units of expandDots; sp, unless NULL, gets the split. */
static void drawBitmap(V9990* v9990, UInt16* line, int count, int origin, int sampleW,
                       int dotW, int displayW, int scanLine, V9990Split* sp)
{
    static UInt16 dots[FB_MAX_LINE_WIDTH + 2];
    static UInt16 bgDots[FB_MAX_LINE_WIDTH + 2];
    static UInt8  who[FB_MAX_LINE_WIDTH + 2];
    V9990Mode mode = v9990->mode;
    UInt32 scrollX = v9990->regs[R_SCROLL_AX_LO] | (v9990->regs[R_SCROLL_AX_HI] << 3);
    UInt32 scrollY = v9990->regs[R_SCROLL_AY_LO] | (v9990->latchScrollAYHi << 8);
    UInt32 mask = rollMask(v9990, 0x1fff);
    UInt32 row;
    int first = floorDiv(-origin, sampleW);
    int end   = -floorDiv(origin - displayW, sampleW);
    int dot0;
    int dot1;
    int hiRes;
    int shotY;

    if (sp != NULL) {
        splitFill(sp, line, count);
    }
    shotY = scanLine - v9990->windowTopLine;
    if (v9990 == theV9990 && shotY >= 0 && shotY < V9990_SHOT_ROWS) {
        shotDotOrg[shotY]   = (Int16)origin;
        shotDotUc[shotY]    = (UInt8)dotW;
        shotSampleUc[shotY] = (UInt8)sampleW;
    }
    if (first < 0) {
        first = 0;
    }
    if (end > count) {
        end = count;
    }
    if (first >= end) {
        return;
    }
    dot0 = floorDiv(origin + first * sampleW, dotW);
    dot1 = floorDiv(origin + end * sampleW - 1, dotW) + 1;
    if (dot0 < 0) {
        dot0 = 0;
    }
    if (dot1 > displayW / dotW) {
        dot1 = displayW / dotW;
    }
    if (dot1 - dot0 > FB_MAX_LINE_WIDTH + 2) {
        dot1 = dot0 + FB_MAX_LINE_WIDTH + 2;
    }
    if (dot0 >= dot1) {
        return;
    }

    /* B3 at 16 bpp scrolls in 2-dot units. */
    if (mode == V9990_MODE_B3 && (v9990->modeR6 & 3) == 3) {
        scrollX &= ~1;
    }

    row = scrollRow(v9990, scanLine, v9990->scrollLineA);
    if (v9990->latchIl && (v9990->regs[R_SCREEN_MODE1] & 0x04)) {
        row = 2 * row + (v9990->secondField ? 1 : 0);
    }
    row = (scrollY & ~mask & 0x1fff) + ((row + scrollY) & mask);
    /* As for the layers: a row of a mode the frame was not latched in is in another geometry. */
    if (v9990 == theV9990 && mode == v9990->frameMode && shotY >= 0 && shotY < V9990_SHOT_ROWS) {
        shotRowY[shotY] = (UInt16)row;
        shotRowX[shotY] = (UInt16)scrollX;
    }

    hiRes = mode == V9990_MODE_B4 || mode == V9990_MODE_B5 ||
            mode == V9990_MODE_B6 || mode == V9990_MODE_B7;
    v9990RenderBitmapLine(dots, dot1 - dot0, v9990->vram, v9990->palette,
                          v9990->modeR6, v9990->regs[R_PALETTE_CTRL], dot0 + scrollX, row, hiRes);
    if (sp != NULL) {
        memcpy(bgDots, dots, (dot1 - dot0) * sizeof(UInt16));
        memset(who, 0xff, dot1 - dot0);
        if (!splitAttrValid) {
            int i;
            for (i = 0; i < 16; i++) {
                splitAttr[i] = v9990->vram[V9990_MAP_BX(0x7fe00 + i)];
            }
            splitAttrValid = 2;
        }
    }
    if (!drawCursors(v9990, dots, dot0, dot1 - dot0, scanLine, sp != NULL ? who : NULL)) {
        maskLine(dots, dot1 - dot0, v9990->ysMask);
    }
    expandDots(line, first, end, origin, sampleW, dotW, dots, dot0, dot1 - dot0);
    if (sp != NULL) {
        maskLine(bgDots, dot1 - dot0, v9990->ysMask);
        expandDots(sp->bg, first, end, origin, sampleW, dotW, bgDots, dot0, dot1 - dot0);
        expandHits(sp->hit, first, end, origin, sampleW, dotW, who, dot0, dot1 - dot0);
    }
}

/* Draws a P1 or P2 line over its display samples. Layer B always rolls at 512 lines.
** sp, unless NULL, gets the split. */
static void drawPattern(V9990* v9990, UInt16* line, int count, int ucPerSample,
                        int window, int left, int right, int scanLine, V9990Split* sp)
{
    V9990PatternLine p;
    UInt32 scrollAY = v9990->regs[R_SCROLL_AY_LO] | (v9990->latchScrollAYHi << 8);
    UInt32 scrollBY = v9990->regs[R_SCROLL_BY_LO] | ((v9990->latchScrollBYHi & 1) << 8);
    UInt32 mask = rollMask(v9990, 0x1ff);
    int first;
    int end;
    int dot;
    int shotY;

    if (sp != NULL) {
        splitFill(sp, line, count);
    }
    /* A sample is one dot, the one under its centre. */
    shotY = scanLine - v9990->windowTopLine;
    if (v9990 == theV9990 && shotY >= 0 && shotY < V9990_SHOT_ROWS) {
        shotDotOrg[shotY]   = (Int16)(window - left + ucPerSample / 2);
        shotDotUc[shotY]    = (UInt8)ucPerSample;
        shotSampleUc[shotY] = (UInt8)ucPerSample;
    }
    if (!displaySpan(count, ucPerSample, window, left, right, &first, &end, &dot)) {
        return;
    }

    p.p2       = v9990->mode == V9990_MODE_P2;
    p.displayY = scanLine - v9990->displayStartLine;
    p.ax = (v9990->regs[R_SCROLL_AX_LO] | (v9990->regs[R_SCROLL_AX_HI] << 3)) & (p.p2 ? 0x3ff : 0x1ff);
    p.ay = (scrollAY & ~mask & 0x1ff) + ((scrollRow(v9990, scanLine, v9990->scrollLineA) + scrollAY) & mask);
    p.bx = (v9990->regs[R_SCROLL_BX_LO] | (v9990->regs[R_SCROLL_BX_HI] << 3)) & 0x1ff;
    p.by = (scrollRow(v9990, scanLine, v9990->scrollLineB) + scrollBY) & 0x1ff;
    p.r8  = v9990->regs[R_CONTROL];
    p.r13 = v9990->regs[R_PALETTE_CTRL];
    p.r15 = v9990->regs[R_BACKDROP];
    p.r25 = v9990->regs[R_SPRITE_BASE];
    p.r27 = v9990->regs[R_PRIORITY];

    /* A line drawn in a mode the frame was not latched in would be read in the wrong geometry. */
    if (v9990 == theV9990 && v9990->mode == v9990->frameMode && shotY >= 0 && shotY < V9990_SHOT_ROWS) {
        shotLayerY[0][shotY] = (UInt16)p.ay;
        shotLayerX[0][shotY] = (UInt16)p.ax;
        if (!p.p2) {
            shotLayerY[1][shotY] = (UInt16)p.by;
            shotLayerX[1][shotY] = (UInt16)p.bx;
        }
    }

    if (sp != NULL && !splitAttrValid) {
        memcpy(splitAttr, v9990->vram + 0x3fe00, sizeof(splitAttr));
        splitAttrValid = 1;
    }
    v9990RenderPatternLine(line + first, end - first, v9990->vram, v9990->palette, &p, dot,
                           sp != NULL ? sp->bg + first : NULL, sp != NULL ? sp->hit + first : NULL);
    maskLine(line + first, end - first, v9990->ysMask);
    if (sp != NULL) {
        maskLine(sp->bg + first, end - first, v9990->ysMask);
    }
}

/* Draws a B5/B6 scan line: the 640 dots fill the 1088 samples, moved by
** the set-adjust in 4-dot units, with blanking where they do not reach. */
static void drawHighScanLine(V9990* v9990, UInt16* line, int count, int scanLine, V9990Split* sp)
{
    int shift = adjustOffset(v9990->latchAdjust & 0x0f) * 4;
    UInt16 backdrop = paletteColor(v9990, v9990->regs[R_BACKDROP]) & v9990->ysMask;

    if (!(v9990->latchControl & 0x80)) {
        fillLine(line, count, backdrop);
        return;
    }
    fillLine(line, count, v9990->blank);
    if (scanLine < v9990->displayStartLine || scanLine >= v9990->displayEndLine) {
        return;
    }
    if (!isBitmap(v9990->mode)) {
        fillLine(line, count, backdrop);
        return;
    }
    drawBitmap(v9990, line, count, -shift * V9990_HS_DOT_W, V9990_HS_SAMPLE_W,
               V9990_HS_DOT_W, V9990_HS_DOTS * V9990_HS_DOT_W, scanLine, sp);
}

/* Draws scan line scanLine (counted from lineZero) into frame buffer line y.
** Lines hold frameWidth << shift samples of 8 >> shift UC: B0 and B2 dots
** are 3 samples wide, B4 dots 1.5. sp, unless NULL, gets the split of a display span. */
static void drawLine(V9990* v9990, FrameBuffer* frame, int y, int scanLine, V9990Split* sp)
{
    V9990Mode mode = v9990->mode;
    int dotW = dotUc(mode);
    int shift;
    int count;
    int ucPerSample;
    UInt16* line = frameBufferGetLine(frame, y);
    UInt16 backdrop;
    UInt16 border;
    int left;
    int right;
    int window;
    int x;

    if (isHighScan(v9990->frameMode)) {
        shift = 2;
    }
    else if (dotW == 8) {
        shift = 0;
    }
    else if (dotW == 4 || dotW == 12) {
        shift = 1;
    }
    else {
        shift = 2;
    }
    count = frameWidth(v9990) << shift;
    ucPerSample = 8 >> shift;

    frameBufferSetDoubleWidth(frame, y, shift);

    if (mode == V9990_MODE_STANDBY) {
        fillLine(line, count, 0);
        return;
    }
    if (isHighScan(v9990->frameMode)) {
        drawHighScanLine(v9990, line, count, scanLine, sp);
        return;
    }

    backdrop = paletteColor(v9990, v9990->regs[R_BACKDROP]) & v9990->ysMask;
    if (!(v9990->latchControl & 0x80)) {
        fillLine(line, count, backdrop);
        return;
    }

    /* Outside the display, overscan modes show the blanking. */
    border = isOverscan(mode) ? v9990->blank : backdrop;
    if (scanLine < v9990->displayStartLine || scanLine >= v9990->displayEndLine) {
        fillLine(line, count, border);
        return;
    }

    /* Display modes that are not drawn show the backdrop. */
    calcHorizontalArea(v9990, &left, &right, &window);
    /* A wide frame places every line from the overscan display start, as
    ** its frame mode does, whatever mode the line itself is drawn in. */
    if (frameWidth(v9990) != V9990_FB_WIDTH) {
        window = overscanStart(v9990);
    }
    for (x = 0; x < count; x++) {
        int center = window + x * ucPerSample + ucPerSample / 2;
        line[x] = center >= left && center < right ? backdrop : border;
    }

    if (isBitmap(mode)) {
        drawBitmap(v9990, line, count, window - left, ucPerSample, dotW, right - left, scanLine, sp);
    }
    else {
        drawPattern(v9990, line, count, ucPerSample, window, left, right, scanLine, sp);
    }
}

/* A line is committed where the 2176 UC window starts, in wide overscan
** frames too, so that the timing does not depend on the frame width. */
static UInt32 commitTicks(V9990* v9990)
{
    int left;
    int right;
    int window;

    calcHorizontalArea(v9990, &left, &right, &window);
    return window > 0 ? (UInt32)window / 2 : 0;
}

/* Raster effects change R#13 and the palette within a frame, so captures read
** them as the last displayed line drew them. A reset or load draws off the
** emulator thread while a capture may read, so it only drops the copy there. */
static void savePictureColours(V9990* v9990)
{
    if (!emulatorIsEmuThread()) {
        v9990->picValid = 0;
        return;
    }
    v9990->picMode = v9990->mode;
    v9990->picR13  = v9990->regs[R_PALETTE_CTRL];
    memcpy(v9990->picPalette, v9990->palette, sizeof(v9990->picPalette));
    v9990->picValid = 1;
}

static void renderLines(V9990* v9990, int endLine)
{
    FrameBuffer* frame;
    int lastShown = (v9990->displayEndLine < v9990->frameLines ? v9990->displayEndLine : v9990->frameLines) - 1;
    int record;

    if (endLine > v9990->frameLines) {
        endLine = v9990->frameLines;
    }
    if (v9990->renderLine >= endLine) {
        return;
    }

    /* A reset or load draws on another thread while a capture may read the split. */
    record = 0;
    if (v9990 == theV9990) {
        if (emulatorIsEmuThread()) {
            record = splitArmed;
        }
        else {
            splitEpoch++;
        }
    }

    frame = frameBufferGetDrawFrameOf(v9990->frameBufferData);
    for (; v9990->renderLine < endLine; v9990->renderLine++) {
        int scanLine = v9990->renderLine;
        int y = scanLine - v9990->windowTopLine;

        syncMode(v9990, v9990->frameStartTime + v9990->lineZero + scanLine * v9990->lineTicks);
        if (frame != NULL && y >= 0 && y < v9990->fbLines) {
            V9990Split sp;
            int split = record && y < V9990_SHOT_ROWS;

            sp.bg     = splitBg[y < V9990_SHOT_ROWS ? y : 0];
            sp.hit    = splitHit[y < V9990_SHOT_ROWS ? y : 0];
            sp.filled = 0;
            drawLine(v9990, frame, y, scanLine, split ? &sp : NULL);
            if (split) {
                if (!sp.filled) {
                    splitFill(&sp, frameBufferGetLine(frame, y), frame->maxWidth << frameBufferGetLineShift(frame, y));
                }
                splitStamp[y] = splitEpoch;
            }
        }
        if (scanLine == lastShown) {
            savePictureColours(v9990);
            /* Tools copy the frame as it was shown; a load's redraw is not one. */
            if (v9990 == theV9990 && emulatorIsEmuThread() && !v9990->loading) {
                atShown = 1;
                emulatorTap(EMU_TAP_V9990_SHOWN);
                atShown = 0;
            }
        }
    }
}

/* Number of lines of this frame whose commit point is at or before time. */
static int committedLines(V9990* v9990, UInt32 time)
{
    Int32 t = (Int32)(time - v9990->frameStartTime - v9990->lineZero - commitTicks(v9990));

    if (t < 0 || v9990->lineTicks == 0) {
        return 0;
    }
    return t / (Int32)v9990->lineTicks + 1;
}

/* Command timing slot at t ticks from the frame start, and where it ends:
** the display lines are timed by R#8 SPD, the rest of the frame as blanking. */
static int commandSlot(V9990* v9990, Int32 t, Int32* end)
{
    Int32 start = (Int32)(v9990->lineZero + v9990->displayStartLine * v9990->lineTicks);
    Int32 stop  = (Int32)(v9990->lineZero + v9990->displayEndLine * v9990->lineTicks);

    *end = COMMAND_NO_END;
    if (!(v9990->latchControl & 0x80) || t >= stop) {
        return V9990_CMD_SLOT_BLANK;
    }
    if (t < start) {
        *end = start;
        return V9990_CMD_SLOT_BLANK;
    }
    *end = stop;
    return (v9990->regs[R_CONTROL] & 0x40) ? V9990_CMD_SLOT_DISPLAY : V9990_CMD_SLOT_SPRITES;
}

/* Runs the command engine to time, changing the slot where the display
** lines start and end. */
static void runCommand(V9990* v9990, UInt32 time)
{
    V9990Cmd* cmd = v9990->cmd;
    Int32 limit = (Int32)(time - v9990->frameStartTime);
    Int32 end;
    Int32 t;

    t = (Int32)(v9990CmdTime(cmd, NULL) - v9990->frameStartTime);
    while (v9990CmdIsRunning(cmd)) {
        v9990CmdSetTiming(cmd, commandSlot(v9990, t, &end));
        if (end >= limit) {
            break;
        }
        v9990CmdSync(cmd, v9990->frameStartTime + end);
        t = end;
    }
    v9990CmdSync(cmd, time);
}

/* Brings the command engine, the picture and the display mode up to time.
** While a command runs, each line is drawn after the engine reaches it. */
static void sync(V9990* v9990, UInt32 time)
{
    if (v9990CmdIsActive(v9990->cmd)) {
        int end = committedLines(v9990, time);

        if (end > v9990->frameLines) {
            end = v9990->frameLines;
        }
        while (v9990->renderLine < end && v9990CmdIsRunning(v9990->cmd)) {
            UInt32 lineStart = v9990->frameStartTime + v9990->lineZero +
                               v9990->renderLine * v9990->lineTicks;

            syncMode(v9990, lineStart);
            runCommand(v9990, lineStart + commitTicks(v9990));
            renderLines(v9990, v9990->renderLine + 1);
        }
        runCommand(v9990, time);
    }
    renderLines(v9990, committedLines(v9990, time));
    syncMode(v9990, time);
}

/* Arms the CE timer at the end of the running command, as far as the slots
** of this frame tell. A frame start, R#8 or a late end arms it again. */
static void scheduleCommandEnd(V9990* v9990, UInt32 now)
{
    V9990Cmd* cmd = v9990->cmd;
    UInt32 costs[3];
    UInt32 units;
    UInt32 pos;
    UInt32 avail;
    UInt32 n;
    UInt32 target;
    Int32 end;
    Int32 t;
    int half;

    boardTimerRemove(v9990->timerCe);
    units = v9990CmdUnitsLeft(cmd, costs);
    if (units == 0) {
        return;
    }

    t   = (Int32)(v9990CmdTime(cmd, &half) - v9990->frameStartTime);
    pos = 2 * (UInt32)t + half;
    for (;;) {
        UInt32 cost = costs[commandSlot(v9990, t, &end)];

        if (cost == 0) {
            return;
        }
        avail = end == COMMAND_NO_END ? 0xffffffff : 2 * (UInt32)end - pos;
        n = avail / cost;
        if (units <= n) {
            pos += units * cost;
            break;
        }
        pos   += n * cost;
        units -= n;
        t      = end;
    }

    /* The board drops a timeout before its current time, which can be later
    ** than now; one at that time still fires in this dispatch. */
    target = v9990->frameStartTime + (pos + 1) / 2;
    if ((Int32)(target - now) <= 0) {
        target = now + 1;
    }
    if ((Int32)(target - boardSystemTime()) < 0) {
        target = boardSystemTime();
    }
    boardTimerAdd(v9990->timerCe, target);
}

static void scheduleHi(V9990* v9990, UInt32 time)
{
    Int32 t = (Int32)(time - v9990->frameStartTime);
    Int32 lineTicks = (Int32)v9990->lineTicks;
    Int32 xTicks;
    Int32 target;
    int left;
    int right;
    int window;

    boardTimerRemove(v9990->timerHi);
    v9990->hiArmed = 0;

    if (v9990->pending & IRQ_HI) {
        return;
    }

    calcHorizontalArea(v9990, &left, &right, &window);
    xTicks = (left + (v9990->regs[R_INT_X] & 0x0f) * 64 * (v9990->modeMcs ? 3 : 2)) / 2;

    if (v9990->regs[R_INT_LINE_HI] & 0x80) {
        Int32 line = floorDiv(t - (Int32)v9990->lineZero - xTicks, lineTicks) + 1;
        target = (Int32)v9990->lineZero + line * lineTicks + xTicks;
    }
    else {
        Int32 line = v9990->regs[R_INT_LINE_LO] + 256 * (v9990->regs[R_INT_LINE_HI] & 0x03)
                   + overscanYOffset(v9990);
        /* As in openMSX: in overscan IL still counts from the non-overscan display
        ** (real V9990, PAL and NTSC, R#16 = 0), and IL 229 is the last line it comes
        ** on (real V9990, NTSC, R#16 = 0); that frame position applies to all but B5/B6. */
        if (!isHighScan(v9990->frameMode) &&
            v9990->displayStartLine + line >= v9990->frameLines - 3) {
            return;
        }
        target = (Int32)v9990->lineZero + (v9990->displayStartLine + line) * lineTicks + xTicks;
        if (target <= t) {
            return;
        }
    }

    /* A position beyond this frame is picked up again at the next frame start. */
    if (target >= (Int32)v9990->frameTicks) {
        return;
    }

    v9990->hiArmed = 1;
    v9990->hiTime  = v9990->frameStartTime + target;
    boardTimerAdd(v9990->timerHi, v9990->hiTime);
}

/* Sets up the frame buffer frame that this frame is drawn into, from line 0. */
static void startPicture(V9990* v9990, FrameBuffer* frame)
{
    int bitmap = isBitmap(v9990->frameMode);

    v9990->renderLine = 0;
    if (v9990 == theV9990) {
        memset(shotRowY, 0xff, sizeof(shotRowY));
        memset(shotLayerY, 0xff, sizeof(shotLayerY));
        memset(shotDotUc, 0, sizeof(shotDotUc));
        splitEpoch++;
        splitAttrValid = 0;
    }
    if (frame == NULL) {
        return;
    }

    frame->maxWidth = frameWidth(v9990);
    frameBufferSetLineCount(frame, v9990->fbLines);
    /* Neither an interlaced raster nor a B5/B6 frame leaves gaps between
    ** lines, so the display is told not to draw scanlines over them. */
    frame->interlaceRaster = v9990->latchIl || isHighScan(v9990->frameMode);
    /* EO selects the second field's lines only with IL, and only in Bx. */
    if (v9990->latchIl && bitmap && (v9990->regs[R_SCREEN_MODE1] & 0x04)) {
        frameBufferSetInterlace(frame, v9990->secondField ? INTERLACE_ODD : INTERLACE_EVEN);
    }
    else {
        frameBufferSetInterlace(frame, INTERLACE_NONE);
    }
}

/* While a superimposing presenter is shown, the blanking is transparent,
** and with R#8 YSE the YS colours are too. */
static void latchSuperimpose(V9990* v9990)
{
    int on = v9990->superimpose && v9990->presenter >= 0 &&
             videoManagerIsHandleActive(v9990->presenter);

    v9990->blank  = on ? 0x8000 : 0;
    v9990->ysMask = on && (v9990->latchControl & 0x20) ? 0xffff : 0x7fff;
}

static int displayLatched(V9990* v9990)
{
    return v9990->showOnDisplay && (v9990->latchControl & 0x80);
}

/* A DISP edge overrides any earlier menu choice. */
static void followDisplay(V9990* v9990, int wasOn)
{
    int on = displayLatched(v9990);

    if (on == wasOn) {
        return;
    }
    videoManagerClaim(v9990->videoHandle, on);
    if (boardGetVideoAutodetect() && !v9990->loading) {
        if (on) {
            videoManagerActivate(v9990->videoHandle);
        }
        else {
            videoManagerActivateDefault();
        }
    }
}

static void shotBeforeFlip(V9990* v9990);

static void frameStart(V9990* v9990, UInt32 time)
{
    int wasOn = displayLatched(v9990);

    /* Also completes a frame that a reset cut short. */
    sync(v9990, time);
    renderLines(v9990, v9990->frameLines);
    shotBeforeFlip(v9990);

    v9990->secondField     = !v9990->secondField;
    v9990->frameMode       = v9990->mode;
    v9990->latchPal        = (v9990->regs[R_SCREEN_MODE1] & 0x08) != 0;
    v9990->latchIl         = (v9990->regs[R_SCREEN_MODE1] & 0x02) != 0;
    v9990->latchSm         = (v9990->regs[R_SCREEN_MODE1] & 0x10) != 0;
    v9990->latchSm1        = (v9990->regs[R_SCREEN_MODE1] & 0x20) != 0;
    v9990->latchAdjust     = v9990->regs[R_DISPLAY_ADJ];
    v9990->latchControl    = v9990->regs[R_CONTROL];
    v9990->latchScrollAYHi = v9990->regs[R_SCROLL_AY_HI];
    v9990->latchScrollBYHi = v9990->regs[R_SCROLL_BY_HI];
    v9990->frameKeyed      = v9990->blank != 0;
    latchSuperimpose(v9990);
    if (isHighScan(v9990->frameMode)) {
        v9990->latchPal = 0;
        v9990->latchIl  = 0;
        v9990->latchSm  = 0;
        v9990->latchSm1 = 0;
    }
    v9990->frameStartTime = time;
    calcFrameGeometry(v9990);
    v9990->scrollLineA = v9990->displayStartLine;
    v9990->scrollLineB = v9990->displayStartLine;
    startPicture(v9990, frameBufferFlipDrawFrameOf(v9990->frameBufferData));
    followDisplay(v9990, wasOn);

    boardTimerAdd(v9990->timerFrame, time + v9990->frameTicks);

    v9990->viArmed = 1;
    v9990->viTime  = v9990->lineZero + v9990->displayEndLine * v9990->lineTicks;
    if (v9990->viTime >= v9990->frameTicks) {
        /* A large vertical adjust pushes the display end past the frame. */
        v9990->viTime = v9990->frameTicks - 1;
    }
    v9990->viTime += time;
    boardTimerAdd(v9990->timerVi, v9990->viTime);

    scheduleHi(v9990, time);
    scheduleCommandEnd(v9990, time);
}

static void onFrame(V9990* v9990, UInt32 time)
{
    frameStart(v9990, time);

    /* While shown, the screen is presented at this chip's frame rate. */
    if (videoManagerIsHandleActive(v9990->videoHandle) ||
        (v9990->presenter >= 0 && videoManagerIsHandleActive(v9990->presenter)))
    {
        emulatorRefreshFromSource();
        emulatorShownFrameEnded();
    }
}

static void onVi(V9990* v9990, UInt32 time)
{
    sync(v9990, time);
    v9990->viArmed = 0;
    raiseIrq(v9990, IRQ_VI);
}

static void onCommandEnd(void* ref)
{
    V9990* v9990 = (V9990*)ref;

    boardTimerRemove(v9990->timerCe);
    raiseIrq(v9990, IRQ_CE);
}

static void onCe(V9990* v9990, UInt32 time)
{
    sync(v9990, time);
    scheduleCommandEnd(v9990, time);
}

static void onHi(V9990* v9990, UInt32 time)
{
    sync(v9990, time);
    v9990->hiArmed = 0;
    raiseIrq(v9990, IRQ_HI);
}

/* P#5 at time, given the command engine's bits; computing it changes nothing. */
static UInt8 statusAt(V9990* v9990, UInt32 time, UInt8 status)
{
    UInt32 lineTicks = v9990->lineTicks;
    UInt32 pos = (time - v9990->frameStartTime) + lineTicks - v9990->lineZero;
    int y = (int)(pos / lineTicks) - 1;
    int x = (int)(pos % lineTicks) * 2;
    int left;
    int right;
    int window;

    calcHorizontalArea(v9990, &left, &right, &window);

    if (y < v9990->displayStartLine || y >= v9990->displayEndLine) {
        status |= 0x40;
    }
    if (x < left || x >= right) {
        status |= 0x20;
    }
    if (v9990->mcs) {
        status |= 0x04;
    }
    if (v9990->latchIl && v9990->secondField) {
        status |= 0x02;
    }
    return status;
}

static UInt8 readStatus(V9990* v9990, UInt32 time)
{
    return statusAt(v9990, time, v9990CmdGetStatus(v9990->cmd, time));
}

static UInt32 getVramAddress(V9990* v9990, int reg)
{
    return v9990->regs[reg] | (v9990->regs[reg + 1] << 8) | ((v9990->regs[reg + 2] & 0x07) << 16);
}

static void setVramAddress(V9990* v9990, int reg, UInt32 address)
{
    v9990->regs[reg]     = (UInt8)address;
    v9990->regs[reg + 1] = (UInt8)(address >> 8);
    v9990->regs[reg + 2] = (UInt8)(((address >> 16) & 0x07) | (v9990->regs[reg + 2] & 0x80));
}

static UInt8 readVramCpu(V9990* v9990, UInt32 address)
{
    return v9990->vram[v9990MapAddress(v9990->mode, address)];
}

/* What P#3 returns for reg; borderX is only used for R#53 and R#54. */
static UInt8 registerValue(V9990* v9990, int reg, UInt16 borderX)
{
    if (v9990->systemReset || !(regAccess[reg] & REG_R)) {
        return 0xff;
    }
    if (reg == R_CMD_BORDER_LO) {
        return (UInt8)borderX;
    }
    if (reg == R_CMD_BORDER_HI) {
        return (UInt8)(borderX >> 8);
    }
    return v9990->regs[reg];
}

static UInt8 readRegister(V9990* v9990, int reg, UInt32 time)
{
    UInt16 borderX = 0;

    if (!v9990->systemReset && (reg == R_CMD_BORDER_LO || reg == R_CMD_BORDER_HI)) {
        borderX = v9990CmdGetBorderX(v9990->cmd, time);
    }
    return registerValue(v9990, reg, borderX);
}

/* Writing the low byte of SCAY (SCBY) during the display makes the current
** line image row SCAY (SCBY), as the first display line is. */
static void restartScroll(V9990* v9990, int* restartLine, UInt32 time)
{
    Int32 t = (Int32)(time - v9990->frameStartTime) - (Int32)v9990->lineZero;
    int line = floorDiv(t, (Int32)v9990->lineTicks);

    if ((v9990->latchControl & 0x80) &&
        line >= v9990->displayStartLine && line < v9990->displayEndLine) {
        *restartLine = line;
    }
}

static void writeRegister(V9990* v9990, int reg, UInt8 value, UInt32 time)
{
    if (!(regAccess[reg] & REG_W)) {
        return;
    }

    if (reg >= 32) {
        v9990->regs[reg] = value;
        if (reg == R_CMD_OPCODE) {
            v9990CmdStart(v9990->cmd, value, calcMode(v9990), v9990->regs[R_SCREEN_MODE0], time);
            runCommand(v9990, time);
            scheduleCommandEnd(v9990, time);
        }
        else {
            v9990CmdWriteRegister(v9990->cmd, reg, value, time);
        }
        return;
    }

    v9990->regs[reg] = value & regWriteMask[reg];

    switch (reg) {
    case R_VRAM_READ + 2:
        v9990->readBuffer = readVramCpu(v9990, getVramAddress(v9990, R_VRAM_READ));
        break;
    case R_SCREEN_MODE0:
    case R_SCREEN_MODE1:
        scheduleModeChange(v9990, time);
        break;
    case R_CONTROL:
        scheduleCommandEnd(v9990, time);
        break;
    case R_INT_ENABLE:
        updateIrq(v9990);
        break;
    case R_SCROLL_AY_LO:
        restartScroll(v9990, &v9990->scrollLineA, time);
        break;
    case R_SCROLL_BY_LO:
        restartScroll(v9990, &v9990->scrollLineB, time);
        break;
    case R_INT_LINE_LO:
    case R_INT_LINE_HI:
    case R_INT_X:
        scheduleHi(v9990, time);
        break;
    }
}

static void stepPalettePointer(V9990* v9990)
{
    UInt8 ptr = v9990->regs[R_PALETTE_PTR];

    switch (ptr & 3) {
    case 0:
    case 1:  ptr += 1; break;
    case 2:  ptr += 2; break;
    default: ptr -= 3; break;
    }
    v9990->regs[R_PALETTE_PTR] = ptr;
}

static void writeInterruptFlags(V9990* v9990, UInt8 value, UInt32 time)
{
    v9990->pending &= ~value;
    updateIrq(v9990);
    scheduleHi(v9990, time);
}

UInt8 v9990ReadPort(V9990* v9990, UInt16 port)
{
    UInt32 time = boardSystemTime();
    UInt8 value;

    sync(v9990, time);

    switch (port & 0x0f) {
    case P_VRAM_DATA:
        value = v9990->readBuffer;
        if (!v9990->systemReset && !(v9990->regs[R_VRAM_READ + 2] & 0x80)) {
            UInt32 address = getVramAddress(v9990, R_VRAM_READ) + 1;
            setVramAddress(v9990, R_VRAM_READ, address);
            v9990->readBuffer = readVramCpu(v9990, address);
        }
        return value;

    case P_PALETTE_DATA:
        value = v9990->palette[v9990->regs[R_PALETTE_PTR]];
        if (!v9990->systemReset && !(v9990->regs[R_PALETTE_CTRL] & 0x10)) {
            stepPalettePointer(v9990);
        }
        return value;

    case P_COMMAND_DATA:
        return v9990CmdReadData(v9990->cmd, time);

    case P_REGISTER_DATA:
        value = readRegister(v9990, v9990->regSelect & 0x3f, time);
        if (!v9990->systemReset && !(v9990->regSelect & 0x40)) {
            v9990->regSelect = (UInt8)((v9990->regSelect + 1) & ~0x40);
        }
        return value;

    case P_STATUS:
        return readStatus(v9990, time);

    case P_INT_FLAG:
        return v9990->pending;
    }

    return 0xff;
}

void v9990WritePort(V9990* v9990, UInt16 port, UInt8 value)
{
    UInt32 time = boardSystemTime();
    int i;

    sync(v9990, time);

    switch (port & 0x0f) {
    case P_VRAM_DATA:
        if (!v9990->systemReset) {
            UInt32 address = getVramAddress(v9990, R_VRAM_WRITE);
            v9990->vram[v9990MapAddress(v9990->mode, address)] = value;
            if (!(v9990->regs[R_VRAM_WRITE + 2] & 0x80)) {
                setVramAddress(v9990, R_VRAM_WRITE, address + 1);
            }
            if (v9990CmdReadsVram(v9990->cmd)) {
                scheduleCommandEnd(v9990, time);
            }
        }
        break;

    case P_PALETTE_DATA:
        if (v9990->systemReset) {
            v9990->palette[v9990->regs[R_PALETTE_PTR]] = 0;
            break;
        }
        v9990->palette[v9990->regs[R_PALETTE_PTR]] = value & paletteMask[v9990->regs[R_PALETTE_PTR] & 3];
        stepPalettePointer(v9990);
        break;

    case P_COMMAND_DATA:
        v9990CmdWriteData(v9990->cmd, value, time);
        break;

    case P_REGISTER_DATA:
        writeRegister(v9990, v9990->regSelect & 0x3f, v9990->systemReset ? 0 : value, time);
        if (!(v9990->regSelect & 0x80)) {
            v9990->regSelect = (UInt8)((v9990->regSelect & 0xc0) | ((v9990->regSelect + 1) & 0x3f));
        }
        break;

    case P_REGISTER_SEL:
        v9990->regSelect = v9990->systemReset ? 0 : value;
        break;

    case P_INT_FLAG:
        writeInterruptFlags(v9990, value, time);
        break;

    case P_SYSTEM_CTRL:
        v9990->mcs = value & 0x01;
        scheduleModeChange(v9990, time);
        if (((value & 0x02) != 0) != v9990->systemReset) {
            v9990->systemReset = (value & 0x02) != 0;
            if (v9990->systemReset) {
                /* Palette and VRAM keep their contents. */
                for (i = 0; i < 64; i++) {
                    writeRegister(v9990, i, 0, time);
                }
                writeInterruptFlags(v9990, 0xff, time);
            }
        }
        break;
    }
}

static void powerOnVram(V9990* v9990)
{
    UInt32 i;

    for (i = 0; i < V9990_VRAM_SIZE; i += 1024) {
        memset(v9990->vram + i, 0x00, 512);
        memset(v9990->vram + i + 512, 0xff, 512);
    }
}

static void powerOnPalette(V9990* v9990)
{
    int i;

    for (i = 0; i < 64; i++) {
        v9990->palette[4 * i + 0] = 0x9f;
        v9990->palette[4 * i + 1] = 0x1f;
        v9990->palette[4 * i + 2] = 0x1f;
        v9990->palette[4 * i + 3] = 0x00;
    }
}

void v9990Reset(V9990* v9990)
{
    sync(v9990, boardSystemTime());

    memset(v9990->regs, 0, sizeof(v9990->regs));
    v9990->regSelect   = 0xff;
    v9990->readBuffer  = 0;
    v9990->pending     = 0;
    v9990->mcs         = 0;
    v9990->systemReset = 0;
    v9990->mode        = calcMode(v9990);
    v9990->modeR6      = 0;
    v9990->modeMcs     = 0;
    v9990->modePending = 0;
    v9990->secondField = 1;
    v9990CmdReset(v9990->cmd, boardSystemTime());
    boardTimerRemove(v9990->timerCe);

    updateIrq(v9990);
    frameStart(v9990, boardSystemTime());
    v9990->picValid = 0;

    /* After a reset the display is off, so a V9990 chosen by hand gives way too. */
    if (v9990->showOnDisplay && boardGetVideoAutodetect() &&
        videoManagerIsHandleActive(v9990->videoHandle))
    {
        videoManagerActivateDefault();
    }
}

static void powerOn(V9990* v9990)
{
    powerOnVram(v9990);
    powerOnPalette(v9990);
    v9990Reset(v9990);
}

#define DBG_PALETTE_NAME "Palette"

/* The registers for the views, without syncing the engine. regs[] has R#32-
** R#51 as last written; the engine moves them as it runs, so they come from it. */
static void debugRegisters(V9990* v9990, UInt8 out[64])
{
    UInt16 borderX = v9990CmdPeekBorderX(v9990->cmd);
    int i;

    memcpy(out, v9990->regs, 64);
    for (i = 32; i < R_CMD_OPCODE; i++) {
        out[i] = v9990CmdPeekRegister(v9990->cmd, i);
    }
    out[R_CMD_BORDER_LO] = (UInt8)borderX;
    out[R_CMD_BORDER_HI] = (UInt8)(borderX >> 8);
}

/* What a read of P#port would return, without its side effects. The command
** engine is not synced, so its bits are as of the last access that synced it. */
static UInt8 peekPort(V9990* v9990, int port, UInt32 time)
{
    switch (port) {
    case P_VRAM_DATA:
        return v9990->readBuffer;
    case P_PALETTE_DATA:
        return v9990->palette[v9990->regs[R_PALETTE_PTR]];
    case P_COMMAND_DATA:
        return v9990CmdPeekData(v9990->cmd);
    case P_REGISTER_DATA:
        return registerValue(v9990, v9990->regSelect & 0x3f, v9990CmdPeekBorderX(v9990->cmd));
    case P_STATUS:
        return statusAt(v9990, time, v9990CmdPeekStatus(v9990->cmd));
    case P_INT_FLAG:
        return v9990->pending;
    }
    return 0xff;
}

static void getDebugInfo(V9990* v9990, DbgDevice* dbgDevice)
{
    static const UInt8 portDirection[8] = {
        DBG_IO_READWRITE, DBG_IO_READWRITE, DBG_IO_READWRITE, DBG_IO_READWRITE,
        DBG_IO_WRITE,     DBG_IO_READ,      DBG_IO_READWRITE, DBG_IO_WRITE
    };
    UInt32 time = boardSystemTime();
    UInt8 regs[64];
    UInt8 palette[64 * 3];
    DbgRegisterBank* regBank;
    DbgIoPorts* ioPorts;
    int i;

    dbgDeviceAddMemoryBlock(dbgDevice, langDbgMemVram(), 0, 0, V9990_VRAM_SIZE, v9990->vram);

    for (i = 0; i < 64 * 3; i++) {
        palette[i] = v9990->palette[4 * (i / 3) + i % 3];
    }
    dbgDeviceAddMemoryBlock(dbgDevice, DBG_PALETTE_NAME, 0, 0, sizeof(palette), palette);

    debugRegisters(v9990, regs);
    regBank = dbgDeviceAddRegisterBank(dbgDevice, langDbgRegs(), 64);
    for (i = 0; i < 64; i++) {
        char name[8];

        sprintf(name, "R%d", i);
        dbgRegisterBankAddRegister(regBank, i, name, 8, regs[i]);
    }

    ioPorts = dbgDeviceAddIoPorts(dbgDevice, "V9990", 16);
    for (i = 0; i < 16; i++) {
        dbgIoPortsAddPort(ioPorts, i, (UInt16)(0x60 + i),
                          i < 8 ? portDirection[i] : DBG_IO_NONE, peekPort(v9990, i, time));
    }
}

static int dbgWriteMemory(V9990* v9990, char* name, void* data, int start, int size)
{
    UInt8* bytes = data;
    int i;

    if (start < 0 || size < 0) {
        return 0;
    }
    if (strcmp(name, langDbgMemVram()) == 0) {
        if (start + size > V9990_VRAM_SIZE) {
            return 0;
        }
        memcpy(v9990->vram + start, data, size);
        return 1;
    }
    if (strcmp(name, DBG_PALETTE_NAME) == 0) {
        if (start + size > 64 * 3) {
            return 0;
        }
        for (i = start; i < start + size; i++) {
            v9990->palette[4 * (i / 3) + i % 3] = bytes[i - start] & paletteMask[i % 3];
            v9990->picPalette[4 * (i / 3) + i % 3] = bytes[i - start] & paletteMask[i % 3];
        }
        return 1;
    }
    return 0;
}

/* Goes through the normal register write. The command registers live in the
** engine and R#52 would start a command, so R#32 and above are refused. */
static int dbgWriteRegister(V9990* v9990, char* name, int regIndex, UInt32 value)
{
    UInt32 time = boardSystemTime();

    if (regIndex < 0 || regIndex >= 32 || !(regAccess[regIndex] & REG_W)) {
        return 0;
    }
    sync(v9990, time);
    writeRegister(v9990, regIndex, (UInt8)value, time);
    if (regIndex == R_PALETTE_CTRL) {
        v9990->picR13 = v9990->regs[R_PALETTE_CTRL];
    }
    return 1;
}

int v9990DebugCount(void)
{
    return theV9990 != NULL ? 1 : 0;
}

int v9990DebugCapture(int index, V9990DebugState* out)
{
    V9990* v9990 = index == 0 ? theV9990 : NULL;
    UInt32 time = boardSystemTime();
    int pic;
    int i;

    if (v9990 == NULL) {
        out->valid = 0;
        return 0;
    }
    /* At the last displayed line, the status raster bits read as at its
    ** commit point, whichever access or timer drew it. */
    if (atShown) {
        time = v9990->frameStartTime + v9990->lineZero +
               v9990->renderLine * v9990->lineTicks + commitTicks(v9990);
    }
    pic = v9990->picValid && v9990->picMode == v9990->mode;

    out->valid       = 1;
    out->id          = (UInt32)v9990->debugHandle + 1;
    strcpy(out->name, "V9990");
    out->mode        = v9990->mode;
    /* A CPU access syncs first, so a mode change due by now is the one it maps with. */
    out->cpuMode     = modeDue(v9990, boardSystemTime()) ? calcMode(v9990) : v9990->mode;
    out->commandActive = v9990CmdIsActive(v9990->cmd);
    out->frameMode   = v9990->frameMode;
    out->modeR6      = v9990->modeR6;
    out->mcs         = v9990->mcs;
    out->isPal       = v9990->latchPal;
    out->interlace   = v9990->latchIl;
    out->secondField = v9990->secondField;
    out->displayOn   = (v9990->latchControl & 0x80) != 0;
    out->scrollAYHi  = v9990->latchScrollAYHi;
    out->scrollBYHi  = v9990->latchScrollBYHi;

    debugRegisters(v9990, out->regs);
    out->liveR13 = v9990->regs[R_PALETTE_CTRL];
    if (pic) {
        out->regs[R_PALETTE_CTRL] = v9990->picR13;
    }
    for (i = 0; i < 16; i++) {
        out->ports[i] = peekPort(v9990, i, time);
    }
    memcpy(out->palette, pic ? v9990->picPalette : v9990->palette, sizeof(out->palette));
    memcpy(out->vram, v9990->vram, V9990_VRAM_SIZE);
    return 1;
}

/* Frames the chip goes on copying after a capture asked for its picture.
** A frame is copied once the copy before it was read, or after SHOT_EVERY
** frames, so turbo speed does not copy every frame. */
#define SHOT_WANT_FRAMES 60
#define SHOT_EVERY       4

/* The frame theV9990 completed last, copied right before its flip while
** wanted: with one frame buffer frame the flip hands that frame back to be
** drawn over. Emulator thread only. */
static V9990FrameShot shotBuf;
static UInt32 shotOwner;
static UInt32 shotFrames;
static int    shotWant;
static int    shotRead;

static void shotCopyRow(V9990FrameShot* out, int y, FrameBuffer* frame)
{
    int shift = frameBufferGetLineShift(frame, y);
    int width = frame->maxWidth << shift;

    if (width > V9990_SHOT_WIDTH) {
        width = V9990_SHOT_WIDTH;
    }
    out->shift[y] = (UInt8)shift;
    out->width[y] = (UInt16)width;
    memcpy(out->pix[y], frameBufferGetLine(frame, y), width * sizeof(UInt16));
}

/* The geometry and split of row y of the frame in progress, after shotCopyRow. */
static void shotCopyLive(V9990FrameShot* out, int y)
{
    out->dotOrg[y]   = shotDotOrg[y];
    out->dotUc[y]    = shotDotUc[y];
    out->sampleUc[y] = shotSampleUc[y];
    out->splitRow[y] = splitStamp[y] == splitEpoch;
    if (out->splitRow[y]) {
        memcpy(out->bg[y], splitBg[y], out->width[y] * sizeof(UInt16));
        memcpy(out->hit[y], splitHit[y], out->width[y]);
    }
}

static void shotSetLayout(V9990FrameShot* out, V9990* v9990, FrameBuffer* frame)
{
    out->frameStart       = v9990->frameStartTime;
    out->rows             = frameBufferGetLineCount(frame);
    out->rows             = out->rows < V9990_SHOT_ROWS ? out->rows : V9990_SHOT_ROWS;
    out->frameMode        = v9990->frameMode;
    out->interlace        = frame->interlace;
    out->interlaceRaster  = frame->interlaceRaster;
    out->secondField      = v9990->secondField;
    out->frameLines       = v9990->frameLines;
    out->windowTopLine    = v9990->windowTopLine;
    out->displayStartLine = v9990->displayStartLine;
    out->displayEndLine   = v9990->displayEndLine;
}

static void shotCopyLayout(V9990FrameShot* out, const V9990FrameShot* from)
{
    out->rows             = from->rows;
    out->frameMode        = from->frameMode;
    out->interlace        = from->interlace;
    out->interlaceRaster  = from->interlaceRaster;
    out->secondField      = from->secondField;
    out->frameLines       = from->frameLines;
    out->windowTopLine    = from->windowTopLine;
    out->displayStartLine = from->displayStartLine;
    out->displayEndLine   = from->displayEndLine;
}

/* Called before the frame buffer flips, with the frame's layout still set.
** A reset or a loaded state flips on the UI thread while paused, when a
** capture may be reading shotBuf: that frame is only counted. */
static void shotBeforeFlip(V9990* v9990)
{
    FrameBuffer* frame;
    int y;

    if (v9990 != theV9990) {
        return;
    }
    shotFrames++;
    if (shotWant <= 0 || !emulatorIsEmuThread()) {
        return;
    }
    shotWant--;
    if (shotBuf.valid && !shotRead && shotFrames - shotBuf.seq < SHOT_EVERY) {
        return;
    }
    frame = frameBufferGetDrawFrameOf(v9990->frameBufferData);
    if (frame == NULL) {
        return;
    }
    shotBuf.valid = 0;
    shotSetLayout(&shotBuf, v9990, frame);
    shotBuf.sprSplit = splitArmed != 0;
    shotBuf.sprAttrValid = splitAttrValid;
    memcpy(shotBuf.sprAttr, splitAttr, sizeof(splitAttr));
    for (y = 0; y < shotBuf.rows; y++) {
        shotCopyRow(&shotBuf, y, frame);
        shotCopyLive(&shotBuf, y);
    }
    memcpy(shotBuf.rowY, shotRowY, sizeof(shotRowY));
    memcpy(shotBuf.rowX, shotRowX, sizeof(shotRowX));
    memcpy(shotBuf.layerY, shotLayerY, sizeof(shotLayerY));
    memcpy(shotBuf.layerX, shotLayerX, sizeof(shotLayerX));
    shotBuf.seq   = shotFrames;
    shotOwner     = (UInt32)v9990->debugHandle + 1;
    shotRead      = 0;
    shotBuf.valid = 1;
}

void v9990SprSplitArm(int on)
{
    if (on) {
        splitArmCount++;
    }
    else if (splitArmCount > 0) {
        splitArmCount--;
    }
    splitArmed = splitArmCount > 0;
}

/* At the last displayed line, the frame shown; running, the last one copied.
** Paused, the rows drawn so far come from the frame in progress, the others from
** the copy or else the frame buffer frame last completed, which may be blended. */
int v9990DebugCaptureFrame(int index, V9990FrameShot* out)
{
    V9990* v9990 = index == 0 ? theV9990 : NULL;
    FrameBuffer* draw = NULL;
    FrameBuffer* prev = NULL;
    int have;
    int fits;
    int y;
    int k;

    out->valid = 0;
    if (v9990 == NULL) {
        return 0;
    }
    shotWant = SHOT_WANT_FRAMES;
    have = shotBuf.valid && shotOwner == (UInt32)v9990->debugHandle + 1;

    out->ended    = atShown || emulatorGetState() != EMU_PAUSED;
    out->drawnRow = 0;
    if (atShown) {
        draw = frameBufferGetDrawFrameOf(v9990->frameBufferData);
        if (draw == NULL) {
            return 0;
        }
    }
    else if (!out->ended) {
        draw = frameBufferGetDrawFrameOf(v9990->frameBufferData);
        if (!have) {
            prev = frameBufferGetLastCompletedOf(v9990->frameBufferData);
        }
    }
    if (draw != NULL) {
        int rows = frameBufferGetLineCount(draw);
        int row  = v9990->renderLine + atShown - v9990->windowTopLine;
        rows = rows < V9990_SHOT_ROWS ? rows : V9990_SHOT_ROWS;
        out->drawnRow = row < 0 ? 0 : row < rows ? row : rows;
    }
    out->behind      = have && !atShown ? (int)(shotFrames - shotBuf.seq) : 0;
    out->stale       = !atShown && (!have || out->behind > SHOT_EVERY);
    out->restMissing = !atShown && !have && prev == NULL;
    out->seq         = atShown ? shotFrames + 1 : have ? shotBuf.seq : 0;
    if (out->drawnRow > 0 || atShown) {
        shotSetLayout(out, v9990, draw);
    }
    else if (have) {
        /* Nothing drawn yet this frame: every row and the layout are the copy's. */
        shotCopyLayout(out, &shotBuf);
        out->frameStart = out->ended ? shotBuf.frameStart : v9990->frameStartTime;
    }
    else if (prev != NULL) {
        /* The layout of the frame in progress, as the frame before is not known. */
        shotSetLayout(out, v9990, prev);
    }
    else {
        return 0;
    }
    /* At the shown tap the copy is read only for the border rows below: a frame
    ** that does not need them leaves the next copy to SHOT_EVERY. */
    if (have && !atShown) {
        shotRead = 1;
    }

    out->sprSplit = splitArmed != 0;
    /* Paused, the table of the frame in progress once its first display line is drawn. */
    out->sprAttrValid = 0;
    if (out->drawnRow > 0 && splitAttrValid) {
        out->sprAttrValid = splitAttrValid;
        memcpy(out->sprAttr, splitAttr, sizeof(splitAttr));
    }
    else if (have && !atShown && shotBuf.sprAttrValid) {
        out->sprAttrValid = shotBuf.sprAttrValid;
        memcpy(out->sprAttr, shotBuf.sprAttr, sizeof(splitAttr));
    }
    /* Where row 0 is displayed, the border below is the copy's, from a frame of this geometry. */
    fits = have && shotBuf.rows == out->rows && shotBuf.frameMode == out->frameMode &&
           shotBuf.frameLines == out->frameLines && shotBuf.windowTopLine == out->windowTopLine &&
           shotBuf.displayEndLine == out->displayEndLine;
    for (y = 0; y < out->rows; y++) {
        out->rowY[y] = 0xffff;
        out->rowX[y] = 0;
        for (k = 0; k < 2; k++) {
            out->layerY[k][y] = 0xffff;
            out->layerX[k][y] = 0;
        }
        out->dotUc[y]    = 0;
        out->splitRow[y] = 0;
        if (y < out->drawnRow) {
            shotCopyRow(out, y, draw);
            shotCopyLive(out, y);
            out->rowY[y] = shotRowY[y];
            out->rowX[y] = shotRowX[y];
            for (k = 0; k < 2; k++) {
                out->layerY[k][y] = shotLayerY[k][y];
                out->layerX[k][y] = shotLayerX[k][y];
            }
        }
        else if (atShown && out->drawnRow > 0 && out->windowTopLine < out->displayStartLine) {
            /* Below the last displayed line there is only border, drawn as row 0 is. */
            out->shift[y] = out->shift[0];
            out->width[y] = out->width[0];
            memcpy(out->pix[y], out->pix[0], out->width[0] * sizeof(UInt16));
        }
        else if (atShown && fits && y < shotBuf.rows) {
            shotRead      = 1;
            out->shift[y] = shotBuf.shift[y];
            out->width[y] = shotBuf.width[y];
            memcpy(out->pix[y], shotBuf.pix[y], shotBuf.width[y] * sizeof(UInt16));
        }
        else if (have && !atShown && y < shotBuf.rows) {
            out->shift[y] = shotBuf.shift[y];
            out->width[y] = shotBuf.width[y];
            out->rowY[y]  = shotBuf.rowY[y];
            out->rowX[y]  = shotBuf.rowX[y];
            /* A copy of a frame in another mode holds layer lines of another geometry. */
            if (shotBuf.frameMode == out->frameMode) {
                for (k = 0; k < 2; k++) {
                    out->layerY[k][y] = shotBuf.layerY[k][y];
                    out->layerX[k][y] = shotBuf.layerX[k][y];
                }
            }
            memcpy(out->pix[y], shotBuf.pix[y], shotBuf.width[y] * sizeof(UInt16));
            out->dotOrg[y]   = shotBuf.dotOrg[y];
            out->dotUc[y]    = shotBuf.dotUc[y];
            out->sampleUc[y] = shotBuf.sampleUc[y];
            out->splitRow[y] = shotBuf.splitRow[y];
            if (out->splitRow[y]) {
                memcpy(out->bg[y], shotBuf.bg[y], shotBuf.width[y] * sizeof(UInt16));
                memcpy(out->hit[y], shotBuf.hit[y], shotBuf.width[y]);
            }
        }
        else if (prev != NULL && y < frameBufferGetLineCount(prev)) {
            shotCopyRow(out, y, prev);
        }
        else {
            int x;
            out->shift[y] = 0;
            out->width[y] = V9990_FB_WIDTH;
            for (x = 0; x < V9990_FB_WIDTH; x++) {
                out->pix[y][x] = 0x8000;
            }
        }
    }
    out->valid = 1;
    return 1;
}


V9990* v9990Create(void)
{
    VideoCallbacks videoCallbacks = { NULL, NULL, 1, 1 };
    DebugCallbacks debugCallbacks = { getDebugInfo, dbgWriteMemory, dbgWriteRegister, NULL };
    V9990* v9990 = calloc(1, sizeof(V9990));

    v9990->vram = malloc(V9990_VRAM_SIZE);
    v9990->cmd  = v9990CmdCreate(v9990->vram, onCommandEnd, v9990);

    v9990->timerFrame = boardTimerCreate(onFrame, v9990);
    v9990->timerVi    = boardTimerCreate(onVi, v9990);
    v9990->timerHi    = boardTimerCreate(onHi, v9990);
    v9990->timerCe    = boardTimerCreate(onCe, v9990);

    v9990->frameBufferData = frameBufferDataCreate(V9990_FB_WIDTH, V9990_FB_LINES, 1);

    /* Not registered yet: no handle for calcFrameGeometry to report the rate to. */
    v9990->videoHandle = -1;
    v9990->presenter   = -1;
    v9990->ysMask      = 0x7fff;
    powerOn(v9990);

    v9990->videoHandle = videoManagerRegister("V9990", v9990->frameBufferData, &videoCallbacks, v9990);
    reportRates(v9990, v9990->videoHandle);

    v9990->debugHandle = debugDeviceRegister(DBGTYPE_VIDEO, "V9990", &debugCallbacks, v9990);

    PUBLISH_BARRIER();
    atShown  = 0;
    theV9990 = v9990;
    /* Its first frame started before it became theV9990. */
    memset(shotRowY, 0xff, sizeof(shotRowY));
    memset(shotLayerY, 0xff, sizeof(shotLayerY));
    memset(shotDotUc, 0, sizeof(shotDotUc));
    splitEpoch++;
    splitAttrValid = 0;

    return v9990;
}

void v9990SetShowOnDisplay(V9990* v9990, int enable)
{
    v9990->showOnDisplay = enable;
    videoManagerClaim(v9990->videoHandle, displayLatched(v9990));
}

int v9990GetVideoHandle(V9990* v9990)
{
    return v9990->videoHandle;
}

V9990Mode v9990GetShownMode(int* superimposed)
{
    V9990* v9990 = theV9990;

    *superimposed = 0;
    if (v9990 == NULL) {
        return V9990_MODE_NONE;
    }
    if (v9990->presenter >= 0 && videoManagerIsHandleActive(v9990->presenter)) {
        *superimposed = v9990->superimpose;
        return v9990->frameMode;
    }
    if (videoManagerIsHandleActive(v9990->videoHandle)) {
        return v9990->frameMode;
    }
    return V9990_MODE_NONE;
}

int v9990IsPresent(void)
{
    return theV9990 != NULL;
}

int v9990IsFrameKeyed(V9990* v9990)
{
    return v9990->frameKeyed;
}

void v9990SetPresenter(V9990* v9990, int handle, int superimpose)
{
    v9990->presenter   = handle;
    v9990->superimpose = superimpose;
    reportRates(v9990, handle);
}

void v9990Destroy(V9990* v9990)
{
    if (theV9990 == v9990) {
        theV9990 = NULL;
    }
    /* Removing the cartridge while paused runs this on the UI thread. */
    emulatorTapBarrier();
    debugDeviceUnregister(v9990->debugHandle);

    boardTimerDestroy(v9990->timerFrame);
    boardTimerDestroy(v9990->timerVi);
    boardTimerDestroy(v9990->timerHi);
    boardTimerDestroy(v9990->timerCe);

    boardClearInt(BOARD_INT_V9990);

    videoManagerUnregister(v9990->videoHandle);
    frameBufferDataDestroy(v9990->frameBufferData);

    v9990CmdDestroy(v9990->cmd);
    free(v9990->vram);
    free(v9990);
}

void v9990SaveState(V9990* v9990)
{
    SaveState* state = saveStateOpenForWrite("V9990");

    saveStateSetBuffer(state, "regs",    v9990->regs,    sizeof(v9990->regs));
    saveStateSetBuffer(state, "palette", v9990->palette, sizeof(v9990->palette));

    saveStateSet(state, "regSelect",       v9990->regSelect);
    saveStateSet(state, "readBuffer",      v9990->readBuffer);
    saveStateSet(state, "pending",         v9990->pending);
    saveStateSet(state, "mcs",             v9990->mcs);
    saveStateSet(state, "systemReset",     v9990->systemReset);
    saveStateSet(state, "mode",            v9990->mode);
    saveStateSet(state, "modeR6",          v9990->modeR6);
    saveStateSet(state, "modeMcs",         v9990->modeMcs);
    saveStateSet(state, "modePending",     v9990->modePending);
    saveStateSet(state, "modeApplyTime",   v9990->modeApplyTime);
    saveStateSet(state, "frameStartTime",  v9990->frameStartTime);
    saveStateSet(state, "secondField",     v9990->secondField);
    saveStateSet(state, "latchPal",        v9990->latchPal);
    saveStateSet(state, "latchIl",         v9990->latchIl);
    saveStateSet(state, "latchSm",         v9990->latchSm);
    saveStateSet(state, "latchSm1",        v9990->latchSm1);
    saveStateSet(state, "latchAdjust",     v9990->latchAdjust);
    saveStateSet(state, "latchControl",    v9990->latchControl);
    saveStateSet(state, "latchScrollAYHi", v9990->latchScrollAYHi);
    saveStateSet(state, "latchScrollBYHi", v9990->latchScrollBYHi);
    saveStateSet(state, "frameMode",       v9990->frameMode);
    saveStateSet(state, "viArmed",         v9990->viArmed);
    saveStateSet(state, "viTime",          v9990->viTime);
    saveStateSet(state, "hiArmed",         v9990->hiArmed);
    saveStateSet(state, "hiTime",          v9990->hiTime);
    saveStateSet(state, "scrollLineA",     v9990->scrollLineA);
    saveStateSet(state, "scrollLineB",     v9990->scrollLineB);

    saveStateClose(state);

    state = saveStateOpenForWrite("V9990Vram");
    saveStateSetBuffer(state, "vram", v9990->vram, V9990_VRAM_SIZE);
    saveStateClose(state);

    v9990CmdSaveState(v9990->cmd);
}

void v9990LoadState(V9990* v9990)
{
    SaveState* state = saveStateOpenForRead("V9990");

    /* A state saved before the cartridge was inserted (rewind across a hot
    ** insert) has no section: start from power-on, as an insert does. */
    if (saveStateIsEmpty(state)) {
        saveStateClose(state);
        powerOn(v9990);
        return;
    }

    saveStateGetBuffer(state, "regs",    v9990->regs,    sizeof(v9990->regs));
    saveStateGetBuffer(state, "palette", v9990->palette, sizeof(v9990->palette));
    v9990->picValid = 0;

    v9990->regSelect       = (UInt8)saveStateGet(state, "regSelect",       0xff);
    v9990->readBuffer      = (UInt8)saveStateGet(state, "readBuffer",      0);
    v9990->pending         = (UInt8)saveStateGet(state, "pending",         0);
    v9990->mcs             = (UInt8)saveStateGet(state, "mcs",             0);
    v9990->systemReset     = (UInt8)saveStateGet(state, "systemReset",     0);
    v9990->mode            = (V9990Mode)saveStateGet(state, "mode",        V9990_MODE_P1);
    v9990->modeR6          = (UInt8)saveStateGet(state, "modeR6",   v9990->regs[R_SCREEN_MODE0]);
    v9990->modeMcs         = saveStateGet(state, "modeMcs",         0);
    v9990->modePending     = saveStateGet(state, "modePending",     0);
    v9990->modeApplyTime   = saveStateGet(state, "modeApplyTime",   0);
    v9990->frameStartTime  = saveStateGet(state, "frameStartTime",  boardSystemTime());
    v9990->secondField     = saveStateGet(state, "secondField",     0);
    v9990->latchPal        = saveStateGet(state, "latchPal",        0);
    v9990->latchIl         = saveStateGet(state, "latchIl",         0);
    v9990->latchSm         = saveStateGet(state, "latchSm",         0);
    v9990->latchSm1        = saveStateGet(state, "latchSm1",        0);
    v9990->latchAdjust     = (UInt8)saveStateGet(state, "latchAdjust",     0);
    v9990->latchControl    = (UInt8)saveStateGet(state, "latchControl",    0);
    v9990->latchScrollAYHi = (UInt8)saveStateGet(state, "latchScrollAYHi", 0);
    v9990->latchScrollBYHi = (UInt8)saveStateGet(state, "latchScrollBYHi", 0);
    v9990->frameMode       = (V9990Mode)saveStateGet(state, "frameMode",   V9990_MODE_P1);
    v9990->viArmed         = saveStateGet(state, "viArmed",         0);
    v9990->viTime          = saveStateGet(state, "viTime",          0);
    v9990->hiArmed         = saveStateGet(state, "hiArmed",         0);
    v9990->hiTime          = saveStateGet(state, "hiTime",          0);
    v9990->scrollLineA     = saveStateGet(state, "scrollLineA",     -1);
    v9990->scrollLineB     = saveStateGet(state, "scrollLineB",     -1);

    saveStateClose(state);

    state = saveStateOpenForRead("V9990Vram");
    if (saveStateIsEmpty(state)) {
        powerOnVram(v9990);
    }
    else {
        saveStateGetBuffer(state, "vram", v9990->vram, V9990_VRAM_SIZE);
    }
    saveStateClose(state);

    v9990CmdLoadState(v9990->cmd, boardSystemTime());

    calcFrameGeometry(v9990);
    latchSuperimpose(v9990);
    if (v9990->scrollLineA < 0) {
        v9990->scrollLineA = v9990->displayStartLine;
    }
    if (v9990->scrollLineB < 0) {
        v9990->scrollLineB = v9990->displayStartLine;
    }

    /* The shown source is restored by the video manager, not switched here. */
    videoManagerClaim(v9990->videoHandle, displayLatched(v9990));

    /* The frame buffer is not saved: redraw this frame from its first line. */
    startPicture(v9990, frameBufferGetDrawFrameOf(v9990->frameBufferData));

    /* A snapshot can be taken while timers that were already due had not run.
    ** The board drops timers in the past, so their events happen here. */
    if (v9990->viArmed && (Int32)(v9990->viTime - boardSystemTime()) <= 0) {
        v9990->viArmed  = 0;
        v9990->pending |= IRQ_VI;
    }
    if (v9990->hiArmed && (Int32)(v9990->hiTime - boardSystemTime()) <= 0) {
        v9990->hiArmed  = 0;
        v9990->pending |= IRQ_HI;
    }
    if ((Int32)(v9990->frameStartTime + v9990->frameTicks - boardSystemTime()) <= 0) {
        v9990->loading = 1;
        frameStart(v9990, v9990->frameStartTime + v9990->frameTicks);
        v9990->loading = 0;
        updateIrq(v9990);
        return;
    }

    boardTimerAdd(v9990->timerFrame, v9990->frameStartTime + v9990->frameTicks);
    if (v9990->viArmed) {
        boardTimerAdd(v9990->timerVi, v9990->viTime);
    }
    else {
        boardTimerRemove(v9990->timerVi);
    }
    if (v9990->hiArmed) {
        boardTimerAdd(v9990->timerHi, v9990->hiTime);
    }
    else {
        boardTimerRemove(v9990->timerHi);
    }
    scheduleCommandEnd(v9990, boardSystemTime());

    updateIrq(v9990);
}
