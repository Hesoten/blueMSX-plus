/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Theme/ThemeTriggers.c,v $
**
** $Revision: 1.53 $
**
** $Date: 2008-05-06 12:52:10 $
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
#include "ThemeTriggers.h"
#include "MsxTypes.h"
#include <stdlib.h>
#include <string.h>

#include "Properties.h"
#include "Emulator.h"
#include "Board.h"
#include "Led.h"
#include "Casette.h"
#include "AudioMixer.h"
#include "FileHistory.h"
#include "build_number.h"
#include "version.h"
#include "ArchNotifications.h"
#include "ArchInput.h"
#include "ArchTimer.h"
#include "VideoManager.h"
#include "V9990.h"
#include "romMapperV9968Cart.h"
#include "InputEvent.h"
#include "JoystickPort.h"
#include "Language.h"


#define IS_UTF8_CHAR_START(c) (((unsigned char)(c) & 0xc0) != 0x80)

static void createAboutInfo(char* buffer, int length, unsigned int clk)
{
    static char text[4096];
    static int  len = 0;
    static EmuLanguageType langType = EMU_LANG_UNKNOWN;
    const char* from;

    if (langType != langGetLanguage()) {
        langType = langGetLanguage();
        len = 0;
    }

    if (len == 0) {
        sprintf(text, 
                "                                 "
                "%s"
                "Tim Brugman,  "
                "Oleg Malyshev,  "
                "Manuel Soler,  "
                "Alexandre Souza,  "
                "Luciano Sturaro,  "
                "Sjoerd de Vries,  "
                "Johan van Leur,  "
                "Albert Beevendorp,  "
                "Rudolf Lechleitner,  "
                "Hiro,  "
                "BouKiCHi,  "
                "Vincent van Dam,  "
                "NYYRIKKI,  "
                "SaebaRYO,  "
                "Tobias Keizer,  "
                "Sandy Pleyte,  "
                "Marco Casali,  "
                "Takayoshi Sasano,  "
                "UC_ARS,  "
                "nhlay,  "
                "Rob Hiep,  "
                "Fabio Albergaria Dias,  "
                "SLotman,  "
                "Marcelo Tini,  "
                "Tanni,  "
                "Eduardo Mello,  "
                "Jon Cortázar Abraido,  "
                "Hondarer,  "
                "Wouter Vermaelen,  "
                "Manuel Bilderbeek,  "
                "Maarten ter Huurne,  "
                "Patrick van Arkel,  "
                "Martijn van Tienen,  "
                "Laurent Halter,  "
                "Glafouk,  "
                "Ulver,  "
                "Nicolas Beyaert,  "
                "Víctor Fernández Sánchez,  "
                "William Ouwehand,  "
                "Jacek Bogucki (Gucek),  "
                "Miikka \"MP83\" Poikela,  "
                "Jussi Pitkänen,  "
                "Atarulum,  "
                "MkII,  "
                "Kobayashi Michiko,  "
                "Davide Platania a.k.a. Kruznak,  "
                "Shimanuki Koshi,  "
                "Roger Filipe,  "
                "Amer Dugmag,  "
                "......          ......"
                "%s"
                "                                     ",
                langAboutScrollThanksTo(),
                langAboutScrollAndYou());

        /* The scroller moves by characters; some characters take more than one byte. */
        for (len = 0, from = text; *from != 0; from++) {
            len += IS_UTF8_CHAR_START(*from);
        }
    }

    {
#define SHOW_VERSION_TIME 100
        int pos = clk % (len + SHOW_VERSION_TIME - length);
        if (pos < SHOW_VERSION_TIME) {
            sprintf(buffer, "version %s  build %d", BLUE_MSX_VERSION, BUILD_NUMBER);
            buffer[length] = 0;
        }
        else {
            int bytes = 0;
            int chars;

            from = text;
            for (chars = pos - SHOW_VERSION_TIME; chars > 0 && *from != 0; chars--) {
                do from++; while (!IS_UTF8_CHAR_START(*from));
            }
            for (chars = 0; chars < length && from[bytes] != 0; chars++) {
                do bytes++; while (!IS_UTF8_CHAR_START(from[bytes]));
            }
            memcpy(buffer, from, bytes);
            buffer[bytes] = 0;
        }
    }
}



int themeTriggerEmuStopped() {
    return emulatorGetState() == EMU_STOPPED;
}

int themeTriggerEmuPaused() {
    return emulatorGetState() != EMU_RUNNING && emulatorGetState() != EMU_STOPPED;
}

int themeTriggerEmuRunning() {
    return emulatorGetState() == EMU_RUNNING;
}

int themeTriggerFdcTiming() {
    return boardGetFdcTimingEnable();
}

int themeTriggerNoSpriteLimits() {
    return boardGetNoSpriteLimits();
}

int themeTriggerLedDiskA() {
    return ledGetFdd1(); 
}

int themeTriggerLedDiskB() {
    return ledGetFdd2();
}

int themeTriggerLedCas() {
    return ledGetCas();
}

int themeTriggerLedHd() {
    return ledGetHd();
}

int themeTriggerLedAudioSwitch() {
    return propGetGlobalProperties()->emulation.audioSwitch ? 1 : 0;
}

