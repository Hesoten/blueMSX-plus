/*****************************************************************************
**
** PSG and SCC panels of the Audio Viewer.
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
#include <stdlib.h>
#include <string.h>
#include "PsgSccTiles.h"
#include "ImGuiWidgets.h"
#include "ToolText.h"
#include "Sound/SampleScope.h"
#include "Sound/SoundFeed.h"
#include "Sound/SoundPitch.h"

namespace sound {

static const float TILE_HEIGHT = look::TILE_PAD_TOP + look::TILE_HEAD + look::WELL_HEIGHT + look::TILE_PAD;
static const float LINK_HEIGHT = 6;     /* the bracket under the SCC's channels 4 and 5 */

static bool nextTick(const PanelContext& k, PsgSccMemory& m)
{
    /* Not drawn in the last frame (folded or hidden): what changed meanwhile was not written just now, and keys and
    ** rewrites from before are over. */
    if (m.frame != ImGui::GetFrameCount() - 1) {
        m.waveKnown = false;
        m.keys      = PianoKeys();
        for (auto& wave : m.rewrites) for (float& step : wave) step = 0;
    }
    m.frame = ImGui::GetFrameCount();
    int  t = (int)(k.now * look::TRAIL_RATE);
    bool next = t != m.tick;
    m.tick = t;
    return next;
}

static float envelopeHeight(const SoundPsgState& s, UInt32 phase)
{
    return scopeHeight((float)s.amplitude[soundPsgEnvelope(phase, s.envShape)] / s.amplitude[31]);
}

static bool inView(const PanelContext& k, ImVec2 at, float w, float h, PsgSccMemory& m)
{
    bool seen = ImGui::IsRectVisible(at, ImVec2(at.x + w, at.y + h));
    if (!seen) {
        m.keys.fadingCount = 0;
    }
    return seen;
}

/* ---- noise ------------------------------------------------------------- */

/* The noise from its state on as a line between bottom and top, left to right over some frames. gated: it is heard
** in the first half of them only. */
static void drawNoise(const PanelContext& k, float x0, float x1, float top, float bottom, SoundPsgNoise noise, double frames, bool gated,
                      ImU32 colour)
{
    float  cell  = k.thin();
    int    cells = (int)((x1 - x0) / cell);

    if (noise.step == 0 || cells <= 0) {
        return;
    }
    double half = gated ? frames / 2 : frames;      /* the chip puts out noise AND tone */
    double next = (0x10000000 - noise.phase) / (double)noise.step;
    int    from = 0, last = -1;
    for (int i = 0; i <= cells; i++) {
        double start = frames * i / cells, end = frames * (i + 1) / cells;
        int    seen = 0;        /* 1: low, 2: high, 3: both within the cell */
        if (i < cells) {
            if (start < half) seen |= noise.bit ? 2 : 1;
            for (; next < end; next += 0x10000000 / (double)noise.step) {
                soundPsgNoiseMove(&noise);
                if (next < half) seen |= noise.bit ? 2 : 1;
            }
            if (end > half) seen |= 1;
        }
        if (seen == last) {
            continue;
        }
        if (last >= 0) {
            float  a = k.snap(x0) + from * cell, b = k.snap(x0) + i * cell;
            float  t = last & 2 ? top : bottom, u = last & 1 ? bottom : top;
            /* A single cell with both is an edge; more are pulses too narrow to tell apart. */
            bool   dense = last == 3 && i - from > 1;
            k.dl->AddRectFilled(ImVec2(a, t), ImVec2(b, u + cell), dense ? ui::WithAlpha(colour, (int)(255 * look::NOISE_DENSE)) : colour);
        }
        from = i;
        last = seen;
    }
}

static const double NOISE_FRAMES = look::NOISE_TIME * AUDIO_SAMPLERATE;

/* With a tone, one period of that from where it goes high. */
static void drawPsgNoise(const PanelContext& k, float x0, float x1, float top, float bottom, SoundPsgState s, int tone, ImU32 colour)
{
    if (tone >= 0) {
        soundPsgAdvance(&s, (UInt32)(0x80000000u - s.tonePhase[tone]) / s.toneStep[tone]);
    }
    drawNoise(k, x0, x1, top, bottom, s.noise, tone >= 0 ? 4294967296.0 / s.toneStep[tone] : NOISE_FRAMES, tone >= 0, colour);
}

/* ---- sound the registers do not describe ------------------------------- */

