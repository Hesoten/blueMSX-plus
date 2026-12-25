/*****************************************************************************
**
** FM channels in the Audio Viewer: connection, envelopes, waves, and the rhythm.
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
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "FmTiles.h"
#include "ImGuiWidgets.h"
#include "ToolText.h"
#include "Sound/ChipInfo.h"
#include "Sound/SampleScope.h"
#include "Sound/SoundFeed.h"
#include "Sound/SoundPitch.h"
extern "C" {
#include "SoundOpl.h"
}

namespace sound {

static const float STEP_DB = 0.375f, SILENT_DB = 48;
static const int   PAD_ITEM = 200;

/* An operator as any FM chip has it. Rates from 0, never, to 1, the fastest; levels as attenuations in dB. */
struct FmOperator {
    float attack, decay, fall, release;     /* fall: while the key is held after the decay; release < 0: the key does not end it */
    float sustainDb;
    float envelopeDb, totalDb;              /* the envelope now, and what its settings add to it */
    int   stage;                            /* SOUND_OFF to SOUND_RELEASE */
    int   wave;                             /* as SoundFmOperator has it */
    int   raised;                           /* the same */
};

/* How the operators of a channel are connected, in boxes: at counts columns from the left and rows from the middle. */
struct Connection {
    int operators;
    struct { float x, y; } at[4];
    struct { int from, to; } link[3];
    int links;
    int heard;              /* bit n: operator n goes out */
};

struct FmChannel {
    FmOperator  op[4];
    const Connection* connection;
    float       hz;         /* what is heard as its note; 0: no such channel now */
    int         feedback;   /* 0 to 7 */
    bool        idle;       /* not used in the chip's current mode */
    bool        hidden;     /* its operators belong to another channel */
    int         keyOns;     /* changes with each key-on */
    int         patch;      /* a built-in sound's number, 0 for the program's own; -1: the chip has none */
    const char* patchName;
    bool        panned;
    int         pan;
};

static float amplitudeOf(float db)
{
    return db < 93 ? powf(10, -db / 20) : 0;
}

/* What an operator puts out, 0 to 1. */
static float outputOf(const FmOperator& op)
{
    return op.stage == SOUND_OFF ? 0 : amplitudeOf(op.envelopeDb + op.totalDb);
}

/* How much a modulator changes the sound, 0 to 1: none from FM_QUIET_DB down, as the note shows. */
static float modulationOf(const FmOperator& op)
{
    return op.stage == SOUND_OFF ? 0 : fmaxf(0, 1 - (op.envelopeDb + op.totalDb) / look::FM_QUIET_DB);
}

static float outputOf(const FmChannel& c)
{
    float loudest = 0;
    for (int i = 0; i < c.connection->operators; i++) {
        if (c.connection->heard >> i & 1) loudest = fmaxf(loudest, outputOf(c.op[i]));
    }
    return loudest;
}

/* ---- from the chips' states -------------------------------------------- */

static const Connection twoOperators[2] = {
    { 2, { { 0, 0 }, { 1, 0 } }, { { 0, 1 } }, 1, 2 },
    { 2, { { 0, -0.5f }, { 0, 0.5f } }, {}, 0, 3 }
};
static const Connection oplFour[4] = {
    { 4, { { 0, 0 }, { 1, 0 }, { 2, 0 }, { 3, 0 } }, { { 0, 1 }, { 1, 2 }, { 2, 3 } }, 3, 8 },
    { 4, { { 0, -0.5f }, { 1, -0.5f }, { 0, 0.5f }, { 1, 0.5f } }, { { 0, 1 }, { 2, 3 } }, 2, 10 },
    { 4, { { 2, -0.5f }, { 0, 0.5f }, { 1, 0.5f }, { 2, 0.5f } }, { { 1, 2 }, { 2, 3 } }, 2, 9 },
    { 4, { { 1, -1 }, { 0, 0 }, { 1, 0 }, { 1, 1 } }, { { 1, 2 } }, 1, 13 }
};
static const Connection opmFour[8] = {
    { 4, { { 0, 0 }, { 1, 0 }, { 2, 0 }, { 3, 0 } }, { { 0, 1 }, { 1, 2 }, { 2, 3 } }, 3, 8 },
    { 4, { { 0, -0.5f }, { 0, 0.5f }, { 1, 0 }, { 2, 0 } }, { { 0, 2 }, { 1, 2 }, { 2, 3 } }, 3, 8 },
    { 4, { { 1, -0.5f }, { 0, 0.5f }, { 1, 0.5f }, { 2, 0 } }, { { 1, 2 }, { 2, 3 }, { 0, 3 } }, 3, 8 },
    { 4, { { 0, -0.5f }, { 1, -0.5f }, { 1, 0.5f }, { 2, 0 } }, { { 0, 1 }, { 1, 3 }, { 2, 3 } }, 3, 8 },
    { 4, { { 0, -0.5f }, { 1, -0.5f }, { 0, 0.5f }, { 1, 0.5f } }, { { 0, 1 }, { 2, 3 } }, 2, 10 },
    { 4, { { 0, 0 }, { 1, -1 }, { 1, 0 }, { 1, 1 } }, { { 0, 1 }, { 0, 2 }, { 0, 3 } }, 3, 14 },
    { 4, { { 0, -1 }, { 1, -1 }, { 1, 0 }, { 1, 1 } }, { { 0, 1 } }, 1, 14 },
    { 4, { { 0, -1.5f }, { 0, -0.5f }, { 0, 0.5f }, { 0, 1.5f } }, {}, 0, 15 }
};

