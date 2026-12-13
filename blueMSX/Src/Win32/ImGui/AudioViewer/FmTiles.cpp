/*****************************************************************************
**
** The OPLL in the Audio Viewer: operators, envelopes, waves and the rhythm.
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

namespace sound {

static const float TILE_HEIGHT = look::TILE_PAD_TOP + look::TILE_HEAD + look::FM_DIAGRAM_HEIGHT + look::TILE_PAD + 2 +
                                 look::FM_ENVELOPE_HEIGHT;
static const float STEP_DB = 0.375f, SILENT_DB = 48;
static const int   PAD_ITEM = 200;

/* An operator as any FM chip has it. Rates from 0, never, to 1, the fastest; levels as attenuations in dB. */
struct FmOperator {
    float attack, decay, fall, release;     /* fall: while the key is held after the decay; release < 0: the key does not end it */
    float sustainDb;
    float envelopeDb, totalDb;              /* the envelope now, and what its settings add to it */
    int   stage;                            /* SOUND_OFF to SOUND_RELEASE */
    int   wave;                             /* 0: sine, 1: its upper half */
};

/* A channel of two operators. */
struct FmChannel {
    FmOperator  op[2];
    float       hz;         /* what is heard as its note */
    int         feedback;   /* 0 to 7 */
    bool        additive;   /* both are heard, neither modulates */
    bool        idle;       /* not used in the chip's current mode */
    int         keyOns;     /* changes with each key-on */
    int         patch;      /* a built-in sound's number, 0 for the program's own; -1: the chip has none */
    const char* patchName;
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

static float outputOf(const FmChannel& c)
{
    float carrier = outputOf(c.op[1]), other = c.additive ? outputOf(c.op[0]) : 0;
    return carrier > other ? carrier : other;
}

/* ---- from the chips' states -------------------------------------------- */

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
    return op;
}

static FmChannel channelOf(const SoundOpllState& s, int i)
{
    FmChannel c = {};
    bool held = (s.regs[0x20 + i] & 0x20) != 0;

    c.op[0]     = operatorOf(s.op[i][0], false, held);
    c.op[1]     = operatorOf(s.op[i][1], true, held);
    c.feedback  = s.feedback[i];
    c.idle      = i >= 6 && (s.regs[0x0e] & 0x20) != 0;
    c.keyOns    = s.keyOns[i];
    c.patch     = s.regs[0x30 + i] >> 4;
    c.patchName = opllPatchName(c.patch);
    c.hz        = fmToneHz(opllBaseHz(s, i), oplMultiple(s.op[i][0].multi), oplMultiple(s.op[i][1].multi),
                           c.op[0].stage == SOUND_OFF || c.op[0].envelopeDb + c.op[0].totalDb > look::FM_QUIET_DB);
    return c;
}

/* ---- operators --------------------------------------------------------- */

static void drawOperatorWave(const PanelContext& k, ImVec2 at, float w, float half, int wave, ImU32 colour)
{
    ImVec2 p[25];
    for (int i = 0; i < 25; i++) {
        float v = sinf(i / 24.0f * 2 * 3.14159265f);
        p[i] = ImVec2(at.x + w * i / 24, at.y - (wave && v < 0 ? 0 : v) * half);
    }
    k.dl->AddPolyline(p, thinLine(p, 25), colour, k.thin());
}

