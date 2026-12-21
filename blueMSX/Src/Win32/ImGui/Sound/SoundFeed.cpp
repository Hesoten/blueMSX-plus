/*****************************************************************************
**
** Sound chip states and samples at the time they are heard, for the tool windows.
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
#include <windows.h>
#include <string.h>
#include <new>
#include "SoundFeed.h"
#include "LiveFeed.h"
extern "C" {
#include "AudioMixer.h"
#include "Board.h"
#include "Emulator.h"
}

namespace sound {

#define CHIPS           32
#define QUEUE           512     /* a power of two; at most one state every LONG_STRETCH frames */
#define LONG_STRETCH    64      /* mixed frames in one sync: shorter gaps lie within a program's burst of writes */
#define LONGEST_WAIT    512     /* frames after which a state is taken in a burst too */
#define LONGEST_SAME    4096    /* frames until a state is queued again although nothing was written: the noise is stepped from it */
#define VOICE_STRETCH   64      /* frames whose voice samples are taken together: a program's burst of writes syncs far more often */
#define SAMPLES         32768   /* kept of each line, a power of two: the longest delay and FEED_MOST */
#define COVER           8192    /* frames the widest picture but the longest FM waves look back */
#define LONGEST_STEP    0.25    /* seconds the clock moves at most at once while not running */

struct QueuedState {
    UInt32         frame;       /* the first mixed frame this state made */
    UInt32         count;       /* frames from its start to its end values */
    SoundChipState state;
};

/* The latest samples of one chip, or of the whole output: a ring for each line, on the mixer's frames.
** Only the thread that syncs writes, attaches and frees it; the UI makes it, reads it and drops it. */
struct Recording {
    Int32           handle;     /* 0: the whole output */
    int             lines;      /* for a chip its output, then its voices */
    float*          ring;       /* lines times SAMPLES */
    Int32*          staged;     /* a chip's voice samples since they were last taken; NULL without voices */
    volatile UInt32 from;       /* the oldest frame still there */
    volatile UInt32 end;        /* the frame after the last one */
    UInt32          written;    /* the same for the outputs alone; the voices follow in stretches */
    volatile UInt32* changed;   /* for each line the last frame that differs from the one before */
    volatile bool   running;    /* from and end count */
    bool            dropped;    /* by the UI, not freed yet */
};

struct ChipQueue {
    Int32          handle;
    UInt32         pushed;      /* states ever queued */
    bool           started;     /* takenAt counts; before that only a long stretch is certain to be whole */
    UInt32         takenAt;     /* mixed frames when the last one was read */
    QueuedState*   ring;
    Recording*     samples;     /* NULL: no memory */
    Recording*     before;      /* the one samples took over from, shown until that goes back far enough; or NULL */
    bool           voices;      /* samples has them, if the chip has any */
    /* The UI's copy */
    bool           shown;
    SoundChipState heard;
};

#define RECORDINGS      (2 * CHIPS)     /* dropped ones not freed yet included */

/* Guards the ten below. Taken before the mixer's layout lock, never while holding that one. The
** threads that run the machine only try it, so the UI never holds them up. */
static SRWLOCK   lock = SRWLOCK_INIT;
static ChipQueue chips[CHIPS];
static int       chipCount;
static UInt32    newestFrame;   /* mixed so far */
static UInt32    newestStart;   /* the same before the last sync */
static bool      replayed;      /* since the last sync that was not a replay */
static UInt32    boardTime;     /* at the last look */
static unsigned  jumps;         /* how often it went back */

static Recording* recordings[RECORDINGS];
static int       recordingCount;
static volatile bool recordingsChanged;     /* since attachRecordings ran */

/* Of the thread that syncs, which reads them without the lock. */
static Recording* live[RECORDINGS];
static int       liveCount;
static Int32     outputNow[AUDIO_STEREO_BUFFER_SIZE];

static volatile bool frozen;    /* since reverse play: nothing is recorded until play runs forward again */
static void synced(void*, const MixerSyncInfo* info);
static MixerObserver observer = { synced, NULL, 0, outputNow };