/* The tone of what is loud enough to count, from the base tone and twice each operator's multiple. One raised by
** another amount than the loudest that is heard has no common tone with it. */
static float toneOf(const FmChannel& c, float baseHz, const int* twice)
{
    const Connection& d = *c.connection;
    int   used = 0, some[4], n = 0, lead = 0;
    float loudest = -1;

    for (int i = 0; i < d.operators; i++) {
        if (c.op[i].stage != SOUND_OFF && c.op[i].envelopeDb + c.op[i].totalDb <= look::FM_QUIET_DB) used |= 1 << i;
    }
    used |= used & d.heard ? 0 : d.heard;
    for (int i = 0; i < d.operators; i++) {
        if ((used & d.heard) >> i & 1 && outputOf(c.op[i]) > loudest) {
            loudest = outputOf(c.op[i]);
            lead    = i;
        }
    }
    for (int i = 0; i < d.operators; i++) {
        if (used >> i & 1 && c.op[i].raised == c.op[lead].raised) some[n++] = twice[i];
    }
    return fmToneHz(baseHz, some, n) * powf(2, c.op[lead].raised / 768.0f);
}

/* keyed: letting the key go releases it. held: the note's sustain is switched on. */
static FmOperator operatorOf(const SoundOperator& s, bool keyed, bool held)
{
    FmOperator op;
    op.attack     = s.ar / 15.0f;
    op.decay      = s.dr / 15.0f;
    op.fall       = s.sustained ? 0 : s.rr / 15.0f;
    op.release    = !keyed ? -1 : (held ? 5 : s.sustained ? s.rr : 7) / 15.0f;
    op.sustainDb  = s.sl * 3.0f;
    op.envelopeDb = s.envelope * STEP_DB;
    op.totalDb    = s.total * STEP_DB;
    op.stage      = s.stage;
    op.wave       = s.wave;
    op.raised     = 0;
    return op;
}

static FmChannel channelOf(const SoundOpllState& s, int i)
{
    FmChannel c = {};
    bool held = (s.regs[0x20 + i] & 0x20) != 0;
    int  twice[2] = { soundOplTwice(s.op[i][0].multi), soundOplTwice(s.op[i][1].multi) };

    c.connection = &twoOperators[0];
    c.op[0]     = operatorOf(s.op[i][0], false, held);
    c.op[1]     = operatorOf(s.op[i][1], true, held);
    c.feedback  = s.feedback[i];
    c.idle      = i >= 6 && (s.regs[0x0e] & 0x20) != 0;
    c.keyOns    = s.keyOns[i];
    c.patch     = s.regs[0x30 + i] >> 4;
    c.patchName = s.bank[i] == 0 || c.patch == 0 ? opllPatchName(c.patch) : "";
    c.hz        = toneOf(c, opllBaseHz(s, i), twice);
    c.panned    = s.panned != 0;
    c.pan       = s.pan[i];
    return c;
}

static FmOperator operatorOf(const SoundFmOperator& s)
{
    FmOperator op;
    op.attack     = s.attack / 63.0f;
    op.decay      = s.decay / 63.0f;
    op.fall       = s.fall / 63.0f;
    op.release    = s.release / 63.0f;
    op.sustainDb  = s.sustainDb;
    op.envelopeDb = s.envelope / 32.0f;
    op.totalDb    = s.total / 32.0f;
    op.stage      = s.stage;
    op.wave       = s.wave;
    op.raised     = s.raised;
    return op;
}

static FmChannel channelOf(const SoundFmState& s, int i)
{
    const SoundFmChannel& from = s.ch[i];
    FmChannel c = {};
    int  twice[4];

    c.connection = from.operators == 4 ? (s.opm ? &opmFour[from.connection & 7] : &oplFour[from.connection & 3]) : &twoOperators[from.connection & 1];
    for (int n = 0; n < 4; n++) {
        c.op[n]  = operatorOf(from.op[n]);
        twice[n] = from.op[n].twice;
    }
    c.hidden    = from.operators == 0;
    c.feedback  = from.feedback;
    c.idle      = from.idle != 0;
    c.keyOns    = from.keyOns;
    c.patch     = -1;
    c.hz        = toneOf(c, from.hz, twice);
    c.panned    = s.panned != 0;
    c.pan       = from.pan;
    return c;
}

/* ---- operators --------------------------------------------------------- */

/* One period of an operator's wave, x 0 to 1; those of the OPL3 in its order. */
static float waveAt(int wave, float x)
{
    const float turn = 2 * 3.14159265f;
    float sine = sinf(x * turn);

    switch (wave) {
    case 1: return sine > 0 ? sine : 0;
    case 2: return fabsf(sine);
    case 3: return fmodf(x, 0.5f) < 0.25f ? fabsf(sine) : 0;
    case 4: return x < 0.5f ? sinf(2 * x * turn) : 0;
    case 5: return x < 0.5f ? fabsf(sinf(2 * x * turn)) : 0;
    case 6: return x < 0.5f ? 1.0f : -1.0f;
    case 7: return x < 0.5f ? expf(-11 * x) : -expf(-11 * (1 - x));
    case SOUND_WAVE_NOISE: return sinf(x * 91) * cosf(x * 37);
    }
    return sine;
}

static void drawOperatorWave(const PanelContext& k, ImVec2 at, float w, float half, int wave, ImU32 colour)
{
    static float shapes[SOUND_WAVE_NOISE + 1][33];
    static bool  known[SOUND_WAVE_NOISE + 1];
    ImVec2 p[33];

    wave = wave < 0 || wave > SOUND_WAVE_NOISE ? 0 : wave;
    for (int i = 0; i < 33 && !known[wave]; i++) {
        shapes[wave][i] = waveAt(wave, fminf(i / 32.0f, 0.999f));
    }
    known[wave] = true;
    for (int i = 0; i < 33; i++) {
        p[i] = ImVec2(at.x + w * i / 32, at.y - shapes[wave][i] * half);
    }
    k.dl->AddPolyline(p, thinLine(p, 33), colour, k.thin());
}

/* How a chip's tiles are laid out. */
enum TileKind {
    TILE_TWO,       /* diagram and envelopes to the left, the wave to the right */
    TILE_FOUR,      /* below each other, for four operators */
    TILE_SMALL      /* the same without names, for many channels of two operators or a pair of them */
};