int themeTriggerLedFrontSwitch() {
    return propGetGlobalProperties()->emulation.frontSwitch ? 1 : 0;
}

int themeTriggerLedPauseSwitch() {
    return propGetGlobalProperties()->emulation.pauseSwitch ? 1 : 0;
}

int themeTriggerLedCaps() {
    return ledGetCapslock();
}

int themeTriggerLedKana() {
    return ledGetKana();
}

int themeTriggerLedTurboR() {
    return ledGetTurboR();
}

int themeTriggerLedPause() {
    return ledGetPause();
}

int themeTriggerLedRecord() {
    return mixerIsLogging(mixerGetGlobalMixer()) ? 1 : 0;
}

int themeTriggerLedRensha() {
    return ledGetRensha();
}

int themeTriggerAudioStereo() {
    return propGetGlobalProperties()->sound.stereo ? 1 : 0;
}

int themeTriggerAudioMaster() {
    return propGetGlobalProperties()->sound.masterEnable ? 1 : 0;
}

int themeTriggerAudioKbd(){
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_KEYBOARD].enable ? 1 : 0;
}

int themeTriggerAudioMoonsound() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_MOONSOUND].enable ? 1 : 0;
}

int themeTriggerAudioYamahaSfg() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_YAMAHA_SFG].enable ? 1 : 0;
}

int themeTriggerAudioMsxAudio() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_MSXAUDIO].enable ? 1 : 0;
}

int themeTriggerAudioMsxMusic() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_MSXMUSIC].enable ? 1 : 0;
}

int themeTriggerAudioPsg() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_PSG].enable ? 1 : 0;
}

int themeTriggerAudioScc() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_SCC].enable ? 1 : 0;          
}

int themeTriggerAudioPcm() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_PCM].enable ? 1 : 0;
}

int themeTriggerAudioIo() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_IO].enable ? 1 : 0;
}

int themeTriggerAudioMidi() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_MIDI].enable ? 1 : 0;
}

int themeTriggerAudioCassette() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_CASSETTE].enable ? 1 : 0;
}

int themeTriggerAudioPartlyMuted(ThemeTrigger trigger) {
    Mixer* mixer = mixerGetGlobalMixer();
    int type;

    if ((trigger & THEME_TRIGGER_NOT) || mixer == NULL) {
        return 0;
    }
    switch (trigger & THEME_TRIGGER_MASK) {
    case THEME_TRIGGER_IMG_KBD:      type = MIXER_CHANNEL_KEYBOARD;   break;
    case THEME_TRIGGER_IMG_MOON:     type = MIXER_CHANNEL_MOONSOUND;  break;
    case THEME_TRIGGER_IMG_SFG:      type = MIXER_CHANNEL_YAMAHA_SFG; break;
    case THEME_TRIGGER_IMG_MSXA:     type = MIXER_CHANNEL_MSXAUDIO;   break;
    case THEME_TRIGGER_IMG_MSXM:     type = MIXER_CHANNEL_MSXMUSIC;   break;
    case THEME_TRIGGER_IMG_PSG:      type = MIXER_CHANNEL_PSG;        break;
    case THEME_TRIGGER_IMG_SCC:      type = MIXER_CHANNEL_SCC;        break;
    case THEME_TRIGGER_IMG_PCM:      type = MIXER_CHANNEL_PCM;        break;
    case THEME_TRIGGER_IMG_IO:       type = MIXER_CHANNEL_IO;         break;
    case THEME_TRIGGER_IMG_MIDI:     type = MIXER_CHANNEL_MIDI;       break;
    case THEME_TRIGGER_IMG_CASSETTE: type = MIXER_CHANNEL_CASSETTE;   break;
    default:
        return 0;
    }
    return propGetGlobalProperties()->sound.mixerChannel[type].enable &&
           ((mixerGetPartlyMutedTypes(mixer) >> type) & 1);
}

int themeTriggerVolKbdLeft() {
    return mixerMeterGetTypePercent(mixerGetGlobalMixer(), MIXER_CHANNEL_KEYBOARD, MIXER_CHANNEL_LEFT);
}

int themeTriggerVolKbdRight() {
    return mixerMeterGetTypePercent(mixerGetGlobalMixer(), MIXER_CHANNEL_KEYBOARD, MIXER_CHANNEL_RIGHT);
}

int themeTriggerVolMoonsoundLeft() {
    return mixerMeterGetTypePercent(mixerGetGlobalMixer(), MIXER_CHANNEL_MOONSOUND, MIXER_CHANNEL_LEFT);
}

int themeTriggerVolMoonsoundRight() {
    return mixerMeterGetTypePercent(mixerGetGlobalMixer(), MIXER_CHANNEL_MOONSOUND, MIXER_CHANNEL_RIGHT);
}

int themeTriggerVolYamahaSfgLeft() {
    return mixerMeterGetTypePercent(mixerGetGlobalMixer(), MIXER_CHANNEL_YAMAHA_SFG, MIXER_CHANNEL_LEFT);
}

int themeTriggerVolYamahaSfgRight() {
    return mixerMeterGetTypePercent(mixerGetGlobalMixer(), MIXER_CHANNEL_YAMAHA_SFG, MIXER_CHANNEL_RIGHT);
}