static Recording* output;
static bool      isOpen[FEED_USERS];
static FeedWish  wanted[FEED_USERS][CHIPS];
static int       wantedCount[FEED_USERS];
static double    seconds;
static UInt32    lastFrame;
static bool      lastRunning;
static ULONGLONG lastHost;
static double    behind;        /* seconds heard but not yet added to the clock */
static UInt32    shownFrame;    /* the frame the states on show were chosen for */
static UInt32    sampleFrame;   /* the same for samples; stays during reverse play */
static unsigned  jumpsSeen[FEED_USERS];
static bool      jumped[FEED_USERS];

/* Tone, noise and envelope generators whose states were read as they were before an update. */
static void advanceGenerators(SoundChipState& s, UInt32 frames)
{
    if (s.parts & SOUND_PART_PSG)  soundPsgAdvance(&s.psg, frames);
    if (s.parts & SOUND_PART_PSG2) soundPsgAdvance(&s.psg2, frames);
    if (s.parts & SOUND_PART_DCSG) soundPsgNoiseAdvance(&s.dcsg.noise, frames);
}

/* With the lock held. frame: where the state starts; mixed: frames mixed so far. */
static void take(Mixer* mixer, ChipQueue& c, UInt32 frame, UInt32 mixed)
{
    QueuedState& next = c.ring[c.pushed & (QUEUE - 1)];
    const QueuedState* last = c.pushed > 0 ? &c.ring[(c.pushed - 1) & (QUEUE - 1)] : NULL;

    memset(&next.state, 0, sizeof(next.state));
    if (!mixerReadState(mixer, c.handle, &next.state)) {
        return;
    }
    c.takenAt = mixed;
    if (last && frame - last->frame < LONGEST_SAME) {
        SoundChipState same = last->state;
        advanceGenerators(same, frame - last->frame);
        if (memcmp(&same, &next.state, sizeof(same)) == 0) {
            return;
        }
    }
    next.frame = frame;
    next.count = mixed - frame;
    c.pushed++;
}

/* With the lock held: a rewind, a state load or a step back takes the machine's time back. */
static void noteTime()
{
    UInt32 now = boardSystemTime();
    if ((Int32)(now - boardTime) < 0) {
        jumps++;
    }
    boardTime = now;
}

static void freeRecording(Recording* r)
{
    if (r != NULL) {
        delete[] r->ring;
        delete[] r->staged;
        delete[] r->changed;
        delete r;
    }
}

/* With the lock held, on the thread that syncs or with that one gone: starts new recordings, ends and
** frees the dropped ones. */
static void attachRecordings()
{
    Mixer* mixer = mixerGetGlobalMixer();

    for (int i = 0; i < liveCount; i++) {
        if (live[i]->dropped && live[i]->staged) {
            mixerCaptureVoices(mixer, live[i]->handle, NULL);
        }
    }
    int kept = 0;
    for (int i = 0; i < recordingCount; i++) {
        Recording* r = recordings[i];
        bool known = false;
        for (int k = 0; k < liveCount; k++) known |= live[k] == r;
        if (r->dropped) {
            freeRecording(r);
            continue;
        }
        if (!known && r->staged) {
            mixerCaptureVoices(mixer, r->handle, r->staged);
        }
        recordings[kept++] = r;
    }
    recordingCount = kept;
    memcpy(live, recordings, kept * sizeof(live[0]));
    liveCount = kept;
    observer.wantsSamples = kept > 0;
    recordingsChanged = false;
}

/* What a chip made, spread over frames: the average where it made more samples. */
static void spread(const Int32* in, UInt32 made, float* ring, UInt32 first, UInt32 count)
{
    if (made == count) {
        UInt32 at = first & (SAMPLES - 1), whole = count < SAMPLES - at ? count : SAMPLES - at;
        for (UInt32 i = 0; i < whole; i++) ring[at + i] = (float)in[i];
        for (UInt32 i = whole; i < count; i++) ring[i - whole] = (float)in[i];
        return;
    }
    for (UInt32 i = 0; i < count; i++) {
        UInt32 a = (UInt32)((UInt64)i * made / count), b = (UInt32)((UInt64)(i + 1) * made / count);
        float  sum = 0;
        if (b == a) b = a + 1;
        for (UInt32 n = a; n < b; n++) sum += in[n];
        ring[(first + i) & (SAMPLES - 1)] = sum / (b - a);
    }
}