/* Modulators drive what stands to their right; the feedback is a loop that is wider the stronger it is. What is
** heard goes out to a lamp as high as the channel is loud. A modulator's box is filled as far as it changes the sound. */
static void drawDiagram(const PanelContext& k, const Box& box, const FmChannel& c, const char* const* names, bool icons, float level,
                        ImU32 colour)
{
    const Connection& d = *c.connection;
    float columns = 1, rows = 1, t = k.thin();
    for (int i = 0; i < d.operators; i++) {
        columns = fmaxf(columns, d.at[i].x + 1);
        rows    = fmaxf(rows, 2 * d.at[i].y + 1);
    }
    float room = box.w() - k.px(6 + look::FM_METER_WIDTH + 6), gap = k.px(2);
    float most = k.px(icons && d.operators == 2 ? look::FM_BOX_WIDTH : look::FM_BOX_NARROW), top = k.px(5);   /* room for the feedback's loop */
    if (d.operators == 4 && names) most = k.px(look::FM_BOX_WIDTH);
    float link = columns < 4 ? k.px(look::FM_LINK) : fmaxf(k.px(look::FM_LINK_MIN), fminf(k.px(look::FM_LINK), (room - most * 4) / 3));
    link = k.snap(link);
    float w = floorf(fminf(most, (room - link * (columns - 1)) / columns));
    float h = k.snap(fminf(k.px(look::FM_BOX_HEIGHT), (box.h() - top - gap * (rows - 1)) / rows));
    float meter = k.snap(box.b.x - k.px(look::FM_METER_WIDTH)), right = k.snap(meter - k.px(6) - w);
    float middle = (box.a.y + top + box.b.y) / 2, half = h / 2;
    ImVec2 at[4];
    ImU32 dim = ui::WithAlpha(k.c.dim, c.idle ? (int)(255 * look::IDLE_ALPHA) : 255), text = c.idle ? dim : k.c.text;

    /* The operators stand in the middle of the room. */
    float block = columns * w + (columns - 1) * link, left = box.a.x + k.px(6);
    for (int i = 0; i < d.operators; i++) {
        at[i].x = k.snap(left + (right + w - left - block) / 2 + d.at[i].x * (w + link));
        at[i].y = k.snap(middle + d.at[i].y * (h + gap) - half);
    }
    for (int i = 0; i < d.links; i++) {
        ImVec2 a = at[d.link[i].from], b = at[d.link[i].to];
        float  ya = k.snap(a.y + half), yb = k.snap(b.y + half);
        if (ya == yb) k.dl->AddRectFilled(ImVec2(a.x + w, ya), ImVec2(b.x, ya + t), dim);
        else          k.dl->AddLine(ImVec2(a.x + w, ya + t / 2), ImVec2(b.x, yb + t / 2), dim, t);
    }
    if (c.feedback > 0) {
        float  up = at[0].y - k.px(3), out = at[0].x - k.px(4), mid = k.snap(at[0].y + half) + t / 2;
        ImVec2 loop[5] = { ImVec2(at[0].x + k.px(8), at[0].y), ImVec2(at[0].x + k.px(8), up), ImVec2(out, up), ImVec2(out, mid), ImVec2(at[0].x, mid) };
        k.dl->AddPolyline(loop, 5, dim, k.px(look::FM_FEEDBACK_THIN + c.feedback * look::FM_FEEDBACK_STEP));
    }
    for (int i = 0; i < d.operators; i++) {
        bool   heard = (d.heard >> i & 1) != 0, lit = heard && !c.idle;
        float  mid = k.snap(at[i].y + half);
        ImVec2 b(at[i].x + w, at[i].y + h);
        if (heard) k.dl->AddRectFilled(ImVec2(b.x, mid), ImVec2(meter, mid + t), lit ? colour : dim);
        float  fill = heard ? look::FM_HEARD_FILL + look::FM_HEARD_LEVEL * level : look::FM_MODULATOR_FILL * modulationOf(c.op[i]);
        if (!c.idle && fill > 0) k.dl->AddRectFilled(at[i], b, ui::WithAlpha(colour, (int)(255 * fill)));
        k.dl->AddRect(at[i], b, lit ? colour : dim, 0, t);
        bool  icon = icons || c.op[i].wave == SOUND_WAVE_NOISE;
        float from = at[i].x + k.px(2);
        if (names && (icons ? w >= k.px(look::FM_BOX_LETTERED) : !icon)) {
            float wide = textWidth(TEXT_MARK, names[i]);
            drawText(k, ImVec2(icons ? at[i].x + k.px(3) : at[i].x + (w - wide) / 2, mid), TEXT_MARK, text, names[i]);
            from = at[i].x + k.px(14);
        }
        if (icon && half > k.px(3)) {
            drawOperatorWave(k, ImVec2(from, mid + t / 2), b.x - k.px(3) - from, half - k.px(3), c.op[i].wave, heard ? text : dim);
        }
    }
    Box lamp = { ImVec2(meter, box.a.y), box.b };
    k.dl->AddRectFilled(lamp.a, lamp.b, k.c.well);
    if (level > 0) {
        k.dl->AddRectFilled(ImVec2(lamp.a.x, k.snap(lamp.b.y - lamp.h() * level)), lamp.b, colour);
    }
}

/* ---- envelopes --------------------------------------------------------- */

/* The shape the rates give an envelope, drawn over look::FM_SPAN: each part is as long as its rate is slow. */
struct EnvelopeCurve {
    float attack, decayEnd, releaseEnd;     /* places; attack 0: it never sounds */
    float turnDb, offDb;        /* where the decay ends, and as the key is let go */
    float fallDb;               /* dB per unit of length while the key is held */
    bool  released;