static const int SCOPE = (int)(look::CAPTURE_TIME * AUDIO_SAMPLERATE);

struct CapturedWave {
    float s[3 * SCOPE];
    float peak;         /* 0: silent; 1 for a voice at full volume */
};

/* What a channel put out up to now, once its registers have described nothing for as long as that goes
** back: before that it may hold the end of a note. */
static CapturedWave captured(const PanelContext& k, PsgSccMemory& m, int channel, float full)
{
    CapturedWave c = {};
    if (m.sampledFrom[channel] < 0) {
        m.sampledFrom[channel] = k.now;
    }
    if (full <= 0 || k.now - m.sampledFrom[channel] < 3 * look::CAPTURE_TIME + 0.002) {
        return c;
    }
    if (!feedSamples(k.handle, channel, 3 * SCOPE, 0, c.s)) {
        return c;
    }
    c.peak = centreSamples(c.s, 3 * SCOPE) / full;
    c.peak = c.peak < look::CAPTURE_SILENT ? 0 : c.peak > 1 ? 1 : c.peak;
    return c;
}

static void drawCaptured(const PanelContext& k, const Plane& p, const CapturedWave& c, float full, ImU32 colour)
{
    float half = k.thin() / 2;
    drawSamples(k.dl, ImVec2(p.x(0), p.base + half), ImVec2(p.x(1), p.base + half), p.half, c.s, scopeStart(c.s, 2 * SCOPE), SCOPE,
                scopeHeight(c.peak) / (c.peak * full), colour, k.thin());
}

/* ---- PSG --------------------------------------------------------------- */

struct PsgChannel {
    ChannelView view;
    WaveShape   wave;
    bool        noise;      /* takes the noise or the envelope, heard or not */
    bool        envelope;
    CapturedWave sample;    /* with a peak: played through the volume register or an inaudible tone */
};

/* i: the channel of the PSG; line: the same among all of the chip. */
static PsgChannel readPsgChannel(const PanelContext& k, const SoundPsgState& s, float full, const MixerVoiceInfo* voices, int count,
                                 PsgSccMemory& m, int i, int line)
{
    PsgChannel c = {};
    ChannelView& v = c.view;
    int   volume = s.regs[8 + i];
    float toneHz = psgToneHz(s, i), envHz = psgEnvelopeHz(s);
    bool  tone   = !(s.regs[7] >> i & 1) && toneHz > 0 && toneHz <= AUDIBLE_HZ;

    c.noise    = !(s.regs[7] >> (i + 3) & 1);
    c.envelope = (volume & 0x10) != 0;
    bool envWave = c.envelope && envHz >= look::ENVELOPE_WAVE_HZ && envHz <= AUDIBLE_HZ;
    float height = envWave ? 1 : scopeHeight(soundPsgAmplitude(&s, i));

    v.name     = line < count ? voices[line].name : "";
    v.silenced = line < count && voices[line].silenced;
    v.sounding = height > 0 && (tone || c.noise || envWave);
    v.level    = height;
    v.hasPan   = s.stereo != 0;
    v.pan      = s.pan[i];
    ImU32 colour = c.envelope ? k.c.envelope : k.colour;
    if (!tone && !c.noise && !envWave) {
        c.sample = captured(k, m, line, full);
        v.sounding = c.sample.peak > 0;
        v.level    = scopeHeight(c.sample.peak);
        return c;
    }
    m.sampledFrom[line] = -1;
    if (v.sounding && envWave) {
        v.pitch[v.pitches].hz = envHz;
        v.pitch[v.pitches++].colour = colour;
    }
    if (v.sounding && tone) {
        v.pitch[v.pitches].hz = toneHz;
        v.pitch[v.pitches++].colour = colour;
    }
    if (!v.sounding) {
        return c;
    }
    c.wave.colour = colour;
    if (envWave) {
        c.wave.count = 41;
        for (int n = 0; n < 41; n++) {
            UInt32 phase = (UInt32)(n / 40.0 * 1.999 * (1 << 28));
            c.wave.value[n] = 2 * envelopeHeight(s, phase) - 1;
        }
        return c;
    }
    c.wave.steps    = true;
    c.wave.noise    = c.noise;
    c.wave.count    = tone ? 2 : 1;
    c.wave.value[0] = height;
    c.wave.value[1] = -height;
    return c;
}