static void noteChange(Recording* r, int line, UInt32 first, UInt32 count)
{
    const float* ring = r->ring + line * SAMPLES;
    for (UInt32 f = first + count; f != first; f--) {
        if (ring[(f - 1) & (SAMPLES - 1)] != ring[(f - 2) & (SAMPLES - 1)]) {
            r->changed[line] = f - 1;
            return;
        }
    }
}

static void recordOutput(Recording* r, const MixerSyncChannel* chip, UInt32 first, UInt32 count)
{
    const float full = 1 / 32767.0f;

    for (UInt32 i = 0; i < count; i++) {
        float v = 0;
        if (chip && chip->samples) {
            v = chip->stereo ? (chip->samples[2 * i] + (float)chip->samples[2 * i + 1]) / 2 : (float)chip->samples[i];
        }
        r->ring[(first + i) & (SAMPLES - 1)] = v * full;
    }
}

static void recordVoices(Recording* r, const MixerSyncChannel* chip, UInt32 first, UInt32 count)
{
    MixerVoices* voices = chip && r->staged && chip->voices && chip->voices->capture == r->staged ? chip->voices : NULL;
    UInt32 due = voices ? voices->due : 0;
    for (int v = 0; v < r->lines - 1; v++) {
        float* ring = r->ring + (v + 1) * SAMPLES;
        float  last = ring[(first - 1) & (SAMPLES - 1)];
        UInt32 made = voices ? voices->captured[v] : 0, part = count, at = first;
        if (made < due) {
            /* A part of a chip that is silent makes none: before the first of these samples, or after the last. */
            part = (UInt32)((UInt64)made * count / due);
            at   = last == 0 ? first + count - part : first;
            for (UInt32 i = 0; i < count; i++) ring[(first + i) & (SAMPLES - 1)] = 0;
        }
        if (made > 0 && part > 0) {
            spread(r->staged + v * MIXER_CAPTURE, made, ring, at, part);
        }
        else if (due == 0) {
            /* A chip slower than the mixer makes nothing in a short stretch. */
            for (UInt32 i = 0; i < count; i++) ring[(first + i) & (SAMPLES - 1)] = voices ? last : 0;
        }
    }
    if (voices) {
        memset(voices->captured, 0, sizeof(voices->captured));
        voices->due = 0;
    }
}

static void record(const MixerSyncInfo* info)
{
    UInt32 first = info->endFrame - info->count;

    if (liveCount == 0 || info->channels == NULL) {
        return;
    }
    if (emulatorGetPlayReverse()) {
        frozen = true;
    }
    if (frozen) {
        for (int c = 0; c < info->channelCount; c++) {
            MixerVoices* voices = info->channels[c].voices;
            if (voices && voices->capture) {
                memset(voices->captured, 0, sizeof(voices->captured));
                voices->due = 0;
            }
        }
        return;
    }
    for (int i = 0; i < liveCount; i++) {
        Recording* r = live[i];
        if (r->running && r->written != first) {
            r->running = false;
        }
        if (!r->running) {
            r->from = r->end = first;
            for (int line = 0; line < r->lines; line++) r->changed[line] = first;
            MemoryBarrier();
            r->running = true;
        }
        const MixerSyncChannel* chip = NULL;
        if (r->handle == 0) {
            for (UInt32 n = 0; n < info->count; n++) {
                r->ring[(first + n) & (SAMPLES - 1)] = outputNow[2 * n] / 32767.0f;
                r->ring[SAMPLES + ((first + n) & (SAMPLES - 1))] = outputNow[2 * n + 1] / 32767.0f;
            }
        }
        else {
            for (int c = 0; c < info->channelCount; c++) {
                if (info->channels[c].handle == r->handle) chip = &info->channels[c];
            }
            recordOutput(r, chip, first, info->count);
        }
        r->written = info->endFrame;
        UInt32 count = r->written - r->end;
        if (count < VOICE_STRETCH) {
            continue;
        }
        if (r->handle != 0) {
            recordVoices(r, chip, r->end, count);
        }
        for (int line = 0; line < r->lines; line++) noteChange(r, line, r->end, count);
        MemoryBarrier();
        if (info->endFrame - r->from > SAMPLES) {
            r->from = info->endFrame - SAMPLES;
        }
        r->end = info->endFrame;
    }
}