    static float lengthOf(float rate, float longest)
    {
        return (1 - rate) * longest + 0.02f;
    }
    explicit EnvelopeCurve(const FmOperator& op)
    {
        const float off = look::FM_KEY_OFF;
        attack   = op.attack > 0 ? lengthOf(op.attack, look::FM_ATTACK) : 0;
        decayEnd = op.decay > 0 && op.sustainDb > 0 ? attack + lengthOf(op.decay, look::FM_DECAY) : attack;
        turnDb   = op.decay > 0 ? op.sustainDb : 0;
        /* Without a decay it never gets as far as to fall. */
        fallDb   = op.fall > 0 && (op.decay > 0 || op.sustainDb == 0) ? SILENT_DB / lengthOf(op.fall, look::FM_RELEASE) : 0;
        offDb    = fminf(turnDb + fallDb * (off - decayEnd), SILENT_DB);
        released = op.release >= 0;
        releaseEnd = op.release > 0 ? off + lengthOf(op.release, look::FM_RELEASE) : 100;
    }
    float dbAt(float x) const
    {
        const float off = look::FM_KEY_OFF;
        if (x < decayEnd) return turnDb * (x - attack) / (decayEnd - attack);
        if (x < off || !released) return turnDb + fallDb * (x - decayEnd);
        return offDb + SILENT_DB * (x - off) / (releaseEnd - off);
    }
    /* Height 0 to 1 at a place. */
    float height(float x) const
    {
        if (attack <= 0) return 0;
        if (x < attack)  return x / attack;
        float db = dbAt(x);
        return db < SILENT_DB ? scopeHeight(amplitudeOf(db)) : 0;
    }
    /* The part of the curve a stage draws. */
    void part(int stage, float* from, float* to) const
    {
        const float off = look::FM_KEY_OFF;
        *from = attack;
        *to   = decayEnd;
        if (stage == SOUND_ATTACK) {
            *from = 0;
            *to   = attack;
        }
        else if (stage == SOUND_SUSTAIN || (stage == SOUND_RELEASE && !released)) {
            *from = decayEnd;
            *to   = released ? off : look::FM_SPAN;
        }
        else if (stage == SOUND_RELEASE) {
            *from = off;
            *to   = fminf(releaseEnd, look::FM_SPAN);
        }
    }
    /* Where in the part of its stage the curve is as high as a level, the place nearest the middle where it is so more
    ** than once, the middle of a level part; else the end of the part, as when a held level stands above the curve.
    ** *h becomes the height of the curve there. */
    float place(int stage, float* h) const
    {
        const int STEPS = 32;
        float from, to, best = -1, mid;
        part(stage, &from, &to);
        mid = (from + to) / 2;
        float x0 = from, h0 = height(from), low = h0, high = h0;
        for (int i = 1; i <= STEPS; i++) {
            float x1 = from + (to - from) * i / STEPS, h1 = height(x1);
            if ((h0 - *h) * (h1 - *h) <= 0 && h0 != h1) {
                float x = x0 + (x1 - x0) * (*h - h0) / (h1 - h0);
                if (best < 0 || fabsf(x - mid) < fabsf(best - mid)) best = x;
            }
            x0 = x1;
            h0 = h1;
            low  = fminf(low, h1);
            high = fmaxf(high, h1);
        }
        if (best < 0 && high - low < 0.001f) {
            best = mid;
            *h   = height(mid);
        }
        if (best < 0) {
            best = to;
            *h   = height(to);
        }
        return best;
    }
};

static void drawEnvelope(const PanelContext& k, const Box& box, const FmOperator& op, EnvelopeShape& shape, bool heard, ImU32 colour,
                         bool sounding, bool idle)
{
    const int POINTS = EnvelopeShape::POINTS;
    const float settings[5] = { op.attack, op.decay, op.fall, op.release, op.sustainDb };
    ImVec2 at[POINTS];
    EnvelopeCurve curve(op);
    float  foot = k.snap(box.b.y - k.px(2)), high = foot - box.a.y - k.px(3), half = k.thin() / 2;
    float  top = scopeHeight(amplitudeOf(op.totalDb)) * high;

    k.dl->AddRectFilled(ImVec2(box.a.x, foot), ImVec2(box.b.x, foot + k.thin()), k.c.hair);
    if (idle) {
        return;
    }
    if (memcmp(shape.settings, settings, sizeof(settings)) != 0) {
        memcpy(shape.settings, settings, sizeof(settings));
        for (int i = 0; i < POINTS; i++) shape.height[i] = curve.height(look::FM_SPAN * i / (POINTS - 1));
    }
    for (int i = 0; i < POINTS; i++) {
        at[i] = ImVec2(box.a.x + box.w() * i / (POINTS - 1), foot + half - shape.height[i] * top);
    }
    k.dl->AddPolyline(at, thinLine(at, POINTS), heard ? colour : k.c.dim, k.thin() * (heard ? 1.4f : 1));
    if (sounding && op.stage != SOUND_OFF) {
        /* On the curve at the height of the level, in the part of the stage it is in. */
        float h = scopeHeight(amplitudeOf(op.envelopeDb)), x = curve.place(op.stage, &h) / look::FM_SPAN;
        k.dl->AddCircleFilled(ImVec2(box.a.x + box.w() * (x < 1 ? x : 1), foot + half - h * top), k.px(look::FM_DOT_RADIUS * (heard ? 1 : 0.8f)),
                              heard ? k.c.text : k.c.dim);
    }
}

/* ---- waves ------------------------------------------------------------- */

/* The wave through four neighbouring samples, at > 1. */
static float smoothAt(const float* s, float at)
{
    int   i = (int)at;
    float f = at - i, a = s[i - 1], b = s[i], c = s[i + 1], d = s[i + 2];
    return b + f * ((c - a) / 2 + f * (a - 2.5f * b + 2 * c - d / 2 + f * ((d - a) / 2 + 1.5f * (b - c))));
}

