/*****************************************************************************
**
** Settings that the page and the themes change by name.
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
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <emscripten.h>
#include "MsxTypes.h"
#include "AudioMixer.h"
#include "Board.h"
#include "Emulator.h"
#include "PrinterIO.h"
#include "Properties.h"
#include "Switches.h"
#include "VDP.h"
#include "Y8950.h"
#include "YM2413.h"
#include "Web.h"

static Properties* p(void) { return propGetGlobalProperties(); }

static void applySpeed(void)          { emulatorSetFrequency(p()->emulation.speed, NULL); }
static void applySpriteLimits(void)   { vdpSetNoSpriteLimits(p()->emulation.noSpriteLimits); }
static void applyVdpCommand(void)     { boardSetVdpCmdSpeed(p()->emulation.vdpCmdSpeed); }
static void applyFdcTiming(void)      { boardSetFdcTimingEnable(p()->emulation.enableFdcTiming); }
static void applyHddBoost(void)       { boardSetHddSdBoostEnable(p()->emulation.enableHddSdBoost); }
static void applyVideoAuto(void)      { boardSetVideoAutodetect(p()->video.detectActiveMonitor); }
static void applyCasBoost(void)       { boardSetCasBoostEnable(p()->emulation.enableCasBoost); }
static void applyFrontSwitch(void)    { switchSetFront(p()->emulation.frontSwitch); }
static void applyPauseSwitch(void)    { switchSetPause(p()->emulation.pauseSwitch); }
static void applyAudioSwitch(void)    { switchSetAudio(p()->emulation.audioSwitch); }
static void applyRensha(void)         { switchSetRensha(p()->joy1.autofire); }
static void applyStereo(void)         { mixerSetStereo(mixerGetGlobalMixer(), p()->sound.stereo); }
static void applyMusicBackend(void)   { ym2413BackendActiveSet(p()->sound.chip.ym2413BackendActive); }
static void applyAudioBackend(void)   { y8950BackendActiveSet(p()->sound.chip.y8950BackendActive); }
static void applyPrinter(void)        { printerIoSetType(p()->ports.Lpt.type == 1 ? PRN_SIMPL : PRN_NONE, ""); }

static void applyOpllFilter(void)
{
    const SoundChip* chip = &p()->sound.chip;
    int lpf, hpf;

    propertiesGetOpllFilterHz(chip->ym2413AnalogFilterMode, chip, &lpf, &hpf);
    ym2413AnalogFilterSet(lpf, hpf);
}

/* Backends of the FM chips. Every enabled backend is computed all the time, so that switching has
** no gap. They are created with the machine, so a change applies from the next start. */
static struct {
    const char* name;
    size_t      at;
    int         heard;      /* PROP_*_BACKEND_* value when it is the active one */
    int         music;
    int         wanted;
} engines[] = {
    { "musicEmu",  offsetof(Properties, sound.chip.ym2413BackendEmu2413Enabled),  PROP_YM2413_BACKEND_EMU2413,   1 },
    { "musicNuked", offsetof(Properties, sound.chip.ym2413BackendNukedEnabled),    PROP_YM2413_BACKEND_NUKED,     1 },
    { "musicBlue", offsetof(Properties, sound.chip.ym2413BackendOpenmsx2Enabled), PROP_YM2413_BACKEND_OPENMSX_2, 1 },
    { "audioEmu",  offsetof(Properties, sound.chip.y8950BackendEmu8950Enabled),   PROP_Y8950_BACKEND_EMU8950,    0 },
    { "audioOpen", offsetof(Properties, sound.chip.y8950BackendOpenmsxEnabled),   PROP_Y8950_BACKEND_OPENMSX,    0 },
    { "audioBlue", offsetof(Properties, sound.chip.y8950BackendFmoplEnabled),     PROP_Y8950_BACKEND_FMOPL,      0 },
};
#define ENGINES (int)(sizeof(engines) / sizeof(engines[0]))

static int* engineOn(int i) { return (int*)((char*)p() + engines[i].at); }