static void synced(void*, const MixerSyncInfo* info)
{
    record(info);
    if ((chipCount == 0 && !recordingsChanged) || !TryAcquireSRWLockExclusive(&lock)) {
        return;
    }
    if (recordingsChanged) {
        attachRecordings();
    }
    if (info->replay) {
        replayed = true;
        ReleaseSRWLockExclusive(&lock);
        return;
    }
    for (int i = 0; i < chipCount; i++) {
        ChipQueue& c = chips[i];
        if (replayed || !c.started) {
            c.started = true;
            c.takenAt = info->endFrame;
        }
        if (info->count >= LONG_STRETCH || info->endFrame - c.takenAt >= LONGEST_WAIT) {
            take(mixerGetGlobalMixer(), c, info->endFrame - info->count, info->endFrame);
        }
    }
    noteTime();
    replayed    = false;
    newestFrame = info->endFrame;
    newestStart = info->endFrame - info->count;
    ReleaseSRWLockExclusive(&lock);
}

/* While paused no sync comes, yet a debugger or a step changes registers. */
static void drain(void*, int point)
{
    if (point == EMU_TAP_STOPPED) {
        /* The emulator thread is gone: the lock and every chip start over. */
        InitializeSRWLock(&lock);
        for (int i = 0; i < chipCount; i++) {
            chips[i].pushed  = 0;
            chips[i].started = false;
            chips[i].shown   = false;
        }
        for (int i = 0; i < recordingCount; i++) {
            recordings[i]->running = false;
        }
        attachRecordings();
        return;
    }
    if (point != EMU_TAP_IDLE || chipCount == 0 || !TryAcquireSRWLockExclusive(&lock)) {
        return;
    }
    for (int i = 0; i < chipCount; i++) {
        take(mixerGetGlobalMixer(), chips[i], newestStart, newestFrame);
    }
    noteTime();
    ReleaseSRWLockExclusive(&lock);
}

/* With the lock held. NULL: no memory or no room. One dropped for the same chip is taken back. */
static Recording* recordingOf(Int32 handle, int lines, bool voices)
{
    for (int i = 0; i < recordingCount; i++) {
        if (recordings[i]->handle == handle && recordings[i]->lines == lines && recordings[i]->dropped) {
            recordings[i]->dropped = false;
            return recordings[i];
        }
    }
    if (recordingCount == RECORDINGS) {
        return NULL;
    }
    Recording* r = new (std::nothrow) Recording();
    if (r == NULL) {
        return NULL;
    }
    r->handle = handle;
    r->lines  = lines;
    r->ring   = new (std::nothrow) float[(size_t)lines * SAMPLES]();
    r->staged = voices ? new (std::nothrow) Int32[(size_t)(lines - 1) * MIXER_CAPTURE] : NULL;
    r->changed = new (std::nothrow) UInt32[lines]();
    if (r->ring == NULL || r->changed == NULL || (voices && r->staged == NULL)) {
        freeRecording(r);
        return NULL;
    }
    recordings[recordingCount++] = r;
    observer.wantsSamples = 1;
    recordingsChanged = true;
    return r;
}

static void dropRecording(Recording* r)
{
    if (r != NULL) {
        r->dropped = true;
        recordingsChanged = true;
    }
}

static bool anyOpen()
{
    return isOpen[FEED_VIEWER] || isOpen[FEED_MIXER];
}