/* One period of what the channel puts out now. */
static WaveShape captureWave(const PanelContext& k, int channel, float hz, float full)
{
    static float s[FEED_MOST];      /* UI thread only */
    WaveShape w = {};
    float period = hz > 0 ? AUDIO_SAMPLERATE / hz : 0;
    int   half   = (int)ceilf(period * 1.5f) + 3;

    if (period < 4 || 2 * half > FEED_MOST || full <= 0 || !feedSamples(k.handle, channel, half, half, s)) {
        return w;
    }
    float peak = centreSamples(s, 2 * half) / full;
    if (peak < look::FM_SILENT) {
        return w;
    }
    float start = scopeStart(s + 1, (int)(2 * period)) + 1, gain = scopeHeight(peak < 1 ? peak : 1) / (peak * full);
    w.count  = WAVE_POINTS;
    w.colour = k.colour;
    for (int i = 0; i < WAVE_POINTS; i++) {
        float v = smoothAt(s, start + period * i / (WAVE_POINTS - 1)) * gain;
        w.value[i] = v > 1 ? 1 : v < -1 ? -1 : v;
    }
    return w;
}

static void drawFmWave(const PanelContext& k, const Box& well, const WaveShape& wave, const Trail& trail, bool silenced)
{
    ImVec2 at[2 * WAVE_POINTS];
    Plane  p(k, well, 0);

    drawWell(k, well);
    k.dl->PushClipRect(well.a, well.b, true);
    drawTrail(k, well, trail);
    if (wave.count > 0) {
        int n = wavePoints(k, wave, p, at);
        coverBehind(k, at, n, p);
        k.dl->AddPolyline(at, n, silenced ? k.c.dim : wave.colour, k.thin());
    }
    else {
        drawRestingLine(k, well);
    }
    k.dl->PopClipRect();
}

/* ---- tiles ------------------------------------------------------------- */

/* What a type of chip has, and how it is laid out. */
struct FmKind {
    int      type;
    TileKind tile;
    int      channels, columns, drums;
    bool     headed;        /* FM stands above its channels */
    bool     adpcm, waves;
    const char* const* names;   /* of its operators; a pair of two-operator channels has none */
};

static const char* const opNames[2]  = { "M", "C" };
static const char* const opmNames[4] = { "M1", "C1", "M2", "C2" };
static const char* const opnNames[4] = { "S1", "S2", "S3", "S4" };
static const FmKind kinds[] = {
    { MIXER_CHANNEL_MSXMUSIC,   TILE_TWO,   9,  3, 5, true,  false, false, opNames },
    { MIXER_CHANNEL_MSXAUDIO,   TILE_TWO,   9,  3, 5, true,  true,  false, opNames },
    { MIXER_CHANNEL_YAMAHA_SFG, TILE_FOUR,  8,  4, 0, false, false, false, opmNames },
    { MIXER_CHANNEL_OPNA_FM,    TILE_FOUR,  6,  3, 6, true,  true,  false, opnNames },
    { MIXER_CHANNEL_MOONSOUND,  TILE_SMALL, 18, 6, 5, true,  false, true,  opNames }
};

static const FmKind* kindOf(int type)
{
    for (const FmKind& f : kinds) {
        if (f.type == type) return &f;
    }
    return NULL;
}

static float tileHeight(TileKind kind)
{
    const float frame = look::TILE_PAD_TOP + look::TILE_HEAD + look::TILE_PAD;
    switch (kind) {
    case TILE_FOUR:  return frame + look::FOUR_DIAGRAM_HEIGHT + 2 + look::FM_ENVELOPE_HEIGHT + 3 + look::FOUR_WAVE_HEIGHT;
    case TILE_SMALL: return frame + look::SMALL_DIAGRAM_HEIGHT + 2 + look::SMALL_ENVELOPE_HEIGHT + 2 + look::SMALL_WAVE_HEIGHT;
    }
    return frame + look::FM_DIAGRAM_HEIGHT + 2 + look::FM_ENVELOPE_HEIGHT;
}

/* As many as leave each tile room for its diagram, and for a wave beside it, with 2 px for rounding. */
static int columnsOf(const FmKind& f, float scale, float w)
{
    const float beside = look::FM_DIAGRAM_MIN + look::FM_WAVE_GAP + look::FM_WAVE_MIN + 2;
    const float least  = (f.tile == TILE_TWO ? beside : look::FM_DIAGRAM_WIDTH) + 2 * look::TILE_PAD;
    if (!narrow(scale, w)) return f.columns;
    if (f.tile == TILE_SMALL) return 3;
    return w >= (2 * least + look::TILE_GAP) * scale ? 2 : 1;
}

static int rowsOf(const FmKind& f, float scale, float w)
{
    int columns = columnsOf(f, scale, w);
    return (f.channels + columns - 1) / columns;
}

static ChannelView viewOf(const PanelContext& k, const FmChannel& c, const MixerVoiceInfo* voices, int count, int i)
{
    ChannelView v = {};
    /* A channel sent to neither side, by its pan, the chip's sides or the mixer's pan, is not heard, though its voice
    ** still gives samples. */
    bool  nowhere = (c.panned && c.pan == SOUND_PAN_NONE) || (i < count && voices[i].reach <= 0);
    float amplitude = c.idle || c.hidden || nowhere ? 0 : outputOf(c);

    v.name     = i < count ? voices[i].name : "";
    v.silenced = i < count && voices[i].silenced;
    v.sounding = amplitude > look::FM_SILENT && c.hz > 0;
    v.level    = v.sounding ? scopeHeight(amplitude) : 0;
    v.strikes  = c.keyOns;
    v.hasPan   = c.panned;
    v.pan      = c.pan;
    if (v.sounding && c.hz <= AUDIBLE_HZ) {
        v.pitches = 1;
        v.pitch[0].hz = c.hz;
        v.pitch[0].colour = k.colour;
    }
    return v;
}

static void patchText(const FmChannel& c, char* out, size_t size)
{
    snprintf(out, size, "%d %s", c.patch, c.patchName);
}

/* A five-pointed star of the chip's colour, size wide, its foot on base. */
static void drawStar(const PanelContext& k, float x, float base, float size)
{
    float  r = size / 2, cy = base - size * 0.41f;    /* its lower points on base */
    ImVec2 p[10];
    for (int i = 0; i < 10; i++) {
        float a = 3.14159265f * (i / 5.0f - 0.5f), d = i & 1 ? r * 0.42f : r;
        p[i] = ImVec2(x + r + d * cosf(a), cy + d * sinf(a));
    }
    k.dl->AddConcavePolyFilled(p, 10, k.colour);
}