/* noise: the moment its noise is shown of, with the channel there. */
static void drawPsgWave(const PanelContext& k, const Box& well, const PsgChannel& c, float full, const Trail& trail,
                        const SoundPsgState& noise, int channel)
{
    ImVec2 at[2 * WAVE_POINTS];
    Plane  p(k, well, 0);
    ImU32  colour = c.view.silenced ? k.c.dim : c.wave.colour;

    k.dl->PushClipRect(well.a, well.b, true);
    if (!c.view.silenced) {
        drawTrail(k, well, trail);
    }
    if (c.sample.peak > 0) {
        drawCaptured(k, p, c.sample, full, c.view.silenced ? k.c.dim : k.colour);
    }
    else if (c.wave.count == 0) {
        drawRestingLine(k, well);
    }
    else if (c.wave.noise) {
        float high = fabsf(c.wave.value[0]);
        float top = k.snap(p.y(high)), bottom = k.snap(p.y(-high));
        k.dl->AddRectFilled(ImVec2(p.x(0), top), ImVec2(p.x(1), bottom + k.thin()), k.c.well);
        drawPsgNoise(k, p.x(0), p.x(1), top, bottom, noise, c.wave.count > 1 && noise.toneStep[channel] ? channel : -1, colour);
    }
    else {
        int n = wavePoints(k, c.wave, p, at);
        coverBehind(k, at, n, p);
        k.dl->AddPolyline(at, n, colour, k.thin());
    }
    k.dl->PopClipRect();
}

static void scaleLines(const PanelContext& k, const Box& well, float* top, float* bottom)
{
    *top    = k.snap(well.a.y + k.px(look::SCALE_INSET));
    *bottom = k.snap(well.b.y - k.px(look::SCALE_INSET));
    k.dl->AddRectFilled(ImVec2(well.a.x, *top), ImVec2(well.b.x, *top + 1), k.c.hair);
    k.dl->AddRectFilled(ImVec2(well.a.x, *bottom), ImVec2(well.b.x, *bottom + 1), k.c.hair);
}

/* Three sweeps of the envelope, and where it is when it is slow enough to follow. */
static void drawEnvelope(const PanelContext& k, const Box& well, const SoundPsgState& s, bool heard, ImU32 colour)
{
    const int POINTS = 3 * 32;
    ImVec2 at[2 * POINTS];
    float  top, bottom;
    int    n = 0;
    float  half = k.thin() / 2;

    scaleLines(k, well, &top, &bottom);
    top += k.px(1);
    bottom -= k.thin();
    float x0 = well.a.x + k.px(3), dx = well.w() - k.px(6);
    for (int i = 0; i < POINTS; i++) {
        UInt32 phase = (UInt32)i << 23;
        if ((s.envShape & 1) && phase >> 28) phase = 1 << 28;
        float y = k.snap(bottom - (bottom - top) * envelopeHeight(s, phase)) + half;
        /* Slopes as lines, only the jumps upright. */
        if (n > 0 && i % 32 == 0 && fabsf(at[n - 1].y - y) > (bottom - top) / 2) {
            at[n] = ImVec2(x0 + dx * i / POINTS, at[n - 1].y);
            n++;
        }
        at[n++] = ImVec2(x0 + dx * i / POINTS, y);
    }
    at[n - 1].x = x0 + dx;
    k.dl->AddPolyline(at, thinLine(at, n), colour, k.thin());

    if (heard && psgSweepHz(s) <= look::ENV_DOT_MAX_HZ) {
        float sweeps = s.envPhase / (float)(1 << 28);
        if (psgEnvelopeHz(s) > 0) sweeps = fmodf(sweeps, 2);
        float y = bottom - (bottom - top) * envelopeHeight(s, s.envPhase) + half;
        k.dl->AddCircleFilled(ImVec2(x0 + dx * (sweeps < 3 ? sweeps : 3) / 3, y), k.px(look::ENV_DOT_RADIUS), k.c.text);
    }
}

/* ---- tooltips ---------------------------------------------------------- */

/* The frequency its note is named after, then the registers. envelope: that one sets the volume. */
static Tip channelTip(const ChannelView& v, int period, int volume, bool envelope)
{
    Tip tip;
    tip.addHz(TS_AV_FREQUENCY, v.pitches > 0 ? v.pitch[0].hz : 0);
    tip.add(TS_AV_PERIOD_REGISTER, period);
    tip.add(envelope ? TS_AV_VOLUME_ENVELOPE : TS_AV_VOLUME, volume);
    return tip;
}

