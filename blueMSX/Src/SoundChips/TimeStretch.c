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
#include "TimeStretch.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define TS_FRAME     512
#define TS_HOP       256
#define TS_OVERLAP   (TS_FRAME - TS_HOP)
#define TS_SEARCH    128
#define TS_DECIMATE  4
#define TS_FEATURES  (TS_OVERLAP / TS_DECIMATE - 1)
#define TS_HISTORY   TIME_STRETCH_HISTORY
#define TS_IN_SIZE   32768
#define TS_OUT_SIZE  16384
#define TS_SKIP      8192      /* backlog over the target that is skipped, not caught up */
#define TS_SILENCE   64.0f     /* feature energy below which the overlap is not searched */

struct TimeStretch {
    float  window[TS_FRAME];
    float  ola[TS_FRAME];
    float  diff[2 * TS_SEARCH + TS_OVERLAP];
    float  in[TS_IN_SIZE];
    float  out[TS_OUT_SIZE];
    int    inLen;
    int    outLen;
    double pos;          /* nominal start of the next frame in in[] */
    int    prevStart;    /* where the previous frame was taken from */
    int    haveFrame;
    int    started;
    double lag;          /* backlog over the target when the last call ended */
};

TimeStretch* timeStretchCreate(void)
{
    TimeStretch* ts = (TimeStretch*)calloc(1, sizeof(TimeStretch));
    int i;

    if (ts == NULL) return NULL;
    for (i = 0; i < TS_FRAME; i++) {
        ts->window[i] = (float)(0.5 - 0.5 * cos(2.0 * 3.14159265358979323846 * i / TS_FRAME));
    }
    return ts;
}

void timeStretchDestroy(TimeStretch* ts)
{
    free(ts);
}

void timeStretchReset(TimeStretch* ts, const float* history, int historyCount)
{
    if (historyCount > TS_HISTORY) {
        history += historyCount - TS_HISTORY;
        historyCount = TS_HISTORY;
    }
    memset(ts->in, 0, (TS_HISTORY - historyCount) * sizeof(float));
    memcpy(ts->in + TS_HISTORY - historyCount, history, historyCount * sizeof(float));
    ts->started = 0;
}

static int targetBacklog(double speed)
{
    return TS_FRAME + TS_SEARCH + TS_HOP + (int)ceil(TS_HOP * speed);
}

static void discardInput(TimeStretch* ts, int n)
{
    if (n <= 0) return;
    if (n > ts->inLen) n = ts->inLen;
    memmove(ts->in, ts->in + n, (ts->inLen - n) * sizeof(float));
    ts->inLen     -= n;
    ts->pos       -= n;
    ts->prevStart -= n;
    if (ts->pos < 0) ts->pos = 0;
    if (ts->prevStart + TS_HOP < 0) ts->haveFrame = 0;
}

/* Offset in [lo, hi] whose overlap best continues the previous frame. */
static int bestOffset(TimeStretch* ts, int p, int lo, int hi)
{
    const float* t = ts->in + ts->prevStart + TS_HOP;
    float target[TS_FEATURES];
    float energy = 0.0f;
    double best = -1.0;
    int bestDelta = 0;
    int base = p + lo;
    int span = hi - lo + TS_DECIMATE * (TS_FEATURES - 1) + 1;
    int delta;
    int k;

    for (k = 0; k < TS_FEATURES; k++) {
        target[k] = t[TS_DECIMATE * (k + 1)] - t[TS_DECIMATE * k];
        energy += target[k] * target[k];
    }
    if (energy < TS_SILENCE) {
        return lo <= 0 && hi >= 0 ? 0 : lo;
    }

    for (k = 0; k < span; k++) {
        ts->diff[k] = ts->in[base + k + TS_DECIMATE] - ts->in[base + k];
    }
    for (delta = lo; delta <= hi; delta++) {
        const float* d = ts->diff + (delta - lo);
        float corr = 0.0f;
        float e = 0.0f;
        for (k = 0; k < TS_FEATURES; k++) {
            float x = d[TS_DECIMATE * k];
            corr += target[k] * x;
            e    += x * x;
        }
        if (corr > 0.0f && e > 0.0f) {
            double score = corr / sqrt((double)e);
            if (score > best) {
                best = score;
                bestDelta = delta;
            }
        }
    }
    return best < 0.0 ? (lo <= 0 && hi >= 0 ? 0 : lo) : bestDelta;
}

