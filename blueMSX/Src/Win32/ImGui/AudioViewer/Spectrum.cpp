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
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "Spectrum.h"
#include "ImGuiWidgets.h"
#include "Sound/SoundFeed.h"
extern "C" {
#include "AudioMixer.h"
}

namespace sound {

static const int   POINTS = 2048;       /* of a transform */
static const int   SLOWER = 4;          /* the one for low notes runs on samples that much further apart */
static const int   REACH  = SLOWER - 1; /* samples its smoothing takes to each side */
static const float PI = 3.14159265f;

/* In place, over POINTS complex values. */
static void transform(float* re, float* im)
{
    static float co[POINTS / 2], si[POINTS / 2];
    if (co[0] == 0) {
        for (int i = 0; i < POINTS / 2; i++) {
            co[i] = cosf(2 * PI * i / POINTS);
            si[i] = -sinf(2 * PI * i / POINTS);
        }
    }
    for (int i = 1, j = 0; i < POINTS; i++) {
        int bit = POINTS >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) {
            float t = re[i]; re[i] = re[j]; re[j] = t;
            t = im[i]; im[i] = im[j]; im[j] = t;
        }
    }
    for (int len = 2; len <= POINTS; len *= 2) {
        int half = len / 2, turn = POINTS / len;
        for (int at = 0; at < POINTS; at += len) {
            for (int i = 0; i < half; i++) {
                int   a = at + i, b = a + half;
                float c = co[i * turn], s = si[i * turn];
                float x = re[b] * c - im[b] * s, y = re[b] * s + im[b] * c;
                re[b] = re[a] - x;
                im[b] = im[a] - y;
                re[a] += x;
                im[a] += y;
            }
        }
    }
}

/* The mean square of the sound in each bin, at the full rate and at the slower one. */
static void measure(float* fast, float* slow)
{
    static float left[FEED_MOST], right[FEED_MOST], re[POINTS], im[POINTS], window[POINTS];    /* UI thread only */
    const int length = POINTS * SLOWER, count = length + 2 * REACH;

    if (window[1] == 0) {
        for (int i = 0; i < POINTS; i++) window[i] = 0.5f - 0.5f * cosf(2 * PI * i / POINTS);
    }
    feedOutput(0, count / 2, count / 2, left);
    feedOutput(1, count / 2, count / 2, right);
    for (int i = 0; i < count; i++) left[i] = (left[i] + right[i]) / 2;
    /* Two real signals share one transform. */
    for (int i = 0; i < POINTS; i++) {
        int   at  = REACH + i * SLOWER;
        float sum = 0;
        for (int n = -REACH; n <= REACH; n++) sum += left[at + n] * (SLOWER - (n < 0 ? -n : n));
        re[i] = left[REACH + (length - POINTS) / 2 + i] * window[i];
        im[i] = sum / (SLOWER * SLOWER) * window[i];
    }
    transform(re, im);
    const float unit = 2 / (POINTS * (POINTS * 0.375f)) / 4;    /* 0.375: the window's mean square */
    for (int i = 0; i < POINTS / 2; i++) {
        int   j = (POINTS - i) % POINTS;
        float a = re[i] + re[j], b = im[i] - im[j], c = im[i] + im[j], d = re[j] - re[i];
        fast[i] = (a * a + b * b) * unit;
        slow[i] = (c * c + d * d) * unit;
    }
}

/* The mean square between two places in bins, where a bin reaches half a bin to each side. */
static float between(const float* bins, float from, float to)
{
    float sum = 0;
    for (int i = (int)floorf(from + 0.5f); i < POINTS / 2 && i - 0.5f < to; i++) {
        float a = i - 0.5f > from ? i - 0.5f : from, b = i + 0.5f < to ? i + 0.5f : to;
        sum += bins[i] * (b - a);
    }
    return sum;
}

static float placeOf(float hz)
{
    return logf(hz / look::SPECTRUM_LOW) / logf(look::SPECTRUM_HIGH / look::SPECTRUM_LOW);
}