static Tip noiseTip(const SoundPsgState& s)
{
    Tip tip;
    tip.addHz(TS_AV_CLOCK_FREQUENCY, psgNoiseHz(s));
    tip.add(TS_AV_PERIOD_REGISTER, (int)s.regs[6]);
    return tip;
}

static Tip envelopeTip(const SoundPsgState& s)
{
    Tip   tip;
    char  time[24];
    float seconds = 1 / psgSweepHz(s);
    /* Repeating shapes show their frequency; one-shot shapes show their length. */
    if (psgEnvelopeHz(s) > 0) {
        tip.addHz(TS_AV_REPEAT_FREQUENCY, psgEnvelopeHz(s));
    }
    else {
        snprintf(time, sizeof(time), seconds < 1 ? "%.1f ms" : "%.2f s", seconds < 1 ? seconds * 1000 : seconds);
        tip.add(TS_AV_ENVELOPE_LENGTH, (const char*)time);
    }
    tip.add(TS_AV_SHAPE_REGISTER, (int)s.regs[13]);
    tip.add(TS_AV_PERIOD_REGISTER, s.regs[11] | s.regs[12] << 8);
    return tip;
}

/* ---- panels ------------------------------------------------------------ */

float psgPanelHeight(float scale, float w, int cores)
{
    float tiles = narrow(scale, w) ? 2 * TILE_HEIGHT + look::TILE_GAP : TILE_HEIGHT;
    return (cores * (tiles + look::TILE_GAP) - look::TILE_GAP + 4 + look::KEYS_HEIGHT) * scale;
}

float sccPanelHeight(float scale, float w)
{
    float tiles = (narrow(scale, w) ? 2 * TILE_HEIGHT + look::TILE_GAP : TILE_HEIGHT) + LINK_HEIGHT;
    return (tiles + 4 + look::KEYS_HEIGHT) * scale;
}

struct PsgCore {
    PsgChannel ch[3];
    char       users[2][4];     /* of the noise and of the envelope, by the first letter of their names */
    bool       heard[2];
};

/* Below each other two PSGs have names that end in their number. */
static void drawPsgCore(PanelContext& k, ImVec2 at, float w, const SoundPsgState& s, const PsgCore& c, float full, const PsgSccMemory& m,
                        int core, int cores)
{
    bool slim = narrow(k.scale, w);
    int  first = 3 * core, noiseItem = ITEM_NOISE + 2 * core, envelopeItem = ITEM_ENVELOPE + 2 * core;

    for (int i = 0; i < 3; i++) {
        const PsgChannel& ch = c.ch[i];
        Tip  tip = channelTip(ch.view, s.regs[2 * i] | s.regs[2 * i + 1] << 8, s.regs[8 + i] & 15, ch.envelope);
        bool linked = (k.hovered == noiseItem && ch.noise) || (k.hovered == envelopeItem && ch.envelope);
        Box  tile = gridTile(k, at, w, TILE_HEIGHT, slim ? 3 : 5, i, 0, slim ? -1 : 3, k.px(look::SOURCES_GAP));
        Box  well = drawTile(k, tile, first + i, ch.view.name, &ch.view, NULL, linked, false, tip.text);
        drawPsgWave(k, well, ch, full, m.trail[first + i], m.noiseAt[core], i);
    }
    for (int n = 0; n < 2; n++) {
        int  over = k.hovered - first;
        bool linked = over >= 0 && over < 3 && (n == 0 ? c.ch[over].noise : c.ch[over].envelope);
        bool unused = c.users[n][0] == 0;
        char name[12];
        Tip  tip = n == 0 ? noiseTip(s) : envelopeTip(s);
        Box tile = slim ? gridTile(k, at, w, TILE_HEIGHT, 3, n, 1) : gridTile(k, at, w, TILE_HEIGHT, 5, 3 + n, 0, 3, k.px(look::SOURCES_GAP));
        snprintf(name, sizeof(name), cores > 1 ? "%s%d" : "%s", n == 0 ? "NOISE" : "ENV", core + 1);
        Box well = drawTile(k, tile, n == 0 ? noiseItem : envelopeItem, name, NULL, c.users[n], linked, unused, tip.text);
        if (n == 0) {
            float top, bottom;
            scaleLines(k, well, &top, &bottom);
            if (unused) {
                float y = k.snap((top + bottom) / 2);
                k.dl->AddRectFilled(ImVec2(well.a.x + k.px(3), y), ImVec2(well.b.x - k.px(3), y + 1), ui::WithAlpha(k.c.dim, 128));
            }
            else drawPsgNoise(k, well.a.x, well.b.x, top + k.px(3), bottom - k.px(3) - k.thin(), m.noiseAt[core], -1,
                              c.heard[0] ? k.colour : k.c.dim);
        }
        else {
            drawEnvelope(k, well, s, c.heard[1], c.heard[1] ? k.c.envelope : unused ? k.c.faint : k.c.dim);
        }
    }
}

