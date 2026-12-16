/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/SoundChips/AudioMixer.h,v $
**
** $Revision: 1.14 $
**
** $Date: 2009-07-03 21:27:14 $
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
#ifndef AUDIO_MIXER_H
#define AUDIO_MIXER_H

#include "MsxTypes.h"

/* Type definitions */
typedef struct Mixer Mixer;

#define AUDIO_MONO_BUFFER_SIZE    10000
#define AUDIO_STEREO_BUFFER_SIZE  (2 * AUDIO_MONO_BUFFER_SIZE)

#define AUDIO_SAMPLERATE       44100

typedef enum { 
    MIXER_CHANNEL_PSG = 0,
    MIXER_CHANNEL_SCC,
    MIXER_CHANNEL_MSXMUSIC,
    MIXER_CHANNEL_MSXAUDIO,
    MIXER_CHANNEL_MOONSOUND,
    MIXER_CHANNEL_YAMAHA_SFG,
    MIXER_CHANNEL_KEYBOARD,
    MIXER_CHANNEL_PCM,
    MIXER_CHANNEL_IO,
    MIXER_CHANNEL_MIDI,
    MIXER_CHANNEL_CASSETTE,
    /* The two outputs of a YM2608 (OPNA). A board mixes them outside the
    ** chip, so the balance between them is not the chip's: each has its
    ** own level here. */
    MIXER_CHANNEL_OPNA_FM,
    MIXER_CHANNEL_OPNA_SSG,
    /* Every Y8960 block shares this one type, so the cartridge can be
    ** balanced against the machine with a single control. */
    MIXER_CHANNEL_Y8960,
    MIXER_CHANNEL_TYPE_COUNT
} MixerAudioType;

typedef enum {
    MIXER_CHANNEL_LEFT = 0,
    MIXER_CHANNEL_RIGHT
} MixerChannelPan;

#define MAX_CHANNELS 32

typedef Int32* (*MixerUpdateCallback)(void*, UInt32);
typedef void (*MixerSetSampleRateCallback)(void*, UInt32);
typedef Int32 (*MixerWriteCallback)(void*, Int16*, UInt32);
typedef UInt32 (*MixerDelayCallback)(void*);

/* Constructor and destructor */
Mixer* mixerCreate();
void mixerDestroy(Mixer* mixer);

Mixer* mixerGetGlobalMixer();

void mixerSetMasterVolume(Mixer* mixer, Int32 volume);
void mixerEnableMaster(Mixer* mixer, Int32 enable);
void mixerSetStereo(Mixer* mixer, Int32 stereo);
UInt32 mixerGetSampleRate(Mixer* mixer);
void mixerSetSampleRate(Mixer* mixer, UInt32 rate);

void mixerSetChannelTypeVolume(Mixer* mixer, Int32 channelType, Int32 volume);
void mixerSetChannelTypePan(Mixer* mixer, Int32 channelType, Int32 pan);
void mixerEnableChannelType(Mixer* mixer, Int32 channelType, Int32 enable);
Int32 mixerIsChannelTypeActive(Mixer* mixer, Int32 channelType, Int32 reset);

/* Write callback registration for audio drivers */
void mixerSetWriteCallback(Mixer* mixer, MixerWriteCallback callback, void*, int);

/* Optional read-only tap on the master mix, for the live recorder; it gets
** what each sync made at the end of that sync, a replay left out. Pass
** callback=NULL to remove the tap. */
void mixerSetTapCallback(Mixer* mixer, MixerWriteCallback callback, void* ref);
int  mixerIsTapped(Mixer* mixer);
/* Stereo frames the mix owes for the board time since its last sync; made by
** the next sync. Emulation thread. */
UInt32 mixerPendingFrames(Mixer* mixer);

/* Frames handed to the driver that have not been heard yet. The meters
** subtract it to show what plays now. UI thread; NULL means none. */
void mixerSetDelayCallback(Mixer* mixer, MixerDelayCallback callback, void* ref);