static void follow(SpectrumMemory& m, int bars, float dt)
{
    float fast[POINTS / 2], slow[POINTS / 2];
    const float bin = (float)AUDIO_SAMPLERATE / POINTS;

    if (m.bars != bars) {
        double at = m.at;
        m = SpectrumMemory();
        m.at   = at;
        m.bars = bars;
    }
    measure(fast, slow);
    for (int i = 0; i < bars; i++) {
        float a = look::SPECTRUM_LOW * powf(look::SPECTRUM_HIGH / look::SPECTRUM_LOW, (float)i / bars);
        float b = look::SPECTRUM_LOW * powf(look::SPECTRUM_HIGH / look::SPECTRUM_LOW, (float)(i + 1) / bars);
        float high = ((a + b) / 2 - look::SPECTRUM_FINE_TO) / (look::SPECTRUM_COARSE_FROM - look::SPECTRUM_FINE_TO);
        high = high < 0 ? 0 : high > 1 ? 1 : high;
        float power = 0;
        if (high > 0) power += high * between(fast, a / bin, b / bin);
        if (high < 1) power += (1 - high) * between(slow, a / bin * SLOWER, b / bin * SLOWER);
        /* 0 dB: a sine of full scale. */
        float db = 10 * log10f(2 * power + 1e-12f) + look::SPECTRUM_TILT * log2f((a + b) / 2 / 1000);
        float y = (db - look::SPECTRUM_FLOOR) / (look::SPECTRUM_TOP - look::SPECTRUM_FLOOR);
        y = y < 0 ? 0 : y > 1 ? 1 : y;
        if (y > m.level[i]) {
            float rise = dt * look::SPECTRUM_RISE;
            m.level[i] += (y - m.level[i]) * (rise < 1 ? rise : 1);
        }
        else {
            m.level[i] = fmaxf(y, m.level[i] - dt * look::SPECTRUM_FALL);
        }
        m.hold[i] -= dt;
        if (m.level[i] >= m.peak[i]) {
            m.peak[i] = m.level[i];
            m.hold[i] = look::SPECTRUM_HOLD;
        }
        else if (m.hold[i] < 0) {
            m.peak[i] = fmaxf(m.level[i], m.peak[i] - dt * look::SPECTRUM_PEAK_FALL);
        }
    }
}

/* The seconds of sound since the bars last followed it, many frames when they were not drawn; at first, after a jump
** or with a new number of bars, long enough to show the present level at once. */
static float sinceLast(const PanelContext& k, SpectrumMemory& m, int bars)
{
    double last = m.at;
    m.at = k.now;
    return last < 0 || m.bars != bars ? 60.0f : (float)(k.now - last);
}

void drawSpectrum(const PanelContext& k, const Box& box, SpectrumMemory& m)
{
    float w = box.w(), foot = k.snap(box.b.y - k.px(look::SPECTRUM_SCALE)), high = foot - box.a.y - k.px(2);
    int   bars = w >= k.px(look::SPECTRUM_WIDE) ? 48 : w >= k.px(look::SPECTRUM_MIDDLE) ? 36 : 28;

    float dt = sinceLast(k, m, bars);
    if (dt > 0 || m.bars != bars) {
        follow(m, bars, dt);
    }
    k.dl->AddRectFilled(ImVec2(box.a.x, foot), ImVec2(box.b.x, foot + k.thin()), k.c.hair);
    for (int hz = 100; hz <= 10000; hz *= 10) {
        char  name[8];
        float x = k.snap(box.a.x + placeOf((float)hz) * w);
        snprintf(name, sizeof(name), hz < 1000 ? "%d" : "%dk", hz < 1000 ? hz : hz / 1000);
        k.dl->AddRectFilled(ImVec2(x, box.a.y), ImVec2(x + k.thin(), foot), k.c.hair);
        drawText(k, ImVec2(x - textWidth(TEXT_MARK, name) / 2, (foot + box.b.y) / 2 + k.px(1)), TEXT_MARK, k.c.faint, name);
    }
    ImU32 colour = ui::WithAlpha(k.colour, (int)(255 * look::SPECTRUM_STRENGTH));
    for (int i = 0; i < bars; i++) {
        float x0 = k.snap(box.a.x + w * i / bars), x1 = k.snap(box.a.x + w * (i + 1) / bars) - k.thin();
        float y = k.snap(foot - m.level[i] * high), top = k.snap(foot - m.peak[i] * high);
        if (y < foot) k.dl->AddRectFilled(ImVec2(x0, y), ImVec2(x1, foot), colour);
        if (m.peak[i] > 0.02f) k.dl->AddRectFilled(ImVec2(x0, top - k.thin()), ImVec2(x1, top), k.c.text);
    }
}

}