bool feedOpen(FeedUser user)
{
    static bool drained;    /* stays after closing, to free what is dropped when the machine stops */

    if (!anyOpen()) {
        if (!drained && !liveFeedAddDrain(drain, NULL)) {
            return false;
        }
        drained = true;
        mixerSetObserver(mixerGetGlobalMixer(), &observer);
        lastFrame = mixerMeterHeardFrame(mixerGetGlobalMixer());
        lastRunning = false;
        lastHost  = 0;
        behind    = 0;
        shownFrame  = lastFrame;
        sampleFrame = lastFrame;
    }
    isOpen[user] = true;
    return true;
}

static void dropChip(int i)
{
    delete[] chips[i].ring;
    dropRecording(chips[i].samples);
    dropRecording(chips[i].before);
    chips[i] = chips[--chipCount];
    memset(&chips[chipCount], 0, sizeof(chips[chipCount]));
}

void feedClose(FeedUser user)
{
    isOpen[user]      = false;
    wantedCount[user] = 0;
    if (anyOpen()) {
        return;
    }
    AcquireSRWLockExclusive(&lock);
    while (chipCount > 0) {
        dropChip(chipCount - 1);
    }
    dropRecording(output);
    output = NULL;
    ReleaseSRWLockExclusive(&lock);
}

static bool runsForward()
{
    return emulatorGetState() == EMU_RUNNING && !emulatorGetPlayReverse();
}

static UInt32 newerOf(UInt32 a, UInt32 b)
{
    return (Int32)(a - b) > 0 ? a : b;
}

/* frame: the one heard, or while not running the newest, so that a step moves the clock on. */
static void advanceClock(UInt32 frame, bool running)
{
    ULONGLONG now = GetTickCount64();
    double host = lastHost ? (now - lastHost) / 1000.0 : 0;
    Int32  step = (Int32)(frame - lastFrame);
    double rate = mixerGetSampleRate(mixerGetGlobalMixer());

    lastHost = now;
    if (running != lastRunning && running) {
        /* Sound mixed but not heard before the pause is heard now. */
        lastFrame = frame;
        step = 0;
    }
    lastRunning = running;
    if (step > 0) {
        behind += step / rate;
        lastFrame = frame;
    }
    if (!running) {
        seconds += behind < LONGEST_STEP ? behind : LONGEST_STEP;
        behind = 0;
        return;
    }
    double play = behind < host * 1.25 ? behind : host * 1.25;
    seconds += play;
    behind = behind - play < 0.1 ? behind - play : 0.1;
}

static Recording* recordChipOf(Mixer* mixer, const FeedWish& wish)
{
    MixerVoiceInfo voices[MIXER_MAX_VOICES];
    int lines = 1 + (wish.voices ? mixerGetVoices(mixer, wish.handle, voices, MIXER_MAX_VOICES) : 0);
    return recordingOf(wish.handle, lines, lines > 1);
}

/* What the open windows want together. */
static int wishesOfAll(FeedWish* all)
{
    int n = 0;
    for (int u = 0; u < FEED_USERS; u++) {
        for (int k = 0; k < wantedCount[u]; k++) {
            int i = 0;
            while (i < n && all[i].handle != wanted[u][k].handle) i++;
            if (i == CHIPS) continue;
            if (i == n) {
                all[n].handle = wanted[u][k].handle;
                all[n++].voices = false;
            }
            all[i].voices |= wanted[u][k].voices;
        }
    }
    return n;
}

/* It goes back from the moment shown as far as the pictures look. */
static bool covers(const Recording* r)
{
    return r != NULL && r->running && (Int32)(sampleFrame - r->from) > COVER;
}

/* Moves the envelopes on to part of the way, 0 to 1, from their start to their end. */
static void advanceOpll(SoundOpllState& s, float part)
{
    for (int i = 0; i < 18; i++) {
        SoundOperator& op = s.op[i / 2][i % 2];
        /* Louder at the end, yet past the attack: that came right at the start. */
        bool struck = op.envelopeEnd < op.envelope && op.stageEnd != SOUND_ATTACK;
        if (part >= 1 || struck) {
            op.stage    = op.stageEnd;
            op.envelope = op.envelopeEnd;
        }
        else {
            op.stage    = op.stage == SOUND_OFF ? op.stageEnd : op.stage;
            op.envelope = (UInt8)(op.envelope + (op.envelopeEnd - op.envelope) * part + 0.5f);
        }
    }
}