int themeTriggerVolMsxAudioLeft() {
    return mixerMeterGetTypePercent(mixerGetGlobalMixer(), MIXER_CHANNEL_MSXAUDIO, MIXER_CHANNEL_LEFT);
}

int themeTriggerVolMsxAudioRight() {
    return mixerMeterGetTypePercent(mixerGetGlobalMixer(), MIXER_CHANNEL_MSXAUDIO, MIXER_CHANNEL_RIGHT);
}

int themeTriggerVolMsxMusicLeft() {
    return mixerMeterGetTypePercent(mixerGetGlobalMixer(), MIXER_CHANNEL_MSXMUSIC, MIXER_CHANNEL_LEFT);
}

int themeTriggerVolMsxMusicRight() {
    return mixerMeterGetTypePercent(mixerGetGlobalMixer(), MIXER_CHANNEL_MSXMUSIC, MIXER_CHANNEL_RIGHT);
}

int themeTriggerVolPsgLeft() {
    return mixerMeterGetTypePercent(mixerGetGlobalMixer(), MIXER_CHANNEL_PSG, MIXER_CHANNEL_LEFT);
}

int themeTriggerVolPsgRight() {
    return mixerMeterGetTypePercent(mixerGetGlobalMixer(), MIXER_CHANNEL_PSG, MIXER_CHANNEL_RIGHT);
}

int themeTriggerVolSccLeft() {
    return mixerMeterGetTypePercent(mixerGetGlobalMixer(), MIXER_CHANNEL_SCC, MIXER_CHANNEL_LEFT);
}

int themeTriggerVolSccRight() {
    return mixerMeterGetTypePercent(mixerGetGlobalMixer(), MIXER_CHANNEL_SCC, MIXER_CHANNEL_RIGHT);
}

int themeTriggerVolPcmLeft() {
    return mixerMeterGetTypePercent(mixerGetGlobalMixer(), MIXER_CHANNEL_PCM, MIXER_CHANNEL_LEFT);
}

int themeTriggerVolPcmRight() {
    return mixerMeterGetTypePercent(mixerGetGlobalMixer(), MIXER_CHANNEL_PCM, MIXER_CHANNEL_RIGHT);
}

int themeTriggerVolIoLeft() {
    return mixerMeterGetTypePercent(mixerGetGlobalMixer(), MIXER_CHANNEL_IO, MIXER_CHANNEL_LEFT);
}

int themeTriggerVolIoRight() {
    return mixerMeterGetTypePercent(mixerGetGlobalMixer(), MIXER_CHANNEL_IO, MIXER_CHANNEL_RIGHT);
}

int themeTriggerVolMidiLeft() {
    return mixerMeterGetTypePercent(mixerGetGlobalMixer(), MIXER_CHANNEL_MIDI, MIXER_CHANNEL_LEFT);
}

int themeTriggerVolMidiRight() {
    return mixerMeterGetTypePercent(mixerGetGlobalMixer(), MIXER_CHANNEL_MIDI, MIXER_CHANNEL_RIGHT);
}

int themeTriggerVolCassetteLeft() {
    return mixerMeterGetTypePercent(mixerGetGlobalMixer(), MIXER_CHANNEL_CASSETTE, MIXER_CHANNEL_LEFT);
}

int themeTriggerVolCassetteRight() {
    return mixerMeterGetTypePercent(mixerGetGlobalMixer(), MIXER_CHANNEL_CASSETTE, MIXER_CHANNEL_RIGHT);
}

int themeTriggerVolMasterLeft() {
    return mixerMeterGetMasterPercent(mixerGetGlobalMixer(), MIXER_CHANNEL_LEFT);
}

int themeTriggerVolMasterRight() {
    return mixerMeterGetMasterPercent(mixerGetGlobalMixer(), MIXER_CHANNEL_RIGHT);
}

int themeTriggerLevelMaster() {
    return propGetGlobalProperties()->sound.masterVolume;
}

int themeTriggerLevelPsg() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_PSG].volume;
}

int themeTriggerLevelPcm() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_PCM].volume;
}

int themeTriggerLevelIo() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_IO].volume;
}

int themeTriggerLevelScc() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_SCC].volume;
}

int themeTriggerLevelKeyboard() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_KEYBOARD].volume;
}

int themeTriggerLevelMsxMusic() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_MSXMUSIC].volume;
}

int themeTriggerLevelMsxAudio() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_MSXAUDIO].volume;
}

int themeTriggerLevelMoonsound() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_MOONSOUND].volume;
}

int themeTriggerLevelYamahaSfg() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_YAMAHA_SFG].volume;
}

int themeTriggerLevelMidi() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_MIDI].volume;
}

int themeTriggerLevelCassette() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_CASSETTE].volume;
}

int themeTriggerPanPsg() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_PSG].pan;
}

int themeTriggerPanPcm() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_PCM].pan;
}

int themeTriggerPanIo() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_IO].pan;
}

int themeTriggerPanScc() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_SCC].pan;
}

int themeTriggerPanKeyboard() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_KEYBOARD].pan;
}

int themeTriggerPanMsxMusic() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_MSXMUSIC].pan;
}

int themeTriggerPanMsxAudio() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_MSXAUDIO].pan;
}

int themeTriggerPanMoonsound() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_MOONSOUND].pan;
}

int themeTriggerPanYamahaSfg() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_YAMAHA_SFG].pan;
}