/* The modulator driving the carrier, or the two side by side; the feedback as a loop that is wider the
** stronger it is, and how loud the channel is now. */
static void drawDiagram(const PanelContext& k, const Box& box, const FmChannel& c, float level, ImU32 colour)
{
    float w = k.snap(k.px(look::FM_BOX_WIDTH)), h = k.snap(k.px(look::FM_BOX_HEIGHT)), t = k.thin();
    float meter = k.snap(box.b.x - k.px(look::FM_METER_WIDTH)), half = h / 2;
    float middle = k.snap((box.a.y + box.b.y - h) / 2 + k.px(1));
    float x[2] = { k.snap(box.a.x + k.px(6)), k.snap(meter - k.px(6) - w) }, y[2] = { middle, middle };
    ImU32 dim = ui::WithAlpha(k.c.dim, c.idle ? (int)(255 * look::IDLE_ALPHA) : 255), text = c.idle ? dim : k.c.text;

    if (c.additive) {
        x[0] = x[1] = k.snap((x[0] + x[1]) / 2);
        h    = k.snap(k.px(look::FM_BOX_HEIGHT - 2));
        half = h / 2;
        y[1] = k.snap(box.b.y - h);
        y[0] = y[1] - h - k.px(2);
    }
    for (int i = 0; i < 2; i++) {
        bool  heard = i == 1 || c.additive;
        float mid = k.snap(y[i] + half);
        k.dl->AddRectFilled(ImVec2(x[i] + w, mid), ImVec2(heard ? meter : x[1], mid + t), heard && !c.idle ? colour : dim);
    }
    if (c.feedback > 0) {
        float  f = t / 2, up = y[0] - k.px(3), left = x[0] - k.px(4), mid = k.snap(y[0] + half) + f;
        ImVec2 loop[5] = { ImVec2(x[0] + k.px(8), y[0]), ImVec2(x[0] + k.px(8), up), ImVec2(left, up), ImVec2(left, mid), ImVec2(x[0], mid) };
        k.dl->AddPolyline(loop, 5, dim, k.px(look::FM_FEEDBACK_THIN + c.feedback * look::FM_FEEDBACK_STEP));
    }
    for (int i = 0; i < 2; i++) {
        bool   heard = i == 1 || c.additive;
        float  mid = k.snap(y[i] + half);
        ImVec2 a(x[i], y[i]), b(x[i] + w, y[i] + h);
        if (heard && !c.idle) k.dl->AddRectFilled(a, b, ui::WithAlpha(colour, (int)(255 * (0.12f + 0.5f * level))));
        k.dl->AddRect(a, b, heard && !c.idle ? colour : dim, 0, t);
        drawText(k, ImVec2(a.x + k.px(3), mid), TEXT_MARK, text, i == 0 ? "M" : "C");
        drawOperatorWave(k, ImVec2(a.x + k.px(14), mid + t / 2), k.px(18), half - k.px(3), c.op[i].wave, heard ? text : dim);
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

/* ---- the panel --------------------------------------------------------- */

/* As many as leave each tile room for its diagram. */
static int columnsOf(float scale, float w)
{
    const float least = look::FM_DIAGRAM_WIDTH + 2 * look::TILE_PAD;
    return !narrow(scale, w) ? 3 : w >= (2 * least + look::TILE_GAP) * scale ? 2 : 1;
}

static int rowsOf(float scale, float w, int channels)
{
    int columns = columnsOf(scale, w);
    return (channels + columns - 1) / columns;
}

static ChannelView viewOf(const PanelContext& k, const FmChannel& c, const MixerVoiceInfo* voices, int count, int i)
{
    ChannelView v = {};
    float amplitude = c.idle ? 0 : outputOf(c);

    v.name     = i < count ? voices[i].name : "";
    v.silenced = i < count && voices[i].silenced;
    v.sounding = amplitude > look::FM_SILENT && c.hz > 0;
    v.level    = v.sounding ? scopeHeight(amplitude) : 0;
    v.strikes  = c.keyOns;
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

static void drawChannel(PanelContext& k, const Box& tile, int i, const FmChannel& c, const ChannelView& v, const WaveShape& wave,
                        const Trail& trail, EnvelopeShape* shapes, const Tip& tip)
{
    ImU32 colour = ui::WithAlpha(v.silenced ? k.c.dim : k.colour, v.sounding ? 255 : (int)(255 * look::FM_RESTING));
    Box   room   = drawTileFrame(k, tile, i, v.name, &v, NULL, false, c.idle, tip.text);

    if (!c.idle && c.patch >= 0) {
        drawPatch(k, tile, c, tile.a.x + k.px(64));
    }
    Box diagram   = { room.a, ImVec2(room.a.x + k.snap(k.px(look::FM_DIAGRAM_WIDTH)), room.a.y + k.snap(k.px(look::FM_DIAGRAM_HEIGHT))) };
    Box envelopes = { ImVec2(room.a.x, diagram.b.y + k.px(2)), ImVec2(diagram.b.x, 0) };
    envelopes.b.y = envelopes.a.y + k.snap(k.px(look::FM_ENVELOPE_HEIGHT));
    Box well      = { ImVec2(diagram.b.x + k.px(6), room.a.y), ImVec2(room.b.x, envelopes.b.y) };
    drawDiagram(k, diagram, c, v.level, colour);
    float gap = k.px(4), each = (envelopes.w() - gap) / 2;
    for (int n = 0; n < 2 && each > k.px(12); n++) {
        float x = k.snap(envelopes.a.x + n * (each + gap));
        Box one = { ImVec2(x, envelopes.a.y), ImVec2(k.snap(x + each), envelopes.b.y) };
        drawEnvelope(k, one, c.op[n], shapes[n], n == 1 || c.additive, colour, v.sounding, c.idle);
    }
    if (well.w() >= k.px(look::FM_WAVE_MIN)) {
        drawFmWave(k, well, wave, trail, v.silenced);
    }
}

/* The tiles of count channels and their keyboard from y on. Returns where they end; tips: one per channel. */
static float drawChannels(PanelContext& k, ImVec2 at, float w, const FmChannel* c, const ChannelView* views, const WaveShape* waves,
                          const Tip* tips, int count, FmMemory& m)
{
    int columns = columnsOf(k.scale, w);
    for (int i = 0; i < count; i++) {
        Box tile = gridTile(k, at, w, TILE_HEIGHT, columns, i % columns, i / columns);
        drawChannel(k, tile, i, c[i], views[i], waves[i], m.trail[i], m.envelopes[i], tips[i]);
    }
    float y = at.y + rowsOf(k.scale, w, count) * k.px(TILE_HEIGHT + look::TILE_GAP);
    drawPianoKeys(k, keysBox(k, ImVec2(at.x, y), w, k.px(look::KEYS_HEIGHT)), views, count, m.keys);
    return y + k.px(look::KEYS_HEIGHT);
}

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

/* ---- MSX-MUSIC --------------------------------------------------------- */

float opllPanelHeight(float scale, float w)
{
    return (2 * look::GROUP_LABEL + rowsOf(scale, w, 9) * (TILE_HEIGHT + look::TILE_GAP) + look::KEYS_HEIGHT + look::PAD_HEIGHT) * scale;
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
    tip.add(TS_AV_VOLUME_DB, -3 * (s.regs[0x30 + i] & 15));
    tip.add(TS_AV_FEEDBACK, c.feedback);
    tip.add(TS_AV_FNUM, s.regs[0x10 + i] | (s.regs[0x20 + i] & 1) << 8);
    tip.add(TS_AV_BLOCK, s.regs[0x20 + i] >> 1 & 7);
    return tip;
}

/* Returns 0 to 1 as drawn; tip gets its volume. */
static float drumLevel(const SoundOpllState& s, int i, FmMemory& m, Tip& tip)
{
    /* BD, HH, SD, TOM, CYM: the operator heard, and which half of the volume register is its own. */
    static const struct { UInt8 channel, carrier, high; } drums[5] = { { 6, 1, 0 }, { 7, 0, 1 }, { 7, 1, 0 }, { 8, 0, 1 }, { 8, 1, 0 } };
    FmOperator op = operatorOf(s.op[drums[i].channel][drums[i].carrier], true, false);

    tip.add(TS_AV_VOLUME_DB, -3 * (s.regs[0x30 + drums[i].channel] >> (drums[i].high ? 4 : 0) & 15));
    return fmaxf(scopeHeight(outputOf(op)), flash(m, i, s.keyOns[9 + i], scopeHeight(amplitudeOf(op.totalDb))));
}

void drawOpllPanel(PanelContext& k, ImVec2 at, float w, const SoundOpllState& s, float full, const MixerVoiceInfo* voices,
                   int count, FmMemory& m)
{
    FmChannel   channels[9];
    ChannelView views[9];
    WaveShape   waves[9];
    Tip         tips[9], drumTips[5];
    float       drums[5];
    bool  rhythm = (s.regs[0x0e] & 0x20) != 0;
    int   t = (int)(k.now * look::TRAIL_RATE);
    bool  tick = t != m.tick;
    float label = k.px(look::GROUP_LABEL);

    m.tick = t;
    if (m.frame != ImGui::GetFrameCount() - 1) {
        /* Not drawn in the last frame (folded or hidden): flashes and keys from before are over. */
        for (float& shine : m.padFlash) shine = 0;
        m.keys = PianoKeys();
    }
    for (int i = 0; i < 9; i++) {
        channels[i] = channelOf(s, i);
        views[i]    = viewOf(k, channels[i], voices, count, i);
        waves[i]    = !channels[i].idle ? captureWave(k, i, channels[i].hz, full) : WaveShape();
        tips[i]     = opllTip(s, channels[i], views[i], i);
        keepPast(k, m.trail[i], waves[i], tick);
    }
    for (int i = 0; i < 5; i++) {
        drums[i] = drumLevel(s, i, m, drumTips[i]);
    }
    m.frame = ImGui::GetFrameCount();
    countKeys(k, views, 9);
    if (!ImGui::IsRectVisible(at, ImVec2(at.x + w, at.y + opllPanelHeight(k.scale, w)))) {
        m.keys.fadingCount = 0;
        return;
    }
    drawText(k, ImVec2(at.x + k.px(2), at.y + label / 2 - k.px(2)), TEXT_NAME, k.colour, className(MIXER_CHANNEL_MSXMUSIC, CLASS_MAIN));
    float y = drawChannels(k, ImVec2(at.x, at.y + label), w, channels, views, waves, tips, 9, m);
    drawText(k, ImVec2(at.x + k.px(2), y + label / 2), TEXT_NAME, k.c.rhythm, className(MIXER_CHANNEL_MSXMUSIC, CLASS_RHYTHM));
    for (int i = 0; i < 5; i++) {
        bool known = 9 + i < count;
        drawPad(k, gridTile(k, ImVec2(at.x, y + label), w, look::PAD_HEIGHT, 5, i, 0), i, known ? voices[9 + i].name : "",
                rhythm ? drums[i] : 0, known && voices[9 + i].silenced, !rhythm, drumTips[i]);
    }
}

}