/* At the end of the heading: its number and name, the number alone where the name has no room. A star before them
** marks the patch a program defines. */
static void drawPatch(const PanelContext& k, const Box& tile, const FmChannel& c, float left)
{
    char  number[8];
    float right = tile.b.x - k.px(look::TILE_PAD + 1), cy = tile.a.y + k.px(look::TILE_PAD_TOP + look::TILE_HEAD / 2);
    float mark = ui::Px(TEXT_NAME) * 0.66f, star = c.patch == 0 ? mark + k.px(3) : 0, space = textWidth(TEXT_NAME, " ");

    snprintf(number, sizeof(number), "%d", c.patch);
    float lead = star + textWidth(TEXT_NAME, number), name = space + textWidth(TEXT_NAME, c.patchName);
    bool  named = right - lead - name >= left;
    float x = right - lead - (named ? name : 0);
    if (star > 0) {
        drawStar(k, x, labelBaseline(cy, TEXT_NAME), mark);
    }
    x += star + drawHeadText(k, x + star, cy, TEXT_NAME, k.c.text, number);
    if (named) {
        drawHeadText(k, x + space, cy, TEXT_NAME, k.c.text, c.patchName);
    }
}

static void drawEnvelopes(const PanelContext& k, const Box& box, const FmChannel& c, EnvelopeShape* shapes, ImU32 colour, bool sounding)
{
    int   n = c.connection->operators;
    float gap = k.px(n > 2 ? 3.0f : 4.0f), each = (box.w() - gap * (n - 1)) / n;

    for (int i = 0; i < n && each > k.px(8); i++) {
        float x = k.snap(box.a.x + i * (each + gap));
        Box one = { ImVec2(x, box.a.y), ImVec2(k.snap(x + each), box.b.y) };
        drawEnvelope(k, one, c.op[i], shapes[i], (c.connection->heard >> i & 1) != 0, colour, sounding, c.idle);
    }
}

static void drawChannel(PanelContext& k, const Box& tile, const FmKind& f, int i, const FmChannel& c, const ChannelView& v,
                        const WaveShape& wave, const Trail& trail, EnvelopeShape* shapes, const Tip& tip)
{
    ImU32 colour = ui::WithAlpha(v.silenced ? k.c.dim : k.colour, v.sounding ? 255 : (int)(255 * look::FM_RESTING));
    Box   room   = drawTileFrame(k, tile, i, v.name, &v, NULL, false, c.idle, tip.text);
    Box   diagram = room, envelopes = room, well = room;
    bool  pair = f.tile == TILE_SMALL && c.connection->operators == 4 && tile.w() > k.px(look::PAIR_WIDE);

    if (!c.idle && c.patch >= 0) {
        drawPatch(k, tile, c, tile.a.x + k.px(64));
    }
    if (f.tile == TILE_TWO) {
        float share = (room.w() - k.px(look::FM_WAVE_GAP)) * look::FM_DIAGRAM_SHARE;
        share       = fmaxf(k.px(look::FM_DIAGRAM_MIN), fminf(k.px(look::FM_DIAGRAM_WIDTH), share));
        diagram.b   = ImVec2(room.a.x + k.snap(share), room.a.y + k.snap(k.px(look::FM_DIAGRAM_HEIGHT)));
        envelopes.a = ImVec2(room.a.x, diagram.b.y + k.px(2));
        envelopes.b = ImVec2(diagram.b.x, envelopes.a.y + k.snap(k.px(look::FM_ENVELOPE_HEIGHT)));
        well        = { ImVec2(diagram.b.x + k.px(look::FM_WAVE_GAP), room.a.y), ImVec2(room.b.x, envelopes.b.y) };
    }
    else {
        bool four = f.tile == TILE_FOUR;
        diagram.b.y   = room.a.y + k.snap(k.px(four ? look::FOUR_DIAGRAM_HEIGHT : look::SMALL_DIAGRAM_HEIGHT));
        envelopes.a.y = diagram.b.y + k.px(2);
        envelopes.b.y = k.snap(envelopes.a.y + k.px(four ? look::FM_ENVELOPE_HEIGHT : look::SMALL_ENVELOPE_HEIGHT));
        well.a.y      = k.snap(envelopes.b.y + k.px(four ? 3.0f : 2.0f));
        well.b.y      = k.snap(well.a.y + k.px(four ? look::FOUR_WAVE_HEIGHT : look::SMALL_WAVE_HEIGHT));
        if (pair) {
            diagram.b     = ImVec2(k.snap(room.a.x + k.px(look::PAIR_DIAGRAM_WIDTH)), envelopes.b.y);
            envelopes.a   = ImVec2(diagram.b.x + k.px(6), room.a.y);
        }
    }
    drawDiagram(k, diagram, c, f.tile == TILE_SMALL && c.connection->operators == 4 ? NULL : f.names, f.tile != TILE_FOUR, v.level, colour);
    drawEnvelopes(k, envelopes, c, shapes, colour, v.sounding);
    if (well.w() >= k.px(look::FM_WAVE_MIN)) {
        drawFmWave(k, well, wave, trail, v.silenced);
    }
}

/* Where a channel's tile goes. Rows of six hold channels that can be paired beside each other, so that a pair takes
** two places and nothing else moves but the rest of its row. */
static Box placeOf(const PanelContext& k, ImVec2 at, float w, const FmKind& f, const FmChannel* c, int i)
{
    static const UInt8 order[18] = { 0, 1, 2, 3, 4, 5, 9, 10, 11, 12, 13, 14, 6, 7, 8, 15, 16, 17 };
    int   columns = columnsOf(f, k.scale, w), row = i / columns, place = i % columns;
    bool  wide = f.tile == TILE_SMALL && columns == 6;
    float height = tileHeight(f.tile);

    if (f.tile == TILE_SMALL) {
        int n = 0;
        while (order[n] != i) n++;
        row   = n / columns;
        place = n % columns;
        for (int b = n - place, p = 0; wide && b <= n; b++) {
            place = p;
            p += c[order[b]].hidden ? 0 : c[order[b]].connection->operators == 4 ? 2 : 1;
        }
    }
    Box tile = gridTile(k, at, w, height, columns, place, row);
    if (wide && c[i].connection->operators == 4) {
        tile.b.x = gridTile(k, at, w, height, columns, place + 1, row).b.x;
    }
    return tile;
}