/* Level meters for the UI thread: 0..100 on a power-curve scale, the RMS
** of ~46 ms around what plays now, measured before the master mute.
** Channel types leave out the master volume. */
Int32 mixerMeterGetTypePercent(Mixer* mixer, Int32 channelType, int leftRight);
Int32 mixerMeterGetMasterPercent(Mixer* mixer, int leftRight);
/* UI thread: the mixed frame the meters take as playing now. Can step back a little. */
UInt32 mixerMeterHeardFrame(Mixer* mixer);
/* The same for one chip, by the handle mixerGetInstances reports. */
Int32 mixerMeterGetInstancePercent(Mixer* mixer, Int32 handle, int leftRight);
/* UI thread: measure each chip and voice only while enabled, as these meters
** cost every chip time and memory; they read 0 while disabled. Each window that
** enables them disables them again; they stay on while any has them. */
void mixerEnableDetailMeters(Mixer* mixer, Int32 enable);

/* File logging methods */
void mixerStartLog(Mixer* mixer, char* fileName);
int  mixerIsLogging(Mixer* mixer);
/* 1 while the emulation replays time already run: that sound stays out of the
** log and the tap. */
void mixerSetReplay(Mixer* mixer, int replay);
void mixerStopLog(Mixer* mixer);

/* Internal interface methods */
void mixerReset(Mixer* mixer);
void mixerSync(Mixer* mixer);
/* Signed position of board time `time` past the next sample mixerSync renders, in
** samples with phaseBits fraction bits; saturates. Emulation thread only. */
Int32 mixerSamplePhase(Mixer* mixer, UInt32 time, int phaseBits);

/* Returns 0 when every channel is taken; 0 is never a handle, and unregistering it does nothing. */
Int32 mixerRegisterChannel(Mixer* mixer, Int32 audioType, Int32 stereo, 
                           MixerUpdateCallback callback, MixerSetSampleRateCallback rateCallback,
                           void*param);
void mixerSetEnable(Mixer* mixer, int enable);
void mixerUnregisterChannel(Mixer* mixer, Int32 handle);

/* Fills the parts of dst the chip has and returns them as SOUND_PART_* bits. Runs on any thread
** with the layout lock held: only reads fields, never calls the mixer. */
struct SoundChipState;
typedef UInt32 (*MixerStateCallback)(void* ref, struct SoundChipState* dst);
/* Chip, after registering: ref is the one it registered with. */
void mixerSetStateCallback(Mixer* mixer, Int32 handle, MixerStateCallback callback);
/* Any thread: reads a chip's state; 0 when no chip with that handle reports one. */
int  mixerReadState(Mixer* mixer, Int32 handle, struct SoundChipState* dst);

/* Copies up to count bytes of a chip's sample memory, as the chip addresses it; returns how many there are.
** Runs as the state callback does. */
typedef UInt32 (*MixerMemoryCallback)(void* ref, UInt32 address, UInt8* dst, UInt32 count);
void mixerSetMemoryCallback(Mixer* mixer, Int32 handle, MixerMemoryCallback callback);
/* For such a callback: from a memory in one piece. */
UInt32 mixerCopyMemory(const UInt8* memory, UInt32 size, UInt32 address, UInt8* dst, UInt32 count);
/* Any thread. */
UInt32 mixerReadMemory(Mixer* mixer, Int32 handle, UInt32 address, UInt8* dst, UInt32 count);

/* What one chip gave a sync. */
typedef struct {
    Int32  handle;
    Int32  stereo;          /* samples are L/R pairs */
    const Int32* samples;   /* before the mixer's volume; NULL: none */
    struct MixerVoices* voices;     /* NULL without voices */
} MixerSyncChannel;

typedef struct {
    UInt32 endFrame;    /* count of mixed frames, the last of this sync included */
    UInt32 count;       /* frames this sync mixed, all with the registers as they are now */
    Int32  replay;      /* time already run, mixed again */
    Int32  channelCount;
    const MixerSyncChannel* channels;   /* only while the observer wants samples */
} MixerSyncInfo;

/* synced runs after each sync that mixed frames, on the thread that synced and without
** the layout lock. The observer is read on that thread, so it must never be freed. */
typedef struct {
    void (*synced)(void* ref, const MixerSyncInfo* info);
    void* ref;
    volatile Int32 wantsSamples;    /* fill master and MixerSyncInfo's channels */
    /* Room for AUDIO_STEREO_BUFFER_SIZE values: gets the L/R pairs of each sync before
    ** the master mute and the clipping; silent during the turboR PCM mute. */
    Int32* master;
} MixerObserver;
void mixerSetObserver(Mixer* mixer, const MixerObserver* observer);