int themeTriggerPanMidi() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_MIDI].pan;
}

int themeTriggerPanCassette() {
    return propGetGlobalProperties()->sound.mixerChannel[MIXER_CHANNEL_CASSETTE].pan;
}

int themeTriggerLevelRensha() {
    return propGetGlobalProperties()->joy1.autofire * 100 / (11 - 1);
}

int themeTriggerLevelEmuSpeed() {
    return propGetGlobalProperties()->emulation.speed;
}

/* Monitor colour / palette emulation names, in the property page's order. */
static char* videoMonColorName(int monitorColor) {
    switch (monitorColor) {
    case P_VIDEO_COLOR: return langEnumVideoMonColor();
    case P_VIDEO_BW:    return langEnumVideoMonGrey();
    case P_VIDEO_GREEN: return langEnumVideoMonGreen();
    case P_VIDEO_AMBER: return langEnumVideoMonAmber();
    }
    return "";
}

static char* videoMonTypeName(int monitorType) {
    switch (monitorType) {
    case P_VIDEO_PALNONE:    return langEnumVideoEmuNone();
    case P_VIDEO_PALMON:     return langEnumVideoEmuMonitor();
    case P_VIDEO_PALYC:      return langEnumVideoEmuYc();
    case P_VIDEO_PALNYC:     return langEnumVideoEmuYcBlur();
    case P_VIDEO_PALCOMP:    return langEnumVideoEmuComp();
    case P_VIDEO_PALNCOMP:   return langEnumVideoEmuCompBlur();
    case P_VIDEO_PALSCALE2X: return langEnumVideoEmuScale2x();
    case P_VIDEO_PALHQ2X:    return langEnumVideoEmuHq2x();
    }
    return "";
}

char* themeTriggerSliderValueText(int trigger) {
    static char buffer[64];
    Properties* p = propGetGlobalProperties();
    int level;

    switch (trigger & THEME_TRIGGER_MASK) {
    case THEME_TRIGGER_EMUSPEED:
        {
            /* Same wording as the property page's strEmuSpeed. */
            int freq = emulatorLogFrequencyToHz(p->emulation.speed);
            sprintf(buffer, "%d.%03dMHz (%d%%)", freq / 1000000,
                    (freq / 1000) % 1000, freq * 10 / 357954);
        }
        return buffer;

    case THEME_TRIGGER_RENSHA:           sprintf(buffer, "%d", p->joy1.autofire); return buffer;
    case THEME_TRIGGER_VIDEO_COLORMODE:  return videoMonColorName(p->video.monitorColor);
    case THEME_TRIGGER_VIDEO_FILTER:     return videoMonTypeName(p->video.monitorType);
    case THEME_TRIGGER_VIDEO_SCANLINES:
        /* Unlike the panel text, show the value while switched off too. */
        sprintf(buffer, "%d%%", 100 - p->video.scanlinesPct);
        return buffer;
    case THEME_TRIGGER_VIDEO_GAMMA:      return themeTriggerVideoGammaText();
    case THEME_TRIGGER_VIDEO_BRIGHTNESS: return themeTriggerVideoBrightnessText();
    case THEME_TRIGGER_VIDEO_CONTRAST:   return themeTriggerVideoContrastText();
    case THEME_TRIGGER_VIDEO_SATURATION: return themeTriggerVideoSaturationText();

    case THEME_TRIGGER_VIDEO_RFMODULATION:
        /* Half steps, matching the property page's ghosting width. */
        sprintf(buffer, "%d.%d", p->video.colorSaturationWidth / 2,
                5 * (p->video.colorSaturationWidth & 1));
        return buffer;

    case THEME_TRIGGER_LEVEL_MASTER:    level = themeTriggerLevelMaster();    break;
    case THEME_TRIGGER_LEVEL_PSG:       level = themeTriggerLevelPsg();       break;
    case THEME_TRIGGER_LEVEL_PCM:       level = themeTriggerLevelPcm();       break;
    case THEME_TRIGGER_LEVEL_IO:        level = themeTriggerLevelIo();        break;
    case THEME_TRIGGER_LEVEL_SCC:       level = themeTriggerLevelScc();       break;
    case THEME_TRIGGER_LEVEL_KEYBOARD:  level = themeTriggerLevelKeyboard();  break;
    case THEME_TRIGGER_LEVEL_MSXMUSIC:  level = themeTriggerLevelMsxMusic();  break;
    case THEME_TRIGGER_LEVEL_MSXAUDIO:  level = themeTriggerLevelMsxAudio();  break;
    case THEME_TRIGGER_LEVEL_MOONSOUND: level = themeTriggerLevelMoonsound(); break;
    case THEME_TRIGGER_LEVEL_SFG:       level = themeTriggerLevelYamahaSfg(); break;
    case THEME_TRIGGER_LEVEL_MIDI:      level = themeTriggerLevelMidi();      break;
    case THEME_TRIGGER_LEVEL_CASSETTE:  level = themeTriggerLevelCassette();  break;

    /* Pan is a 0..100 position (50 = centre) with no unit elsewhere in
       the UI, so it stays bare rather than being labelled a percentage. */
    case THEME_TRIGGER_PAN_PSG:       sprintf(buffer, "%d", themeTriggerPanPsg());       return buffer;
    case THEME_TRIGGER_PAN_PCM:       sprintf(buffer, "%d", themeTriggerPanPcm());       return buffer;
    case THEME_TRIGGER_PAN_IO:        sprintf(buffer, "%d", themeTriggerPanIo());        return buffer;
    case THEME_TRIGGER_PAN_SCC:       sprintf(buffer, "%d", themeTriggerPanScc());       return buffer;
    case THEME_TRIGGER_PAN_KEYBOARD:  sprintf(buffer, "%d", themeTriggerPanKeyboard());  return buffer;
    case THEME_TRIGGER_PAN_MSXMUSIC:  sprintf(buffer, "%d", themeTriggerPanMsxMusic());  return buffer;
    case THEME_TRIGGER_PAN_MSXAUDIO:  sprintf(buffer, "%d", themeTriggerPanMsxAudio());  return buffer;
    case THEME_TRIGGER_PAN_MOONSOUND: sprintf(buffer, "%d", themeTriggerPanMoonsound()); return buffer;
    case THEME_TRIGGER_PAN_SFG:       sprintf(buffer, "%d", themeTriggerPanYamahaSfg()); return buffer;
    case THEME_TRIGGER_PAN_MIDI:      sprintf(buffer, "%d", themeTriggerPanMidi());      return buffer;
    case THEME_TRIGGER_PAN_CASSETTE:  sprintf(buffer, "%d", themeTriggerPanCassette()); return buffer;

    default:
        /* No dedicated unit: show nothing rather than a wrong number. */
        return "";
    }

    sprintf(buffer, "%d%%", level);   /* volume levels are real percentages */
    return buffer;
}