/* The previous frame is placed a period back in the history, where its first half
** matches the last hop played; its second half plays first. */
static void start(TimeStretch* ts, double speed)
{
    int back = TS_HISTORY - TS_FRAME - TS_SEARCH;
    int i;

    ts->inLen     = TS_HISTORY;
    ts->prevStart = TS_HISTORY - TS_FRAME;  /* bestOffset matches against this frame */
    ts->prevStart = back + bestOffset(ts, back, -TS_SEARCH, TS_SEARCH);
    ts->haveFrame = 1;
    ts->pos       = ts->prevStart + TS_HOP * speed;
    memset(ts->ola, 0, sizeof(ts->ola));
    for (i = 0; i < TS_OVERLAP; i++) {
        ts->ola[i] = ts->window[TS_HOP + i] * ts->in[ts->prevStart + TS_HOP + i];
    }
    ts->outLen  = 0;
    ts->lag     = 0;
    ts->started = 1;
}

/* One output hop; 0 when the input cannot fill a frame. */
static int produceFrame(TimeStretch* ts, double hop, int target)
{
    int p = (int)ts->pos;
    int lo, hi, sel, i;

    if (ts->inLen - p > target + TS_SKIP) {
        ts->pos = ts->inLen - target;
        p = (int)ts->pos;
    }
    if (p + TS_FRAME + TS_SEARCH > ts->inLen) {
        p = ts->inLen - TS_FRAME - TS_SEARCH;
        if (p < 0) return 0;
        ts->pos = p;
    }

    lo = p < TS_SEARCH ? -p : -TS_SEARCH;
    hi = TS_SEARCH;
    sel = p + (ts->haveFrame ? bestOffset(ts, p, lo, hi) : 0);

    for (i = 0; i < TS_FRAME; i++) {
        ts->ola[i] += ts->window[i] * ts->in[sel + i];
    }
    memcpy(ts->out + ts->outLen, ts->ola, TS_HOP * sizeof(float));
    ts->outLen += TS_HOP;
    memmove(ts->ola, ts->ola + TS_HOP, TS_OVERLAP * sizeof(float));
    memset(ts->ola + TS_OVERLAP, 0, TS_HOP * sizeof(float));

    ts->prevStart = sel;
    ts->haveFrame = 1;
    ts->pos += hop;
    return 1;
}

void timeStretchProcess(TimeStretch* ts, const float* in, int inCount,
                        float* out, int outCount, double speed)
{
    int target = targetBacklog(speed);
    double trim;
    int keep;

    if (!ts->started) {
        start(ts, speed);
    }

    keep = (int)ts->pos - TS_SEARCH;
    if (ts->haveFrame && ts->prevStart + TS_HOP < keep) {
        keep = ts->prevStart + TS_HOP;
    }
    /* Enough stays for a frame to be taken again when the input runs short. */
    if (ts->inLen + inCount - TS_FRAME - TS_SEARCH < keep) {
        keep = ts->inLen + inCount - TS_FRAME - TS_SEARCH;
    }
    discardInput(ts, keep);
    if (ts->inLen + inCount > TS_IN_SIZE) {
        discardInput(ts, ts->inLen + inCount - TS_IN_SIZE);
    }
    memcpy(ts->in + ts->inLen, in, inCount * sizeof(float));
    ts->inLen += inCount;

    /* Lean on the hop to hold the backlog at the target. */
    trim = ts->lag / (4.0 * target);
    if (trim >  0.25) trim =  0.25;
    if (trim < -0.25) trim = -0.25;

    while (ts->outLen < outCount && ts->outLen + TS_HOP <= TS_OUT_SIZE) {
        if (!produceFrame(ts, TS_HOP * speed * (1.0 + trim), target)) {
            break;
        }
    }

    if (ts->outLen < outCount) {
        memcpy(out, ts->out, ts->outLen * sizeof(float));
        memset(out + ts->outLen, 0, (outCount - ts->outLen) * sizeof(float));
        ts->outLen = 0;
    }
    else {
        memcpy(out, ts->out, outCount * sizeof(float));
        ts->outLen -= outCount;
        memmove(ts->out, ts->out + outCount, ts->outLen * sizeof(float));
    }
    ts->lag = ts->inLen - ts->pos - target;
}