void drawPsgPanel(PanelContext& k, ImVec2 at, float w, const SoundPsgState* const* psg, int cores, float full,
                  const MixerVoiceInfo* voices, int count, PsgSccMemory& m)
{
    PsgCore     core[2] = {};
    ChannelView views[6];
    bool        tick = nextTick(k, m);
    int         noiseTick = (int)(k.now * look::NOISE_RATE);
    bool        noiseMoves = noiseTick != m.noiseTick;
    float       height = psgPanelHeight(k.scale, w, cores), keys = psgPanelHeight(k.scale, w, 1);

    for (int c = 0; c < cores; c++) {
        PsgCore& p = core[c];
        for (int i = 0; i < 3; i++) {
            int line = 3 * c + i;
            p.ch[i]     = readPsgChannel(k, *psg[c], full, voices, count, m, i, line);
            views[line] = p.ch[i].view;
            keepPast(k, m.trail[line], p.ch[i].wave, tick);
            bool uses[2] = { p.ch[i].noise, p.ch[i].envelope };
            for (int n = 0; n < 2; n++) {
                if (!uses[n]) continue;
                p.users[n][strlen(p.users[n])] = p.ch[i].view.name[0];
                p.heard[n] |= p.ch[i].view.sounding && !p.ch[i].view.silenced;
            }
        }
        /* With no channel taking it, the last picture stays. */
        if (m.noiseTick < 0 || (p.users[0][0] && noiseMoves)) {
            m.noiseAt[c] = *psg[c];
        }
    }
    m.noiseTick = noiseTick;
    countKeys(k, views, 3 * cores);
    if (!inView(k, at, w, height, m)) {
        return;
    }
    for (int c = 0; c < cores; c++) {
        float y = at.y + c * (keys - k.px(4 + look::KEYS_HEIGHT) + k.px(look::TILE_GAP));
        drawPsgCore(k, ImVec2(at.x, y), w, *psg[c], core[c], full, m, c, cores);
    }
    drawPianoKeys(k, keysBox(k, at, w, height), views, 3 * cores, m.keys);
}

/* ---- three tones and a noise with volumes of their own ----------------- */

static Tip dcsgTip(const SoundDcsgState& s, const ChannelView& v, int i)
{
    Tip tip;
    if (i < 3) {
        return channelTip(v, s.period[i], 15 - s.attenuation[i], false);
    }
    tip.addHz(TS_AV_CLOCK_FREQUENCY, s.noise.step / (float)(1 << 28) * AUDIO_SAMPLERATE);
    tip.add(s.control & 4 ? TS_AV_NOISE_WHITE : TS_AV_NOISE_PERIODIC, 0);
    tip.add(TS_AV_VOLUME, 15 - s.attenuation[3]);
    return tip;
}