int themeTriggerMachineMoonsound() {
    return mixerIsChannelTypeActive(mixerGetGlobalMixer(), MIXER_CHANNEL_MOONSOUND, 0);
}

int themeTriggerMachineYamahaCfg() {
    return mixerIsChannelTypeActive(mixerGetGlobalMixer(), MIXER_CHANNEL_YAMAHA_SFG, 0);
}

int themeTriggerMachineMsxAudio() {
    return mixerIsChannelTypeActive(mixerGetGlobalMixer(), MIXER_CHANNEL_MSXAUDIO, 0);
}

int themeTriggerMachineMsxMusic() {
    return mixerIsChannelTypeActive(mixerGetGlobalMixer(), MIXER_CHANNEL_MSXMUSIC, 0);
}

int themeTriggerMachineScc() {
    return mixerIsChannelTypeActive(mixerGetGlobalMixer(), MIXER_CHANNEL_SCC, 0);
}

int themeTriggerMachineRom() {
    return boardUseRom();
}

int themeTriggerMachineMegaRom() {
    return boardUseMegaRom();
}

int themeTriggerMachineMegaRam() {
    return boardUseMegaRam();
}

int themeTriggerMachineFmPac() {
    return boardUseFmPac();
}

int themeTriggerConfDiskRI() {
    return propGetGlobalProperties()->diskdrive.autostartA;
}

int themeTriggerConfCartRI() {
    return propGetGlobalProperties()->cartridge.autoReset;
}

int themeTriggerConfCasRO() {
    return propGetGlobalProperties()->cassette.readOnly;
}

int themeTriggerKeyboardEnabled() {
    return joystickPortKeyboardEnabled();
}

int themeTriggerJoyPort1Enabled() {
    return joystickPortGetType(0) != JOYSTICK_PORT_NONE ? 1 : 0;
}

int themeTriggerJoyPort1IsNone() {
    return joystickPortGetType(0) == JOYSTICK_PORT_NONE ? 1 : 0;
}

int themeTriggerJoyPort1IsJoystick() {
    return joystickPortGetType(0) == JOYSTICK_PORT_JOYSTICK ? 1 : 0;
}

int themeTriggerJoyPort1IsMouse() {
    return joystickPortGetType(0) == JOYSTICK_PORT_MOUSE ? 1 : 0;
}

int themeTriggerJoyPort1IsArkanoidPad() {
    return joystickPortGetType(0) == JOYSTICK_PORT_ARKANOID_PAD ? 1 : 0;
}

int themeTriggerJoyPort1IsTetris2Dongle() {
    return joystickPortGetType(0) == JOYSTICK_PORT_TETRIS2DONGLE ? 1 : 0;
}

int themeTriggerJoyPort1IsMagicKeyDongle() {
    return joystickPortGetType(0) == JOYSTICK_PORT_MAGICKEYDONGLE ? 1 : 0;
}

int themeTriggerJoyPort1IsGunstick() {
    return joystickPortGetType(0) == JOYSTICK_PORT_GUNSTICK ? 1 : 0;
}

int themeTriggerJoyPort1IsAsciiLaser() {
    return joystickPortGetType(0) == JOYSTICK_PORT_ASCIILASER ? 1 : 0;
}

int themeTriggerJoyPort1IsColecoJoystick() {
    return joystickPortGetType(0) == JOYSTICK_PORT_COLECOJOYSTICK ? 1 : 0;
}

int themeTriggerJoyPort1IsSuperAction() {
    return joystickPortGetType(0) == JOYSTICK_PORT_SUPERACTION ? 1 : 0;
}