/* Slot of the device whose chips are about to register, so instances of
** one chip type can be told apart. slot < 0: a device without a slot.
** Chips registered until the next call with a slot form one device. */
void mixerSetCreateSlot(Mixer* mixer, int slot, int sslot);
/* Name of the chip about to register, for a device with several chips;
** NULL or mixerSetCreateSlot drops it. */
void mixerSetCreateName(Mixer* mixer, const char* name);

typedef struct {
    Int32 handle;
    Int32 type;
    Int32 stereo;
    Int32 slot;     /* -1: built in or on I/O ports only */
    Int32 sslot;
    Int32 index;    /* 1 for the first of its type at that slot, then 2... */
    char  name[16]; /* "" unless mixerSetCreateName gave one */
    Int32 device;   /* equal for the chips of one device; 0 without a slot */
    Int32 hasState; /* mixerReadState works for it */
    Int32 silenced; /* a mute, a solo elsewhere or a volume of 0 silences it */
    float reach;    /* amplitude gain of its pan, 1 at the centre */
} MixerInstanceInfo;

/* UI thread: copy up to max registered instances into out and return how
** many there are; *generation changes whenever the list changes. */
int mixerGetInstances(Mixer* mixer, MixerInstanceInfo* out, int max, UInt32* generation);

/* UI thread: detailed mixer settings of one instance, kept across machine
** changes. volume 0..100 on the type mixer's curve, 100 = unchanged; mute
** wins over solo, and while any solo is on only soloed instances play. */
int  mixerSetInstance(Mixer* mixer, Int32 type, Int32 slot, Int32 sslot, Int32 index,
                      Int32 volume, Int32 mute, Int32 solo);   /* 0: table full */
/* UI thread, with the emulator thread gone: replace the lock that guards
** the channel layout, in case that thread was killed while holding it. */
void  mixerResetLayoutLock(Mixer* mixer);

/* Once a start or a cartridge change has put the chips in place: a chip that
** did not come back keeps its own volume and mute, not its voices' or solos. */
void mixerForgetRemovedInstances(Mixer* mixer);

/* Voices of one chip, for per-voice gain and metering. The mixer owns the
** table and lends it to the chip, so the UI can write gains without the
** chip's lifetime; the chip must drop it when it unregisters. */
#define MIXER_MAX_VOICES 48

typedef struct MixerVoices {
    Int32  count;
    Int32  live;                        /* the chip feeds these voices now */
    /* Bit n: voice n is silent in the chip's current mode, such as FM 7-9
    ** in rhythm mode. Written whole by the chip; voices past 31 never are. */
    volatile UInt32 idle;
    float  scale;                       /* voice sample to chip output units */
    Int32  active;                      /* any gain is not unity: apply it */
    Int32  metering;                    /* the levels are wanted: sum them */
    Int32  gain[MIXER_MAX_VOICES];      /* 4096 = unity */
    float  gainF[MIXER_MAX_VOICES];
    /* Gain from each voice's metered sample to the chip's left and right outputs, 4096 = unity; the chip
    ** sets it once per update from its pan and level registers. Unity for a chip that has none. */
    UInt16 side[MIXER_MAX_VOICES][2];
    /* While metering, the chip adds each voice's sample after the gain,
    ** once per sample; the mixer takes them every few milliseconds. */
    Int64  sum[MIXER_MAX_VOICES];
    UInt64 sumSq[MIXER_MAX_VOICES];
    UInt32 samples;
    /* While set, each voice's samples also go to its MIXER_CAPTURE places here; who set it takes them
    ** after some syncs and clears captured and due. */
    Int32* capture;
    UInt32 captured[MIXER_MAX_VOICES];
    UInt32 due;         /* made for a voice that never paused; a silent one may have put fewer there */
} MixerVoices;

/* More samples than a chip makes for one voice until they are taken. */
#define MIXER_CAPTURE 8192

/* The thread that syncs: hands the voice samples of a chip over through buffer, NULL ends it. */
void mixerCaptureVoices(Mixer* mixer, Int32 handle, Int32* buffer);

/* Chip, once per update: whether gains or levels need the voices apart. */
#define mixerVoicesWanted(v) ((v) != NULL && ((v)->active || (v)->metering))