/* ---- rhythm ------------------------------------------------------------ */

/* level: 0 to 1 as drawn. */
static void drawPad(PanelContext& k, const Box& pad, int i, const char* name, float level, bool silenced, bool idle, const Tip& tip)
{
    float round = k.snap(k.px(look::TILE_ROUND));

    ImGui::SetCursorScreenPos(pad.a);
    ImGui::PushID(PAD_ITEM + i);
    ImGui::InvisibleButton("pad", ImVec2(pad.w(), pad.h()));
    itemTip(idle ? ts(TS_MIXER_VOICE_IDLE_TIP) : tip.text);
    ImGui::PopID();
    k.dl->AddRectFilled(pad.a, pad.b, k.c.tile, round);
    k.dl->AddRectFilled(pad.a, pad.b, ui::WithAlpha(silenced ? k.c.dim : k.c.rhythm, (int)(255 * look::PAD_STRENGTH * level)), round);
    k.dl->AddRect(pad.a, pad.b, k.c.tileEdge, round, k.thin());
    drawText(k, ImVec2((pad.a.x + pad.b.x - textWidth(TEXT_NAME, name)) / 2, (pad.a.y + pad.b.y) / 2), TEXT_NAME,
             idle ? ui::WithAlpha(k.c.dim, (int)(255 * look::IDLE_ALPHA)) : k.c.text, name);
}

/* A drum shorter than the steps between two states still shines as it is struck, as loud as it starts. */
static float flash(FmMemory& m, int i, int keyOns, float loudest)
{
    if (m.frame == ImGui::GetFrameCount() - 1 && keyOns != m.padOns[i]) {
        m.padFlash[i] = look::FM_FLASH;
    }
    m.padOns[i]   = keyOns;
    m.padFlash[i] = fmaxf(m.padFlash[i] - ImGui::GetIO().DeltaTime, 0);
    return loudest * m.padFlash[i] / look::FM_FLASH;
}

/* The volume of the operator that is heard, and 0 to 1 as drawn. */
static float drumLevel(const SoundOpllState& s, int i, const MixerVoiceInfo* voices, int count, FmMemory& m, Tip& tip)
{
    /* BD, HH, SD, TOM, CYM: the operator heard, and which half of the volume register is its own. */
    static const struct { UInt8 channel, carrier, high; } drums[5] = { { 6, 1, 0 }, { 7, 0, 1 }, { 7, 1, 0 }, { 8, 0, 1 }, { 8, 1, 0 } };
    FmOperator op = operatorOf(s.op[drums[i].channel][drums[i].carrier], true, false);

    tip.add(TS_AV_VOLUME_DB, -3 * (s.regs[0x30 + drums[i].channel] >> (drums[i].high ? 4 : 0) & 15));
    float hit = fmaxf(scopeHeight(outputOf(op)), flash(m, i, s.keyOns[9 + i], scopeHeight(amplitudeOf(op.totalDb))));
    return 9 + i < count && voices[9 + i].reach <= 0 ? 0 : hit;
}

/* line: its voice's samples, the only thing to go by for a drum without an envelope; full: their full volume. A drum
** sent to neither side is not heard. */
static float drumLevel(const PanelContext& k, const SoundFmState& s, int i, int line, float full, const MixerVoiceInfo* voices,
                       int count, FmMemory& m, Tip& tip)
{
    const SoundDrum& d = s.drum[i];
    float at = scopeHeight(amplitudeOf(d.total / 32.0f));
    bool  nowhere = line < count && voices[line].reach <= 0;

    if (s.sampledDrums) {
        if (nowhere) return 0;
        const int LATELY = 512;
        static float samples[LATELY];
        return full > 0 && feedSamples(k.handle, line, LATELY, 0, samples) ? scopeHeight(centreSamples(samples, LATELY) / full) : 0;
    }
    char text[16];
    snprintf(text, sizeof(text), "%.1f", -d.total / 32.0f);
    tip.add(TS_AV_VOLUME_DB_PART, (const char*)text);
    float hit = fmaxf(d.stage == SOUND_OFF ? 0 : scopeHeight(amplitudeOf((d.envelope + d.total) / 32.0f)), flash(m, i, d.keyOns, at));
    return nowhere ? 0 : hit;     /* the flash follows the key-ons even then */
}

/* ---- the panel --------------------------------------------------------- */

bool hasFm(int type)
{
    return kindOf(type) != NULL;
}

float fmPanelHeight(int type, float scale, float w)
{
    const FmKind& f = *kindOf(type);
    float h = (f.headed ? look::GROUP_LABEL : 0) + rowsOf(f, scale, w) * (tileHeight(f.tile) + look::TILE_GAP) + look::KEYS_HEIGHT;

    if (f.drums) h += look::GROUP_LABEL + look::PAD_HEIGHT;
    if (f.adpcm) h += look::TILE_GAP + adpcmHeight();
    if (f.waves) h += look::GROUP_LABEL + waveHeight(scale, w);
    return h * scale;
}

/* The first line of a channel's tooltip. */
static void addTone(Tip& tip, bool idle, const ChannelView& v)
{
    if (idle) tip.add(TS_MIXER_VOICE_IDLE_TIP, 0);
    else      tip.addHz(TS_AV_FREQUENCY, v.pitches > 0 ? v.pitch[0].hz : 0);
}