int themeTriggerJoyPort1IsSteeringWheel() {
    return joystickPortGetType(0) == JOYSTICK_PORT_STEERINGWHEEL ? 1 : 0;
}

int themeTriggerJoyPort2Enabled() {
    return joystickPortGetType(1) != JOYSTICK_PORT_NONE ? 1 : 0;
}

int themeTriggerJoyPort2IsNone() {
    return joystickPortGetType(1) == JOYSTICK_PORT_NONE ? 1 : 0;
}

int themeTriggerJoyPort2IsJoystick() {
    return joystickPortGetType(1) == JOYSTICK_PORT_JOYSTICK ? 1 : 0;
}

int themeTriggerJoyPort2IsMouse() {
    return joystickPortGetType(1) == JOYSTICK_PORT_MOUSE ? 1 : 0;
}

int themeTriggerJoyPort2IsArkanoidPad() {
    return joystickPortGetType(1) == JOYSTICK_PORT_ARKANOID_PAD ? 1 : 0;
}

int themeTriggerJoyPort2IsTetris2Dongle() {
    return joystickPortGetType(1) == JOYSTICK_PORT_TETRIS2DONGLE ? 1 : 0;
}

int themeTriggerJoyPort2IsMagicKeyDongle() {
    return joystickPortGetType(1) == JOYSTICK_PORT_MAGICKEYDONGLE ? 1 : 0;
}

int themeTriggerJoyPort2IsGunstick() {
    return joystickPortGetType(1) == JOYSTICK_PORT_GUNSTICK ? 1 : 0;
}

int themeTriggerJoyPort2IsAsciiLaser() {
    return joystickPortGetType(1) == JOYSTICK_PORT_ASCIILASER ? 1 : 0;
}

int themeTriggerJoyPort2IsColecoJoystick() {
    return joystickPortGetType(1) == JOYSTICK_PORT_COLECOJOYSTICK ? 1 : 0;
}

int themeTriggerJoyPort2IsSuperAction() {
    return joystickPortGetType(1) == JOYSTICK_PORT_SUPERACTION ? 1 : 0;
}

int themeTriggerJoyPort2IsSteeringWheel() {
    return joystickPortGetType(1) == JOYSTICK_PORT_STEERINGWHEEL ? 1 : 0;
}


int themeTriggerVideoScanlinesEn() {
    return propGetGlobalProperties()->video.scanlinesEnable;
}

int themeTriggerVideoHstretchEn() {
    return propGetGlobalProperties()->video.horizontalStretch;
}

int themeTriggerVideoVstretchEn() {
    return propGetGlobalProperties()->video.verticalStretch;
}

int themeTriggerVideoDeinterlaceEn() {
    return propGetGlobalProperties()->video.deInterlace;
}

int themeTriggerVideoBlendFramesEn() {
    return propGetGlobalProperties()->video.blendFrames;
}

int themeTriggerVideoRfModulatorEn() {
    return propGetGlobalProperties()->video.colorSaturationEnable;
}

int themeTriggerVideoCaptureNone() {
    return !boardCaptureIsRecording() && !boardCaptureIsPlaying() ? 1 : 0;
}

int themeTriggerVideoCapturePlay() {
    return boardCaptureIsPlaying() ? 1 : 0;
}

int themeTriggerVideoCaptureRec() {
    return boardCaptureIsRecording() ? 1 : 0;
}

int themeTriggerVideoGamma() {
    int value = propGetGlobalProperties()->video.gamma - 50;
    return value < 0 ? 0 : value > 100 ? 100 : value;
}

int themeTriggerVideoBrightness() {
    int value = propGetGlobalProperties()->video.brightness - 50;
    return value < 0 ? 0 : value > 100 ? 100 : value;
}

int themeTriggerVideoContrast() {
    int value = propGetGlobalProperties()->video.contrast - 50;
    return value < 0 ? 0 : value > 100 ? 100 : value;
}

int themeTriggerVideoSaturation() {
    int value = propGetGlobalProperties()->video.saturation - 50;
    return value < 0 ? 0 : value > 100 ? 100 : value;
}

int themeTriggerVideoScanlines() {
    return 100 - propGetGlobalProperties()->video.scanlinesPct;
}

int themeTriggerVideoRfModulation() {
    return propGetGlobalProperties()->video.colorSaturationWidth * 100 / (5 - 1);
}

int themeTriggerVideoColorMode() {
    return propGetGlobalProperties()->video.monitorColor * 100 / (P_VIDEO_MONCOUNT - 1);
}

int themeTriggerVideoFilter() {
    return propGetGlobalProperties()->video.monitorType * 100 / (P_VIDEO_PALCOUNT - 1);
}

int themeTriggerVideoEnableMon1() {
    return videoManagerGetActive() == 0;
}

int themeTriggerVideoEnableMon2() {
    return videoManagerGetActive() == 1;
}

int themeTriggerVideoEnableMon3() {
    return videoManagerGetActive() == 2;
}

int themeTriggerVideoPresentMon1() {
    return videoManagerGetCount() >= 1;
}

int themeTriggerVideoPresentMon2() {
    return videoManagerGetCount() >= 2;
}

int themeTriggerVideoPresentMon3() {
    return videoManagerGetCount() >= 3;
}

int themeTriggerVideoIsMonitorAmber() {
    return propGetGlobalProperties()->video.monitorColor == P_VIDEO_AMBER;
}