void drawDcsgPanel(PanelContext& k, ImVec2 at, float w, const SoundDcsgState& s, float full, const MixerVoiceInfo* voices, int count,
                   PsgSccMemory& m)
{
    PsgChannel  ch[4] = {};
    ChannelView views[4];
    bool        tick = nextTick(k, m), slim = narrow(k.scale, w);
    int         noiseTick = (int)(k.now * look::NOISE_RATE);

    for (int i = 0; i < 4; i++) {
        ChannelView& v = ch[i].view;
        float height = scopeHeight((float)s.amplitude[s.attenuation[i]] / s.amplitude[0]);
        float hz     = i < 3 && s.period[i] > 0 ? (float)SOUND_MSX_TONE_CLOCK / s.period[i] : 0;

        v.name     = i < count ? voices[i].name : "";
        v.silenced = i < count && voices[i].silenced;
        v.level    = height;
        v.noNote   = i == 3;
        if (i < 3 && (hz == 0 || hz > AUDIBLE_HZ)) {
            /* A tone that stands still is how a program plays samples through the volume. */
            ch[i].sample = captured(k, m, i, full);
            v.sounding   = ch[i].sample.peak > 0;
            v.level      = scopeHeight(ch[i].sample.peak);
        }
        else {
            m.sampledFrom[i] = -1;
            v.sounding = height > 0;
            if (v.sounding) {
                WaveShape& wave = ch[i].wave;
                wave.colour   = k.colour;
                wave.steps    = true;
                wave.noise    = i == 3;
                wave.count    = i == 3 ? 1 : 2;
                wave.value[0] = height;
                wave.value[1] = -height;
                v.pitches     = i < 3;
                v.pitch[0].hz = hz;
                v.pitch[0].colour = k.colour;
            }
        }
        views[i] = v;
        keepPast(k, m.trail[i], ch[i].wave, tick);
    }
    if (noiseTick != m.noiseTick) {
        m.noiseTick = noiseTick;
        m.noiseAt[0].noise = s.noise;
    }
    countKeys(k, views, 4);
    if (!inView(k, at, w, psgPanelHeight(k.scale, w, 1), m)) {
        return;
    }
    for (int i = 0; i < 4; i++) {
        Tip tip  = dcsgTip(s, ch[i].view, i);
        Box tile = slim ? gridTile(k, at, w, TILE_HEIGHT, 3, i % 3, i / 3) : gridTile(k, at, w, TILE_HEIGHT, 4, i, 0);
        Box well = drawTile(k, tile, i, ch[i].view.name, &ch[i].view, NULL, false, false, tip.text);
        drawPsgWave(k, well, ch[i], full, m.trail[i], m.noiseAt[0], 0);
    }
    drawPianoKeys(k, keysBox(k, at, w, psgPanelHeight(k.scale, w, 1)), views, 4, m.keys);
}

/* ---- SCC --------------------------------------------------------------- */

/* Rewritten steps light up, then cool down; one rewritten all the time stays dim. */
static void followRewrites(const PanelContext& k, const SoundSccState& s, PsgSccMemory& m)
{
    for (int c = 0; c < 5; c++) {
        for (int i = 0; i < 32; i++) {
            float cooled = m.glow[c][i] - k.dt / look::SCC_COOL;
            m.glow[c][i] = !m.waveKnown || cooled < 0 ? 0 : cooled;
            m.rewrites[c][i] *= expf(-k.dt / look::SCC_GLOW_TIRE);
            if (m.waveKnown && abs(s.wave[c][i] - m.wave[c][i]) >= look::SCC_GLOW_CHANGE) {
                float light = 1 / (1 + m.rewrites[c][i]);
                m.glow[c][i] = light > m.glow[c][i] ? light : m.glow[c][i];
                m.rewrites[c][i]++;
            }
        }
    }
    memcpy(m.wave, s.wave, sizeof(m.wave));
    m.waveKnown = true;
}

static void drawGlow(const PanelContext& k, const WaveShape& w, const Plane& p, const float* glow, float strength)
{
    float half = k.thin() / 2;
    for (int i = 0; i < 32; i++) {
        if (glow[i] <= 0.03f) continue;
        float  a = glow[i] * strength;
        ImU32  colour = ui::WithAlpha(k.c.glow, (int)(255 * (a < 1 ? a : 1)));
        float  y = k.snap(p.y(w.value[i])) + half, x = k.snap(p.x((i + 1) / 32.0f)) + half;
        ImVec2 at[3] = { ImVec2(k.snap(p.x(i / 32.0f)) + half, y), ImVec2(x, y), ImVec2(x, y) };
        if (i < 31 && glow[i + 1] > 0.03f) at[2].y = k.snap(p.y(w.value[i + 1])) + half;
        k.dl->AddPolyline(at, at[2].y != y ? 3 : 2, colour, glow[i] > 0.35f ? 2 * k.thin() : k.thin());
    }
}