static Tip opllTip(const SoundOpllState& s, const FmChannel& c, const ChannelView& v, int i)
{
    Tip  tip;
    char name[32];

    patchText(c, name, sizeof(name));
    addTone(tip, c.idle != 0, v);
    tip.add(TS_AV_PATCH, (const char*)name);
    if (s.panned) tip.add(TS_AV_BANK, (int)s.bank[i]);      /* that chip has the banks too */
    tip.add(TS_AV_VOLUME_DB, -3 * (s.regs[0x30 + i] & 15));
    tip.add(TS_AV_FEEDBACK, c.feedback);
    tip.add(TS_AV_FNUM, s.regs[0x10 + i] | (s.regs[0x20 + i] & 1) << 8);
    tip.add(TS_AV_BLOCK, s.regs[0x20 + i] >> 1 & 7);
    return tip;
}

static Tip fmTip(const SoundFmState& s, const FmKind& f, const ChannelView& v, int i)
{
    const SoundFmChannel& c = s.ch[i];
    Tip tip;

    addTone(tip, c.idle != 0, v);
    tip.add(TS_AV_CONNECTION, (int)c.connection);
    tip.add(TS_AV_FEEDBACK, (int)c.feedback);
    if (f.type == MIXER_CHANNEL_YAMAHA_SFG) {
        tip.add(TS_AV_KEY_CODE, (int)c.fnum);
    }
    else {
        tip.add(TS_AV_FNUM, (int)c.fnum);
        tip.add(TS_AV_BLOCK, (int)c.block);
    }
    return tip;
}

void drawFmPanel(PanelContext& k, ImVec2 at, float w, int type, const SoundChipState& s, const MixerVoiceInfo* voices,
                 int count, FmMemory& m)
{
    const FmKind& f = *kindOf(type);
    FmChannel   channels[FM_CHANNELS];
    ChannelView views[FM_CHANNELS];
    WaveShape   waves[FM_CHANNELS];
    Tip         tips[FM_CHANNELS], drumTips[FM_DRUMS];
    float       drums[FM_DRUMS];
    bool  opll = (s.parts & SOUND_PART_OPLL) != 0;
    bool  rhythm = opll ? (s.opll.regs[0x0e] & 0x20) != 0 : s.fm.rhythm != 0;
    bool  seen = ImGui::IsRectVisible(at, ImVec2(at.x + w, at.y + fmPanelHeight(type, k.scale, w)));
    int   t = (int)(k.now * look::TRAIL_RATE);
    bool  tick = t != m.tick;
    float label = k.px(look::GROUP_LABEL);

    m.tick = t;
    if (m.frame != ImGui::GetFrameCount() - 1) {
        /* Not drawn in the last frame (folded or hidden): flashes and keys from before are over. */
        for (float& shine : m.padFlash) shine = 0;
        m.keys = PianoKeys();
    }
    for (int i = 0; i < f.channels; i++) {
        channels[i] = opll ? channelOf(s.opll, i) : channelOf(s.fm, i);
        views[i]    = viewOf(k, channels[i], voices, count, i);
        waves[i]    = views[i].sounding ? captureWave(k, i, channels[i].hz, s.voiceFull) : WaveShape();
        keepPast(k, m.trail[i], waves[i], tick);
    }
    for (int i = 0; i < f.drums; i++) {
        drums[i] = opll ? drumLevel(s.opll, i, voices, count, m, drumTips[i]) : drumLevel(k, s.fm, i, f.channels + i, s.adpcm.full, voices, count, m, drumTips[i]);
    }
    m.frame = ImGui::GetFrameCount();
    countKeys(k, views, f.channels);
    if (!seen) {
        m.keys.fadingCount = 0;
        return;
    }
    float y = at.y;
    if (f.headed) {
        drawText(k, ImVec2(at.x + k.px(2), y + label / 2 - k.px(2)), TEXT_NAME, k.colour, className(type, CLASS_MAIN));
        y += label;
    }
    for (int i = 0; i < f.channels; i++) {
        if (channels[i].hidden) continue;
        tips[i] = opll ? opllTip(s.opll, channels[i], views[i], i) : fmTip(s.fm, f, views[i], i);
        drawChannel(k, placeOf(k, ImVec2(at.x, y), w, f, channels, i), f, i, channels[i], views[i], waves[i], m.trail[i], m.envelopes[i], tips[i]);
    }
    y += rowsOf(f, k.scale, w) * k.px(tileHeight(f.tile) + look::TILE_GAP);
    drawPianoKeys(k, keysBox(k, ImVec2(at.x, y), w, k.px(look::KEYS_HEIGHT)), views, f.channels, m.keys);
    y += k.px(look::KEYS_HEIGHT);
    if (f.drums > 0) {
        drawText(k, ImVec2(at.x + k.px(2), y + label / 2), TEXT_NAME, k.c.rhythm, className(type, CLASS_RHYTHM));
        for (int i = 0; i < f.drums; i++) {
            bool known = f.channels + i < count;
            drawPad(k, gridTile(k, ImVec2(at.x, y + label), w, look::PAD_HEIGHT, f.drums, i, 0), i, known ? voices[f.channels + i].name : "",
                    rhythm ? drums[i] : 0, known && voices[f.channels + i].silenced, !rhythm, drumTips[i]);
        }
        y += label + k.px(look::PAD_HEIGHT);
    }
    if (f.adpcm && (s.parts & SOUND_PART_ADPCM)) {
        int line = f.channels + f.drums;
        drawAdpcm(k, ImVec2(at.x, y + k.px(look::TILE_GAP)), w, s.adpcm, line < count ? &voices[line] : NULL, line, m.samples);
    }
    if (f.waves && (s.parts & SOUND_PART_WAVE)) {
        int line = f.channels + f.drums;
        drawText(k, ImVec2(at.x + k.px(2), y + label / 2), TEXT_NAME, k.c.wave, className(type, CLASS_WAVE));
        drawWaves(k, ImVec2(at.x, y + label), w, s.wave, voices + line, count - line, line, m.samples);
    }
}

}