int themeTriggerVideoIsMonitorGreen() {
    return propGetGlobalProperties()->video.monitorColor == P_VIDEO_GREEN;
}

int themeTriggerVideoIsMonitorWhite() {
    return propGetGlobalProperties()->video.monitorColor == P_VIDEO_BW;
}

int themeTriggerVideoIsMonitorColor() {
    return propGetGlobalProperties()->video.monitorColor == P_VIDEO_COLOR;
}

int themeTriggerVideoIsMonitorHq2x() {
    return propGetGlobalProperties()->video.monitorType == P_VIDEO_PALHQ2X;
}

int themeTriggerVideoIsMonitorScale2x() {
    return propGetGlobalProperties()->video.monitorType == P_VIDEO_PALSCALE2X;
}

int themeTriggerVideoIsMonitorCompositeNoise() {
    return propGetGlobalProperties()->video.monitorType == P_VIDEO_PALNCOMP;
}

int themeTriggerVideoIsMonitorComposite() {
    return propGetGlobalProperties()->video.monitorType == P_VIDEO_PALCOMP;
}

int themeTriggerVideoIsMonitorYcNoise() {
    return propGetGlobalProperties()->video.monitorType == P_VIDEO_PALNYC;
}

int themeTriggerVideoIsMonitorYc() {
    return propGetGlobalProperties()->video.monitorType == P_VIDEO_PALYC;
}

int themeTriggerVideoIsMonitorMonitor() {
    return propGetGlobalProperties()->video.monitorType == P_VIDEO_PALMON;
}

int themeTriggerVideoIsMonitorNone() {
    return propGetGlobalProperties()->video.monitorType == P_VIDEO_PALNONE;
}


char* themeTriggerVideoScanlinePctText() {
    static char buffer[16];
    sprintf(buffer, (propGetGlobalProperties()->video.scanlinesEnable ? "%d%%" : ""), 100 - propGetGlobalProperties()->video.scanlinesPct);
    return buffer;
}

char* themeTriggerVideoGammaText() {
    static char buffer[16];
    int value = propGetGlobalProperties()->video.gamma;
    sprintf(buffer, "%d.%.2d", value / 100, value % 100);
    return buffer;
}

char* themeTriggerVideoContrastText() {
    static char buffer[16];
    int value = propGetGlobalProperties()->video.contrast;
    sprintf(buffer, "%d.%.2d", value / 100, value % 100);
    return buffer;
}

char* themeTriggerVideoBrightnessText() {
    static char buffer[16];
    int value = propGetGlobalProperties()->video.brightness;
    sprintf(buffer, "%d.%.2d", value / 100, value % 100);
    return buffer;
}

char* themeTriggerVideoSaturationText() {
    static char buffer[16];
    int value = propGetGlobalProperties()->video.saturation;
    sprintf(buffer, "%d.%.2d", value / 100, value % 100);
    return buffer;
}

char* themeTriggerVideoMonName1Text() {
    return videoManagerGetName(0);
}

char* themeTriggerVideoMonName2Text() {
    return videoManagerGetName(1);
}

char* themeTriggerVideoMonName3Text() {
    return videoManagerGetName(2);
}

/* The V9990 mode while its picture is shown, followed by the VDP's
** screen mode when superimposed; NULL while it is not shown. */
static char* screenModeOfV9990(int shortText) {
    static const char* txtMode[V9990_MODE_NONE] = {
        "P1", "P2", "B0", "B1", "B2", "B3", "B4", "B5", "B6", "B7", "STANDBY"
    };
    static char texts[2][16];
    char* text = texts[shortText];
    int superimposed;
    V9990Mode mode = v9990GetShownMode(&superimposed);
    int screenMode = emulatorGetCurrentScreenMode();

    if (mode < 0 || mode >= V9990_MODE_NONE) {
        return NULL;
    }
    if (mode == V9990_MODE_STANDBY) {
        return shortText ? "STBY" : "STANDBY";
    }
    if (!superimposed) {
        sprintf(text, "%s %s", shortText ? "V9" : "V9990", txtMode[mode]);
    }
    else if (screenMode == 13) {
        sprintf(text, "%s+T80", txtMode[mode]);
    }
    else {
        sprintf(text, "%s+%s%d", txtMode[mode],
                shortText && screenMode >= 10 ? "S" : "SC", screenMode);
    }
    return text;
}

/* The V9968 cartridge's screen mode while its picture is shown. */
static int shownScreenMode(void) {
    int mode = romMapperV9968CartGetShownScreenMode();

    return mode >= 0 ? mode : emulatorGetCurrentScreenMode();
}

char* themeTriggerScreenMode() {
    static char* txtScreenMode[14] = {
        "SCREEN 0",  "SCREEN 1", "SCREEN 2",  "SCREEN 3",
        "SCREEN 4",  "SCREEN 5", "SCREEN 6",  "SCREEN 7",
        "SCREEN 8",  "SCREEN 9", "SCREEN 10", "SCREEN 11",
        "SCREEN 12", "TEXT80"
    };
    char* v9990Text;

    if (emulatorGetState() == EMU_STOPPED) {
        return "";
    }
    v9990Text = screenModeOfV9990(0);
    if (v9990Text != NULL) {
        return v9990Text;
    }
    return txtScreenMode[shownScreenMode()];
}