/* apply is NULL for a setting that is used at the next start or by the page. */
#define AT(member) offsetof(Properties, member)
static const struct {
    const char* name;
    int         at;
    int         low, high;
    void        (*apply)(void);
} values[] = {
    { "speed",       AT(emulation.speed),                 0, 100, applySpeed },
    { "vdpSync",     AT(emulation.vdpSyncMode),           0, 2 },
    { "noLimits",    AT(emulation.noSpriteLimits),        0, 1, applySpriteLimits },
    { "vdpCommand",  AT(emulation.vdpCmdSpeed),           0, 100, applyVdpCommand },
    { "fdcTiming",   AT(emulation.enableFdcTiming),       0, 1, applyFdcTiming },
    { "hddBoost",    AT(emulation.enableHddSdBoost),      0, 1, applyHddBoost },
    { "casBoost",    AT(emulation.enableCasBoost),        0, 1, applyCasBoost },
    { "reverse",     AT(emulation.reverseEnable),         0, 1 },
    { "videoAuto",   AT(video.detectActiveMonitor),       0, 1, applyVideoAuto },
    { "front",       AT(emulation.frontSwitch),           0, 1, applyFrontSwitch },
    { "pauseSwitch", AT(emulation.pauseSwitch),           0, 1, applyPauseSwitch },
    { "audioSwitch", AT(emulation.audioSwitch),           0, 1, applyAudioSwitch },
    { "quirk",       AT(keyboard.enableKeyboardQuirk),    0, 1 },
    { "rensha",      AT(joy1.autofire),                   0, 10, applyRensha },
    { "monitor",     AT(video.monitorColor),              0, P_VIDEO_MONCOUNT - 1 },
    { "filter",      AT(video.monitorType),               0, P_VIDEO_PALNCOMP },
    { "gamma",       AT(video.gamma),                     0, 200 },
    { "brightness",  AT(video.brightness),                0, 200 },
    { "contrast",    AT(video.contrast),                  0, 200 },
    { "saturation",  AT(video.saturation),                0, 200 },
    { "deinterlace", AT(video.deInterlace),               0, 1 },
    { "blend",       AT(video.blendFrames),               0, 1 },
    { "scanlines",   AT(video.scanlinesEnable),           0, 1 },
    { "scanDepth",   AT(video.scanlinesPct),              0, 100 },
    { "scanAuto",    AT(video.scanlinesBrightAuto),       0, 1 },
    { "scanBright",  AT(video.scanlinesBrightPct),        100, 200 },
    { "scanShape",   AT(video.scanlinesShapePct),         0, 100 },
    { "ghost",       AT(video.colorSaturationEnable),     0, 1 },
    { "ghostWidth",  AT(video.colorSaturationWidth),      0, 4 },
    { "scaling",     AT(video.d3d.scalingFilter),         0, P_D3D_SCALE_BILINEAR },
    { "aspect",      AT(video.d3d.aspectRatioType),       0, P_D3D_AR_1 },
    { "crop",        AT(video.d3d.cropType),              0, P_D3D_CROP_SIZE_CUSTOM },
    { "cropLeft",    AT(video.d3d.cropLeft),              0, 100 },
    { "cropRight",   AT(video.d3d.cropRight),             0, 100 },
    { "cropTop",     AT(video.d3d.cropTop),               0, 100 },
    { "cropBottom",  AT(video.d3d.cropBottom),            0, 100 },
    { "border",      AT(video.d3d.extendBorderColor),     0, 1 },
    { "stereo",      AT(sound.stereo),                    0, 1, applyStereo },
    { "useMusic",    AT(sound.chip.enableYM2413),         0, 1 },
    { "useAudio",    AT(sound.chip.enableY8950),          0, 1 },
    { "useMoon",     AT(sound.chip.enableMoonsound),      0, 1 },
    { "music",       AT(sound.chip.ym2413BackendActive),  PROP_YM2413_BACKEND_OPENMSX_2, PROP_YM2413_BACKEND_NUKED, applyMusicBackend },
    { "audio",       AT(sound.chip.y8950BackendActive),   0, PROP_Y8950_BACKEND_COUNT - 1, applyAudioBackend },
    { "opllFilter",  AT(sound.chip.ym2413AnalogFilterMode),  0, PROP_OPLL_FILTER_CUSTOM, applyOpllFilter },
    { "opllLow",     AT(sound.chip.ym2413AnalogFilterLpfHz), 1000, 20000, applyOpllFilter },
    { "printer",     AT(ports.Lpt.type),                  0, 1, applyPrinter },
};
#define COUNT (int)(sizeof(values) / sizeof(values[0]))

static int* valuePointer(int i) { return (int*)((char*)p() + values[i].at); }

/* Returns the index of the setting in values, or -1 when nothing has to be applied. */
static int setValue(const char* name, int value)
{
    int type;
    int i;

    for (i = 0; i < COUNT; i++) {
        if (strcmp(name, values[i].name) == 0) {
            *valuePointer(i) = value < values[i].low ? values[i].low : value > values[i].high ? values[i].high : value;
            return i;
        }
    }
    for (i = 0; i < ENGINES; i++) {
        if (strcmp(name, engines[i].name) == 0) {
            engines[i].wanted = value != 0;
            return -1;
        }
    }
    if (sscanf(name, "volume%d", &type) == 1 && type >= 0 && type < MIXER_CHANNEL_TYPE_COUNT) {
        p()->sound.mixerChannel[type].volume = value < 0 ? 0 : value > 100 ? 100 : value;
    }
    return -1;
}

/* Returns all settings as "name=value" separated by spaces. */
EMSCRIPTEN_KEEPALIVE const char* webValues(void)
{
    static char text[4096];
    int length = 0;
    int i;

    if (p() == NULL) {
        return "";
    }
    for (i = 0; i < COUNT; i++) {
        length += snprintf(text + length, 40, "%s=%d ", values[i].name, *valuePointer(i));
    }
    /* name is the requested state, and nameOn is the state this machine was built with. */
    for (i = 0; i < ENGINES; i++) {
        length += snprintf(text + length, 40, "%s=%d %sOn=%d ", engines[i].name, engines[i].wanted, engines[i].name, *engineOn(i));
    }
    for (i = 0; i < MIXER_CHANNEL_TYPE_COUNT; i++) {
        length += snprintf(text + length, 40, "volume%d=%d ", i, p()->sound.mixerChannel[i].volume);
    }
    return text;
}

EMSCRIPTEN_KEEPALIVE void webSetValue(const char* name, int value)
{
    int i = setValue(name, value);

    if (i >= 0 && values[i].apply != NULL) {
        values[i].apply();
    }
}

void webValuesLoad(const char* text)
{
    char name[32];
    int value;
    int used;
    int i;

    while (sscanf(text, " %31[^= ]=%d%n", name, &value, &used) == 2) {
        setValue(name, value);
        text += used;
    }
    for (i = 0; i < ENGINES; i++) {
        const SoundChip* chip = &p()->sound.chip;
        if (engines[i].heard == (engines[i].music ? chip->ym2413BackendActive : chip->y8950BackendActive)) {
            engines[i].wanted = 1;
        }
        *engineOn(i) = engines[i].wanted;
    }
}

void webValuesApply(void)
{
    int i;

    for (i = 0; i < COUNT; i++) {
        if (values[i].apply != NULL) values[i].apply();
    }
}