static void drawSccWave(const PanelContext& k, const Box& well, const ChannelView& v, const WaveShape& stored,
                        const WaveShape& wave, const CapturedWave& sample, float full, const PsgSccMemory& m, int channel)
{
    ImVec2 at[2 * WAVE_POINTS];
    Plane  p(k, well, 0);
    int    n;

    k.dl->PushClipRect(well.a, well.b, true);
    if (!v.silenced) {
        drawTrail(k, well, m.trail[channel]);
    }
    if (wave.count > 0) {
        n = wavePoints(k, wave, p, at);
        coverBehind(k, at, n, p);
    }
    n = wavePoints(k, stored, p, at);
    k.dl->AddPolyline(at, n, ui::WithAlpha(k.c.dim, (int)(255 * look::SCC_GREY)), k.thin());
    if (wave.count > 0) {
        n = wavePoints(k, wave, p, at);
        k.dl->AddPolyline(at, n, v.silenced ? k.c.dim : wave.colour, k.thin());
    }
    if (sample.peak > 0) {
        drawCaptured(k, p, sample, full, v.silenced ? k.c.dim : k.colour);
    }
    drawGlow(k, stored, p, m.glow[channel], look::SCC_GLOW_BACK);
    if (wave.count > 0) {
        drawGlow(k, wave, p, m.glow[channel], look::SCC_GLOW_FRONT);
    }
    k.dl->PopClipRect();
}

void drawSccPanel(PanelContext& k, ImVec2 at, float w, const SoundSccState& s, float full, const MixerVoiceInfo* voices, int count,
                  PsgSccMemory& m)
{
    ChannelView views[5] = {};
    bool        tick = nextTick(k, m);
    bool        slim = narrow(k.scale, w);
    bool        seen = inView(k, at, w, sccPanelHeight(k.scale, w), m);

    followRewrites(k, s, m);
    for (int i = 0; i < 5; i++) {
        ChannelView& v = views[i];
        float hz     = sccToneHz(s, i, m.waveParts[i]);
        float height = scopeHeight(s.volume[i] / 15.0f);

        v.name     = i < count ? voices[i].name : "";
        v.silenced = i < count && voices[i].silenced;
        v.off      = !(s.enable >> i & 1);
        v.sounding = !v.off && height > 0 && hz > 0;
        v.level    = height;
        v.hasPan   = s.stereo != 0;
        v.pan      = s.pan[i];
        if (v.sounding && hz <= AUDIBLE_HZ) {
            v.pitches = 1;
            v.pitch[0].hz = hz;
            v.pitch[0].colour = k.colour;
        }
        WaveShape stored = {}, wave = {};
        stored.count = 32;
        stored.steps = true;
        for (int n = 0; n < 32; n++) stored.value[n] = s.wave[i][n] / 128.0f;
        if (v.sounding) {
            wave = stored;
            wave.colour = k.colour;
            for (int n = 0; n < 32; n++) wave.value[n] *= height;
        }
        keepPast(k, m.trail[i], wave, tick);
        CapturedWave sample = {};
        if (!v.sounding && !v.off && height > 0) {
            /* The period stops the channel, unless a program plays it as samples. */
            sample     = captured(k, m, i, full);
            v.sounding = sample.peak > 0;
            v.level    = scopeHeight(sample.peak);
        }
        else {
            m.sampledFrom[i] = -1;
        }
        if (!seen) {
            continue;
        }

        Tip tip = channelTip(v, s.period[i], s.volume[i], false);
        Box tile = slim ? gridTile(k, at, w, TILE_HEIGHT, 3, i % 3, i / 3) : gridTile(k, at, w, TILE_HEIGHT, 5, i, 0);
        Box well = drawTile(k, tile, i, v.name, &v, NULL, false, false, tip.text);
        drawSccWave(k, well, v, stored, wave, sample, full, m, i);
        if (i == 4 && !s.ownWave5) {
            /* From under channel 4 to under this one. */
            Box   four = slim ? gridTile(k, at, w, TILE_HEIGHT, 3, 0, 1) : gridTile(k, at, w, TILE_HEIGHT, 5, 3, 0);
            float inset = (tile.b.x - four.a.x) * 0.22f, y = tile.b.y + k.px(1);
            ImVec2 link[4] = { ImVec2(four.a.x + inset, y), ImVec2(four.a.x + inset, y + k.px(4)),
                               ImVec2(tile.b.x - inset, y + k.px(4)), ImVec2(tile.b.x - inset, y) };
            k.dl->AddPolyline(link, 4, ui::WithAlpha(k.c.dim, (int)(255 * look::SCC_LINK)), k.px(1));
        }
    }
    countKeys(k, views, 5);
    if (seen) {
        drawPianoKeys(k, keysBox(k, at, w, sccPanelHeight(k.scale, w)), views, 5, m.keys);
    }
}

}