char* themeTriggerScreenModeShort() {
    static char* txtScreenModeShort[14] = {
        "SCR 0",  "SCR 1", "SCR 2",  "SCR 3",
        "SCR 4",  "SCR 5", "SCR 6",  "SCR 7",
        "SCR 8",  "SCR 9", "SCR 10", "SCR 11",
        "SCR 12", "TXT 80"
    };
    char* v9990Text;

    if (emulatorGetState() == EMU_STOPPED) {
        return "";
    }
    v9990Text = screenModeOfV9990(1);
    if (v9990Text != NULL) {
        return v9990Text;
    }
    return txtScreenModeShort[shownScreenMode()];
}

char* themeTriggerMemoryRam() {
    static char buffer[16];
    if (boardGetRamSize() >= 1024 * 1024) {
        sprintf(buffer, "%dMB", boardGetRamSize() / 1024 * 1024);
    }
    else {
        sprintf(buffer, "%dkB", boardGetRamSize() / 1024);
    }
    return buffer;
}

char* themeTriggerMemoryVram() {
    static char buffer[16];
    UInt32 size = boardGetVramTotalSize() / 1024;
    sprintf(buffer, size >= 1024 ? "%dMB" : "%dkB", size >= 1024 ? size / 1024 : size);
    return buffer;
}

char* themeTriggerEmuFrequency() {
    static char buffer[16];
    if (emulatorGetState() == EMU_STOPPED) {
        return "";
    }
    sprintf(buffer, "%d%%", emulatorGetCpuSpeed());
    return buffer;
}

char* themeTriggerFpsString() {
    static char buffer[16];
    int fps;
    
    if (emulatorGetState() == EMU_STOPPED) {
        return "";
    }
    fps = archGetFramesPerSecond();
    if (fps == 59 || fps == 61) fps = 60;
    if (fps == 49 || fps == 51) fps = 50;
    sprintf(buffer, "%2d", fps);
    return buffer;
}

char* themeTriggerCpuString() {
    static char buffer[16];
    if (emulatorGetState() == EMU_STOPPED) {
        return "";
    }
    sprintf(buffer, "%2d.%d%%", emulatorGetCpuUsage() / 10, 
            emulatorGetCpuUsage() % 10);
    return buffer;
}

char* themeTriggerPerfTimerString(int timer) {
    static char buffer[16];
    if (emulatorGetState() == EMU_STOPPED || timer >= RDTSC_MAX_TIMERS) {
        return "";
    }
	sprintf(buffer,"%llu",rdtsc_get_timer(timer)/(unsigned long long int)20000);
    return buffer;
}

const char* themeTriggerRomMapper1() {
    return propGetGlobalProperties()->media.carts[0].fileName[0] ? romTypeToString(boardGetRomType(0)) : "";
}

const char* themeTriggerRomMapper2() {
    return propGetGlobalProperties()->media.carts[1].fileName[0] ? romTypeToString(boardGetRomType(1)) : ""; 
}

const char* themeTriggerRomMapper1Short() {
    return propGetGlobalProperties()->media.carts[0].fileName[0] ? romTypeToShortString(boardGetRomType(0)) : "";
}

const char* themeTriggerRomMapper2Short() {
    return propGetGlobalProperties()->media.carts[1].fileName[0] ? romTypeToShortString(boardGetRomType(1)) : "";
}

char* themeTriggerMachineName() {
    return propGetGlobalProperties()->emulation.machineName;
}

char* themeTriggerRunningName() {
	static char baseName[256];
	createSaveFileBaseName(baseName, sizeof(baseName), propGetGlobalProperties(), 1);
	return baseName;
}

char* themeTriggerBuildNumber() {
    static char buffer[16];
    sprintf(buffer, "%d", BUILD_NUMBER);
    return buffer;
}

char* themeTriggerVersion() {
    return BLUE_MSX_VERSION;
}

char* themeTriggerBuildAndVersion() {
    static int aboutCnt = 0;
    static char buffer[128];
    if (emulatorGetState() != EMU_STOPPED) {
        aboutCnt = 0;
    }
    createAboutInfo(buffer, 30, aboutCnt++ / 2);
    return buffer;
}

int themeTriggerKeyPressed(int keyCode) {
    return inputEventGetState(keyCode) || themeTriggerKeyEdit(keyCode);
}

int themeTriggerKeyEdit(int keyCode) {
    return archKeyboardIsKeySelected(keyCode);
}

int themeTriggerKeyConfigured(int keyCode) {
    return !archKeyboardIsKeyConfigured(keyCode);
}

char* themeTriggerLangKbdSelKey() {
    return archKeyconfigSelectedKeyTitle();
}

char* themeTriggerLangKbdMappedTo() {
    return archKeyconfigMappedToTitle();
}

char* themeTriggerLangKbdMapSCheme() {
    return archKeyconfigMappingSchemeTitle();
}

char* themeTriggerSelectedKey() {
    return archGetSelectedKey();
}

char* themeTriggerMappedKey() {
    return archGetMappedKey();
}

char* themeTriggerJoyPort1() {
    return joystickPortTypeToName(0, 1);
}

char* themeTriggerJoyPort2() {
    return joystickPortTypeToName(1, 1);
}