/* An attenuation on its way from the state before to its end. Louder at the end, yet past the attack, or struck
** anew: that came right at the start. */
static void advanceLevel(UInt16& level, UInt16 before, int stage, bool struck, float part)
{
    if (!struck && stage != SOUND_OFF && (level >= before || stage == SOUND_ATTACK)) {
        level = (UInt16)(before + (level - before) * part + 0.5f);
    }
}

/* Chips that report their envelopes only as they are after an update. */
static void advanceLevels(SoundChipState& s, const SoundChipState& before, float part)
{
    for (int i = 0; i < 18 && (s.parts & before.parts & SOUND_PART_FM); i++) {
        for (int n = 0; n < s.fm.ch[i].operators; n++) {
            advanceLevel(s.fm.ch[i].op[n].envelope, before.fm.ch[i].op[n].envelope, s.fm.ch[i].op[n].stage,
                         s.fm.ch[i].keyOns != before.fm.ch[i].keyOns, part);
        }
    }
    for (int i = 0; i < 24 && (s.parts & before.parts & SOUND_PART_WAVE); i++) {
        SoundWaveChannel& c = s.wave.ch[i];
        const SoundWaveChannel& b = before.wave.ch[i];
        advanceLevel(c.envelope, b.envelope, c.stage, c.keyOns != b.keyOns, part);
        if (c.keyOns == b.keyOns && c.position > b.position) {
            c.position = (UInt16)(b.position + (c.position - b.position) * part);
        }
    }
    if ((s.parts & before.parts & SOUND_PART_ADPCM) && s.adpcm.keyOns == before.adpcm.keyOns && s.adpcm.position > before.adpcm.position) {
        s.adpcm.position = before.adpcm.position + (UInt32)((s.adpcm.position - before.adpcm.position) * part);
    }
}

void feedFrame(FeedUser user, const FeedWish* wishes, int wishCount)
{
    FeedWish all[CHIPS];
    Mixer* mixer   = mixerGetGlobalMixer();
    bool   running = runsForward();
    UInt32 heard   = mixerMeterHeardFrame(mixer);

    wantedCount[user] = wishCount < CHIPS ? wishCount : CHIPS;
    memcpy(wanted[user], wishes, wantedCount[user] * sizeof(wanted[user][0]));
    int count = wishesOfAll(all);

    AcquireSRWLockExclusive(&lock);
    /* A short halt, as while a menu is open, keeps the picture and the clock. */
    if (emulatorGetState() != EMU_SUSPENDED) {
        advanceClock(running ? heard : newestFrame, running);
        shownFrame = running ? heard : newestFrame;
    }
    else {
        lastHost = GetTickCount64();
        lastRunning = false;
    }
    if (running) {
        frozen = false;
    }
    if (!frozen && !emulatorGetPlayReverse()) {
        sampleFrame = shownFrame;
    }
    jumped[user]    = jumps != jumpsSeen[user];
    jumpsSeen[user] = jumps;
    if (output == NULL) {
        output = recordingOf(0, 2, false);
    }
    for (int i = chipCount - 1; i >= 0; i--) {
        int k = 0;
        while (k < count && all[k].handle != chips[i].handle) k++;
        if (k == count) {
            dropChip(i);
        }
    }
    for (int k = 0; k < count; k++) {
        int i = 0;
        while (i < chipCount && chips[i].handle != all[k].handle) i++;
        if (i == chipCount && chipCount < CHIPS) {
            QueuedState* ring = new (std::nothrow) QueuedState[QUEUE];
            if (ring != NULL) {
                chips[chipCount].handle  = all[k].handle;
                chips[chipCount].ring    = ring;
                chipCount++;
            }
        }
    }
    for (int i = 0; i < chipCount; i++) {
        for (int k = 0; k < count; k++) {
            if (all[k].handle != chips[i].handle) continue;
            /* A window that wants more or less than is recorded starts it anew. */
            if (chips[i].samples && chips[i].voices != all[k].voices) {
                dropRecording(chips[i].before);
                chips[i].before  = chips[i].samples;
                chips[i].samples = NULL;
            }
            if (chips[i].samples == NULL) {
                chips[i].samples = recordChipOf(mixer, all[k]);
                chips[i].voices  = all[k].voices;
            }
        }
        if (chips[i].before && covers(chips[i].samples)) {
            dropRecording(chips[i].before);
            chips[i].before = NULL;
        }
    }
    for (int i = 0; i < chipCount; i++) {
        ChipQueue& c = chips[i];
        UInt32 back = 1;
        /* The oldest slot is where the next state is read into. */
        while (back < c.pushed && back < QUEUE - 1 &&
               (Int32)(c.ring[(c.pushed - back) & (QUEUE - 1)].frame - shownFrame) > 0) {
            back++;
        }
        c.shown = c.pushed > 0;
        if (c.shown) {
            const QueuedState& q = c.ring[(c.pushed - back) & (QUEUE - 1)];
            c.heard = q.state;
            UInt32 since = newerOf(shownFrame, q.frame) - q.frame;
            advanceGenerators(c.heard, since < 4 * LONGEST_SAME ? since : 4 * LONGEST_SAME);
            float part = since < q.count ? (float)since / q.count : 1;
            advanceOpll(c.heard.opll, part);
            if (part < 1 && back < c.pushed) {
                advanceLevels(c.heard, c.ring[(c.pushed - back - 1) & (QUEUE - 1)].state, part);
            }
        }
    }
    ReleaseSRWLockExclusive(&lock);
}