/* Chip, once per update: the gain from a voice's metered sample to each side of the chip's output, 4096 = unity. */
static __inline void mixerVoiceSides(MixerVoices* voices, int voice, Int32 left, Int32 right)
{
    if (voices && voice >= 0 && voice < MIXER_MAX_VOICES) {
        voices->side[voice][0] = (UInt16)(left < 0 ? 0 : left > 4096 ? 4096 : left);
        voices->side[voice][1] = (UInt16)(right < 0 ? 0 : right > 4096 ? 4096 : right);
    }
}

static __inline void mixerMeterVoice(MixerVoices* voices, int voice, Int64 sample)
{
    voices->sum[voice]   += sample;
    voices->sumSq[voice] += (UInt64)(sample * sample);
    if (voices->capture && voices->captured[voice] < MIXER_CAPTURE) {
        voices->capture[voice * MIXER_CAPTURE + voices->captured[voice]++] = (Int32)sample;
    }
}

/* A float voice sample with its gain while active, metered times amp while metering. */
static __inline float mixerVoiceSampleF(MixerVoices* voices, int voice, float v,
                                        int active, int metered, float amp)
{
    if (active) {
        v *= voices->gainF[voice];
    }
    if (metered) {
        mixerMeterVoice(voices, voice, (Int64)(v * amp));
    }
    return v;
}

/* Chip, right after registering: borrow a voice table, live and with the
** given scale; a chip with several engines may change both later. Returns
** NULL when none is left; then the chip runs as before. */
MixerVoices* mixerAttachVoices(Mixer* mixer, Int32 handle, Int32 count,
                               const char* const* names, float scale);

/* What part of a chip a voice belongs to, for a UI that groups them. */
enum {
    MIXER_VOICE_TONE,
    MIXER_VOICE_WAVETABLE,
    MIXER_VOICE_FM,
    MIXER_VOICE_RHYTHM,
    MIXER_VOICE_WAVE,
    MIXER_VOICE_ADPCM
};

/* Chip, after mixerAttachVoices: one MIXER_VOICE_* per voice, kept by
** reference like the names. */
void mixerSetVoiceGroups(Mixer* mixer, Int32 handle, const UInt8* groups);

typedef struct {
    char  name[16];
    Int32 live;     /* 0: the chip's current engine has no per-voice output */
    Int32 idle;     /* 1: unused in the chip's current mode */
    Int32 group;    /* MIXER_VOICE_*, -1 when the chip gave none */
    Int32 silenced; /* 1: a mute, a solo elsewhere or a volume of 0 silences it */
    float reach;    /* amplitude gain of its pan in the chip and of the mixer's pan of the chip, for the frame playing now;
                    ** 1 at unity and the centre */
    float scale;    /* its samples to the chip's output units */
} MixerVoiceInfo;

/* UI thread: the voice names of the chip with that handle; returns the
** count, 0 for a chip without voices. */
int  mixerGetVoices(Mixer* mixer, Int32 handle, MixerVoiceInfo* out, int max);
/* UI thread: like mixerSetInstance for one voice. A soloed voice also
** lets its own chip play while other chips are silenced. */
int  mixerSetVoice(Mixer* mixer, Int32 type, Int32 slot, Int32 sslot, Int32 index,
                   Int32 voice, Int32 volume, Int32 mute, Int32 solo);
Int32 mixerMeterGetVoicePercent(Mixer* mixer, Int32 handle, Int32 voice);
/* UI thread: what mixerSetInstance and mixerSetVoice stored for that
** instance, 100 and off when nothing is; voice < 0 reads the chip itself. */
void mixerGetInstanceSetting(Mixer* mixer, Int32 type, Int32 slot, Int32 sslot, Int32 index,
                             Int32 voice, Int32* volume, Int32* mute, Int32* solo);
/* UI thread: types the Sound Mixer shows as partly muted - a type with a muted
** chip or voice, and while any solo is on, every type except one that is
** present and whose chips are all wholly soloed. */
UInt32 mixerGetPartlyMutedTypes(Mixer* mixer);

void mixerSetBoardFrequency(int CPUFrequency);
/* Hold the mixer at CPUFrequency whatever the board is set to, for a render and for a
** live recording, the render's first; 0 lets go. */
void mixerSetBoardFrequencyFixed(int CPUFrequency);
void mixerSetRecordFrequency(int CPUFrequency);
/* The clock the mixer counts samples by; 3579545 at normal speed. */
int  mixerGetBoardFrequency(void);

#endif