const SoundChipState* feedState(Int32 handle)
{
    for (int i = 0; i < chipCount; i++) {
        if (chips[i].handle == handle) {
            return chips[i].shown ? &chips[i].heard : NULL;
        }
    }
    return NULL;
}

enum Found { NO_SAMPLES, LEVEL_SAMPLES, SAMPLES_FOUND };

/* out is filled only for the last. */
static Found samplesOf(const Recording* r, int line, int before, int after, float* out)
{
    int count = before + after;

    if (r == NULL || !r->running || line < 0 || line >= r->lines || count > FEED_MOST) {
        return NO_SAMPLES;
    }
    UInt32 end = r->end, from = r->from, changed = r->changed[line];
    UInt32 last = sampleFrame + after;
    MemoryBarrier();
    if ((Int32)(last - end) > 0) last = end;
    if (end - last + count > SAMPLES - AUDIO_MONO_BUFFER_SIZE) {
        return NO_SAMPLES;
    }
    /* Most voices are silent most of the time: that is known without looking at their samples. */
    UInt32 first = last - count;
    if ((Int32)(last - from) <= 0 || ((Int32)(changed - first) <= 0 && (Int32)(from - first) <= 0)) {
        return LEVEL_SAMPLES;
    }
    if ((Int32)(from - first) > 0) {
        memset(out, 0, (from - first) * sizeof(out[0]));
        out  += from - first;
        count = last - from;
        first = from;
    }
    const float* ring = r->ring + line * SAMPLES;
    int at = first & (SAMPLES - 1), whole = count < SAMPLES - at ? count : SAMPLES - at;
    memcpy(out, ring + at, whole * sizeof(out[0]));
    memcpy(out + whole, ring, (count - whole) * sizeof(out[0]));
    return SAMPLES_FOUND;
}

bool feedSamples(Int32 handle, int line, int before, int after, float* out)
{
    const Recording* r = NULL;
    for (int i = 0; i < chipCount; i++) {
        if (chips[i].handle != handle) continue;
        r = chips[i].before && line + 1 < chips[i].before->lines ? chips[i].before : chips[i].samples;
    }
    return samplesOf(r, line + 1, before, after, out) == SAMPLES_FOUND;
}

bool feedOutput(int side, int before, int after, float* out)
{
    if (samplesOf(output, side, before, after, out) == SAMPLES_FOUND) {
        return true;
    }
    memset(out, 0, (before + after) * sizeof(out[0]));
    return false;
}

double feedSeconds()
{
    return seconds;
}

bool feedJumped(FeedUser user)
{
    return jumped[user];
}

}
