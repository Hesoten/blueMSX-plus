/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Emulator/Properties.h,v $
**
** $Revision: 1.80 $
**
** $Date: 2009-07-07 02:38:25 $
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
#ifndef PROPERTIES_H
#define PROPERTIES_H

#include "AudioMixer.h"
#include "VideoRender.h"
#include "MediaDb.h"

#define PROP_MAX_DISKS  34
#define PROP_MAX_CARTS  2
#define PROP_MAX_TAPES  1

#define PROP_MAXPATH 512

#define CARTNAME_SNATCHER    "The Snatcher Cartridge"
#define CARTNAME_SDSNATCHER  "SD-Snatcher Cartridge"
#define CARTNAME_SCCMIRRORED "SCC Mirrored Cartridge"
#define CARTNAME_SCCEXPANDED "SCC Expanded Cartridge"
#define CARTNAME_SCC         "SCC Cartridge"
#define CARTNAME_SCCPLUS     "SCC-I Cartridge"
#define CARTNAME_FMPAC       "FM-PAC Cartridge"
#define CARTNAME_PAC         "PAC Cartridge"
#define CARTNAME_SONYHBI55   "Sony HBI-55"
#define CARTNAME_EXTRAM16KB  "16kB External RAM"
#define CARTNAME_EXTRAM32KB  "32kB External RAM"
#define CARTNAME_EXTRAM48KB  "48kB External RAM"
#define CARTNAME_EXTRAM64KB  "64kB External RAM"
#define CARTNAME_EXTRAM512KB "512kB External RAM"
#define CARTNAME_EXTRAM1MB   "1MB External RAM"
#define CARTNAME_EXTRAM2MB   "2MB External RAM"
#define CARTNAME_EXTRAM4MB   "4MB External RAM"
#define CARTNAME_MEGARAM128  "128kB MegaRAM"
#define CARTNAME_MEGARAM256  "256kB MegaRAM"
#define CARTNAME_MEGARAM512  "512kB MegaRAM"
#define CARTNAME_MEGARAM768  "768kB MegaRAM"
#define CARTNAME_MEGARAM2M   "2MB MegaRAM"
#define CARTNAME_GAMEREADER  "Game Reader"
#define CARTNAME_SUNRISEIDE  "Sunrise IDE"
#define CARTNAME_BEERIDE     "Beer IDE"
#define CARTNAME_GIDE        "GIDE"
#define CARTNAME_GOUDASCSI   "Gouda SCSI"
#define CARTNAME_NMS1210     "NMS1210"
#define CARTNAME_JOYREXPSG   "Joyrex PSG"
#define CARTNAME_MAKOTO      "Makoto"
#define CARTNAME_MOONSOUND   "MoonSound"
#define CARTNAME_MSXAUDIO    "MSX-AUDIO"
#define CARTNAME_SFG01       "SFG-01"
#define CARTNAME_SFG05       "SFG-05"
#define CARTNAME_MEGASCSI128 "128kB MEGA-SCSI"
#define CARTNAME_MEGASCSI256 "256kB MEGA-SCSI"
#define CARTNAME_MEGASCSI512 "512kB MEGA-SCSI"
#define CARTNAME_MEGASCSI1MB "1MB MEGA-SCSI"
#define CARTNAME_ESERAM128   "128kB Ese-RAM"
#define CARTNAME_ESERAM256   "256kB Ese-RAM"
#define CARTNAME_ESERAM512   "512kB Ese-RAM"
#define CARTNAME_ESERAM1MB   "1MB Ese-RAM"
#define CARTNAME_NOWINDDOS1  "Nowind MSXDOS1"
#define CARTNAME_NOWINDDOS2  "Nowind MSXDOS2"
#define CARTNAME_MEGAFLSHSCC "MegaFlashRomScc"
#define CARTNAME_MEGAFLSHSCCPLUS "MegaFlashRomSccPlus"
#define CARTNAME_MEGAFLSHSCCPLUS_SD "MegaFlashRomSccPlusSD"
#define CARTNAME_ROOKIEDRIVE "RookieDriveNX"
#define CARTNAME_SMXWIFI     "SM-X WiFi"
#define CARTNAME_GFX9000     "GFX9000"
#define CARTNAME_VIDEO9000   "Video9000"
#define CARTNAME_V9968CART   "V9968Cartridge"
#define CARTNAME_ASCII16X "ASCII16X"
#define CARTNAME_YAMANOOTO "Yamanooto"
#define CARTNAME_FLASHROMSCC "FlashRomScc"
#define CARTNAME_WAVESCSI128 "128kB WAVE-SCSI"
#define CARTNAME_WAVESCSI256 "256kB WAVE-SCSI"
#define CARTNAME_WAVESCSI512 "512kB WAVE-SCSI"
#define CARTNAME_WAVESCSI1MB "1MB WAVE-SCSI"
#define CARTNAME_ESESCC128   "128kB Ese-SCC"
#define CARTNAME_ESESCC256   "256kB Ese-SCC"
#define CARTNAME_ESESCC512   "512kB Ese-SCC"
#define CARTNAME_Y8960       "Y8960 Cartridge"

typedef enum { 
    PROP_EMULATION = 0, 
    PROP_VIDEO, 
    PROP_SOUND, 
    PROP_MIDI,
    PROP_PERFORMANCE, 
    PROP_SETTINGS, 
    PROP_DISK,
    PROP_APEARANCE, 
    PROP_PORTS,
    PROP_CAPTURE,
	PROP_D3D
} PropPage;

typedef enum { 
    P_KBD_EUROPEAN = 0, 
    P_KBD_RUSSIAN, 
    P_KBD_JAPANESE, 
    P_KBD_KOREAN 
} PropKeyboardLanguage;

enum { 
    P_LPT_NONE = 0, 
    P_LPT_SIMPL, 
    P_LPT_FILE, 
    P_LPT_HOST 
};

enum { 
    P_COM_NONE = 0, 
    P_COM_FILE, 
    P_COM_HOST 
};

enum { 
    P_MIDI_NONE = 0, 
    P_MIDI_FILE, 
    P_MIDI_HOST 
};

enum { 
    P_LPT_RAW, 
    P_LPT_MSXPRN, 
    P_LPT_SVIPRN, 
    P_LPT_EPSONFX80 
};

enum { 
    P_EMU_SYNCIGNORE = -1, 
    P_EMU_SYNCNONE = 0, 
    P_EMU_SYNCAUTO, 
    P_EMU_SYNCFRAMES, 
    P_EMU_SYNCTOVBLANK, 
    P_EMU_SYNCTOVBLANKASYNC,
};

enum { 
    P_VDP_SYNCAUTO = 0, 
    P_VDP_SYNC50HZ, 
    P_VDP_SYNC60HZ 
};

enum { 
    P_VIDEO_COLOR = 0, 
    P_VIDEO_BW, 
    P_VIDEO_GREEN, 
    P_VIDEO_AMBER, 
    P_VIDEO_MONCOUNT 
};

enum { 
    P_VIDEO_PALNONE = 0, 
    P_VIDEO_PALMON, 
    P_VIDEO_PALYC, 
    P_VIDEO_PALNYC, 
    P_VIDEO_PALCOMP, 
    P_VIDEO_PALNCOMP, 
    P_VIDEO_PALSCALE2X, 
    P_VIDEO_PALHQ2X, 
    P_VIDEO_PALCOUNT 
};

enum { 
    P_VIDEO_SIZEX1 = 0, 
    P_VIDEO_SIZEX2, 
    P_VIDEO_SIZEX3,
    P_VIDEO_SIZEX4,
    P_VIDEO_SIZEX5,
    P_VIDEO_SIZEX6,
    P_VIDEO_SIZEX7,
    P_VIDEO_SIZEX8,
    P_VIDEO_SIZEFULLSCREEN 
};

enum {
    P_MENUBAR_ALWAYS = 0,
    P_MENUBAR_HOVER,
    P_MENUBAR_HIDDEN
};

enum { 
    P_VIDEO_FREQ_AUTO, 
    P_VIDEO_FREQ_50HZ, 
    P_VIDEO_FREQ_60HZ 
};

enum { 
    P_SOUND_DRVNONE = 0, 
    P_SOUND_DRVDIRECTX, 
    P_SOUND_DRVWASAPI
};

enum { 
    P_VIDEO_DRVDIRECTX_VIDEO = 0, 
    P_VIDEO_DRVDIRECTX       = 1,
    P_VIDEO_DRVGDI           = 2,
    P_VIDEO_DRVDIRECTX_D3D12 = 3
};

enum { 
    P_VIDEO_DRVSDLGL = 0, 
    P_VIDEO_DRVSDLGL_NODIRT,
    P_VIDEO_DRVSDL
};

enum {
    P_CDROM_DRVNONE = 0,
    P_CDROM_DRVIOCTL,
    P_CDROM_DRVASPI
};

#define MAX_HISTORY 30

typedef struct {
    char statsDefDir[PROP_MAXPATH];
    char machineName[PROP_MAXPATH];
    /* Optional bluemsx.ini override (key "emulation.machinesDir");
    ** empty = default <exe dir>\Machines. */
    char machinesDir[PROP_MAXPATH];
    char shortcutProfile[PROP_MAXPATH];
    int  enableFdcTiming;
    int  enableHddSdBoost;
    int  enableCasBoost;
    int  noSpriteLimits;
    int  frontSwitch;
    int  audioSwitch;
    int  pauseSwitch;
    int  speed;
    int  ejectMediaOnExit;
    int  registerFileTypes;
    int  priorityBoost;
    int  syncMethod;
    int  syncMethodGdi;
    int  syncMethodD3D;
    int  syncMethodDirectX;
    int  vdpSyncMode;
    int  reverseEnable;
    int  reverseMaxTime;
    int  vdpCmdSpeed;   /* VDP command engine wait scale, 0..100 (% of stock timing) */
    int  mouseSensitivity;  /* MSX-mouse sensitivity slider 1..10 (default 5) */
    /* Control socket access: 0 off, 1 read only, 2 full (CTRL_GATE_* in ControlClient.h). */
    int  agentControl;
    int  activityFontSize;  /* activity panel font in points; Ctrl+plus/minus/0 changes it */
} EmulationProperties;

typedef struct {
		int linearFiltering;   /* legacy; derived from scalingFilter for downgrade */
		int extendBorderColor;
		int forceHighRes;      /* legacy; derived from scalingFilter for downgrade */
		int scalingFilter;     /* P_D3D_SCALE_* */

		int aspectRatioType;
		int cropType;

		int cropLeft;
		int cropRight;
		int cropTop;
		int cropBottom;
} D3DProperties;

typedef struct {
    int monitorColor;
    int monitorType;
    int windowSize;
    int windowSizeInitial;
    int windowSizeChanged;
    int windowX;
    int windowY;
    int driver;
    int frameSkip;
    struct {
        int width;
        int height;
        int bitDepth;
    } fullscreen;
    int maximizeIsFullscreen;
    int frequency;
    int deInterlace;
    int blendFrames;
    int horizontalStretch;
    int verticalStretch;
    int contrast;
    int brightness;
    int saturation;
    int scanlinesEnable;
    int scanlinesPct;
    int scanlinesBrightAuto;   /* 0/1 -- auto-compute compensation from scanlinesPct */
    int scanlinesBrightPct;    /* 100..300, used when scanlinesBrightAuto == 0 */
    int scanlinesShapeMode;    /* 0=Gentle, 1=Standard CRT, 2=Sharp, 3=Trinitron, 4=Custom */
    int scanlinesShapePct;     /* 0..100 -> p in [0, 4]; mask = lerp(s, 1, pow(beam, p)) */
    int hdrEnable;             /* 0/1 -- request HDR (scRGB FP16) swap chain on DX12 */
    int hdrPaperWhiteNits;     /* 80..400, target SDR-white luminance in HDR mode (default 200) */
    int recordHdr;             /* 0/1 -- record in HDR (HEVC main10 + BT.2020 + PQ); requires hdrEnable */
    int colorSaturationEnable;
    int colorSaturationWidth;
    int gamma;
    int detectActiveMonitor;
    int captureFps;
    int captureSize;
	D3DProperties d3d;
} VideoProperties;

enum {
	P_D3D_AR_AUTO = 0,
	P_D3D_AR_STRETCH,
	P_D3D_AR_PAL,
	P_D3D_AR_NTSC,
	P_D3D_AR_1
};

enum {
	P_D3D_RES_AUTO = 0,
	P_D3D_RES_256,
	P_D3D_RES_512
};

enum {
	P_D3D_SCALE_NEAREST = 0,   /* combo order: crisp -> soft */
	P_D3D_SCALE_SHARP,
	P_D3D_SCALE_PRESCALED,      /* integer 2x nearest prescale, then bilinear */
	P_D3D_SCALE_BILINEAR
};

enum {
	P_D3D_CROP_SIZE_NONE = 0,
	P_D3D_CROP_SIZE_MSX1,
	P_D3D_CROP_SIZE_MSX1_PLUS_8,
	P_D3D_CROP_SIZE_MSX2,
	P_D3D_CROP_SIZE_MSX2_PLUS_8,
	P_D3D_CROP_SIZE_CUSTOM
};




typedef struct {
    int disabled;
    int inputIndex;
    char inputName[256];
} VideoInProperties;

typedef struct {
    int enable;
    int volume;
    int pan;
} MixerChannel;

/* YM2413 backend slot indices, matching Ym2413MultiBackend.cpp.  The
** openmsx (initial) slot is dead-coded unless YM2413_BUILD_OPENMSX_INITIAL
** is defined. */
#define PROP_YM2413_BACKEND_OPENMSX   0
#define PROP_YM2413_BACKEND_OPENMSX_2 1
#define PROP_YM2413_BACKEND_EMU2413   2
#define PROP_YM2413_BACKEND_NUKED     3
#define PROP_YM2413_BACKEND_COUNT     4

/* Y8950 backend slot indices, matching Y8950MultiBackend.cpp. */
#define PROP_Y8950_BACKEND_FMOPL      0
#define PROP_Y8950_BACKEND_EMU8950    1
#define PROP_Y8950_BACKEND_OPENMSX    2
#define PROP_Y8950_BACKEND_COUNT      3

/* OPLL analogue output LPF preset (HPF is fixed 20 Hz DC block).
** Order = combobox order, bright -> mellow. */
#define PROP_OPLL_FILTER_OFF          0   /* bypass            */
#define PROP_OPLL_FILTER_BRIGHT       1   /* LPF 12000         */
#define PROP_OPLL_FILTER_CLEAR        2   /* LPF 8000          */
#define PROP_OPLL_FILTER_STANDARD     3   /* LPF 5000          */
#define PROP_OPLL_FILTER_SOFT         4   /* LPF 3500          */
#define PROP_OPLL_FILTER_MELLOW       5   /* LPF 2300          */
#define PROP_OPLL_FILTER_CUSTOM       6   /* slider-set value  */
#define PROP_OPLL_FILTER_COUNT        7

typedef struct {
    int enableY8950;
    int enableYM2413;
    int enableMoonsound;
    int moonsoundSRAMSize;
    int ym2413Oversampling;
    int y8950Oversampling;
    int moonsoundOversampling;
    /* Per-backend enable flag = 1 means the backend is instantiated and
    ** appears in the cycle / dropdown.  Disabled backends stay NULL and
    ** consume zero CPU. */
    int ym2413BackendOpenmsxEnabled;   /* dead-coded; always 0 unless YM2413_BUILD_OPENMSX_INITIAL */
    int ym2413BackendOpenmsx2Enabled;
    int ym2413BackendEmu2413Enabled;
    int ym2413BackendNukedEnabled;
    int ym2413BackendActive;            /* PROP_YM2413_BACKEND_* */
    int y8950BackendFmoplEnabled;
    int y8950BackendEmu8950Enabled;
    int y8950BackendOpenmsxEnabled;
    int y8950BackendActive;             /* PROP_Y8950_BACKEND_* */
    /* OPLL analog post-filter (PROP_OPLL_FILTER_* + custom Hz fields).
    ** Custom Hz values are honoured only when filterMode == CUSTOM; the
    ** other preset modes derive cutoffs from PROP_OPLL_FILTER_* and the
    ** Hz fields are kept around so re-entering Custom remembers the last
    ** manual edit. */
    int ym2413AnalogFilterMode;
    int ym2413AnalogFilterLpfHz;
    int ym2413AnalogFilterHpfHz;
} SoundChip;

typedef struct {
    int  driver;
    int  bufSize;
    int  stabilizeDSoundTiming;
    SoundChip chip;
    int  stereo;
    int  masterVolume;
    int  masterEnable;
    MixerChannel mixerChannel[MIXER_CHANNEL_TYPE_COUNT];
    int  log[PROP_MAXPATH];
    struct {
        int  type;
        char name[256];
        char desc[256];
        char fileName[PROP_MAXPATH];
        int  channel;
    } YkIn;
    struct {
        int  type;
        char name[256];
        char desc[256];
        char fileName[PROP_MAXPATH];
    } MidiIn;
    struct {
        int  type;
        char name[256];
        char desc[256];
        char fileName[PROP_MAXPATH];
        int  mt32ToGm;
    } MidiOut;
} SoundProperties;

typedef struct {
	int disablePOV0Dpad;
} JoystickGeneric;

typedef struct {
    char type[64];
    int  typeId;
    int  autofire;
}  JoystickProperties;

typedef struct {
    char configFile[PROP_MAXPATH];
    int enableKeyboardQuirk;
} KeyboardProperties;

typedef struct {
    char fileName[PROP_MAXPATH];
    char fileNameInZip[PROP_MAXPATH];
    char directory[PROP_MAXPATH];
    int  extensionFilter;
    int  type;
    int  dirFormat;
} FileProperties;

typedef struct {
    FileProperties carts[PROP_MAX_CARTS];
    FileProperties disks[PROP_MAX_DISKS];
    FileProperties tapes[PROP_MAX_TAPES];
} Media;

typedef struct {
    int enableDos2;
    int enablePhantomDrives;
    int enableOtherDiskRoms;
    int partitionNumber;
    int ignoreBootFlag;
} NoWindProperties;

typedef struct {
    RomType defaultType;
    char    defDir[PROP_MAXPATH];
    char    defDirSEGA[PROP_MAXPATH];
    char    defDirCOLECO[PROP_MAXPATH];
    char    defDirSVI[PROP_MAXPATH];
    int     autoReset;
    int     quickStartDrive;
} CartridgeProperties;

typedef struct {
    char defDir[PROP_MAXPATH];
    char defHdDir[PROP_MAXPATH];
    int  autostartA;
    int  quickStartDrive;
    int  cdromMethod;
    int  cdromDrive;
    int  physicalDriveWarning;
} DiskdriveProperties;

typedef struct {
    char defDir[PROP_MAXPATH];
    int showCustomFiles;
    int readOnly;
    int rewindAfterInsert;
    int saveMonitor;
} CassetteProperties;

typedef struct {
#ifndef NO_FILE_HISTORY
    int     count;
    char    cartridge[2][MAX_HISTORY][PROP_MAXPATH];
    RomType cartridgeType[2][MAX_HISTORY];
    char    diskdrive[2][MAX_HISTORY][PROP_MAXPATH];
    int     diskdriveFormat[2][MAX_HISTORY];
    char    cassette[1][MAX_HISTORY][PROP_MAXPATH];
#endif
    char    quicksave[PROP_MAXPATH];
    char    videocap[PROP_MAXPATH];
} FileHistory;

typedef struct {
    struct {
        int  type;
        int  emulation;
        char name[256];
        char portName[PROP_MAXPATH];
        char fileName[PROP_MAXPATH];
    } Lpt;
    struct {
        int  type;
        char name[256];
        char portName[PROP_MAXPATH];
        char fileName[PROP_MAXPATH];
    } Com;
    struct {
        int disabled;
        int ethIndex;
        char macAddress[64];
        int acceptOtherDevices;     /* passive TCP connections and UDP accept other hosts, not only this PC */
    } Eth;
} PortProperties;

#define DLG_MAX_ID 32

typedef struct {
    char language[64];

    int portable;
    int disableScreensaver;
    int showStatePreview;
    int usePngScreenshots;
    char themeName[128];
    /* Menu strip of the None theme in a window: P_MENUBAR_*. */
    int  menuBarMode;
    struct {  
        long left; 
        long top; 
        long width; 
        long height; 
    } windowPos[DLG_MAX_ID];
} Settings;

/* Capture properties: paths, formats, filename behavior, completion notification. */
enum { CAP_AUDIO_WAV = 0, CAP_AUDIO_MP3 = 1, CAP_AUDIO_AAC = 2 };
enum { CAP_VIDEO_H264 = 0, CAP_VIDEO_HEVC = 1 };
/* A live recording at a speed other than normal: at the speed it was seen, or every
** frame and its sound as if run at normal speed. */
enum { CAP_SPEED_SHOWN = 0, CAP_SPEED_NORMAL = 1 };
enum { CAP_IMG_PNG = 0, CAP_IMG_BMP = 1 };

typedef struct {
    char audioDir[PROP_MAXPATH];
    char videoDir[PROP_MAXPATH];
    char screenshotDir[PROP_MAXPATH];
    char replayDir[PROP_MAXPATH];

    int  audioFormat;
    int  audioBitrateKbps;
    int  videoCodec;
    int  speedRecording;
    int  screenshotFormat;

    int  audioPromptFilename;
    int  videoPromptFilename;
    int  screenshotPromptFilename;
    int  replayPromptFilename;

    int  showCompletionToast;

    int  videoUsePostRender;
    int  videoResolution;
} CaptureProperties;

/* A tool window's place: the frame's top-left in screen px, the client in px at
** dpi with the zoom in it (width 0 until kept), and the zoom in percent. */
typedef struct ToolWindowPlacement {
    int x;
    int y;
    int width;
    int height;
    int dpi;
    int zoomPct;
} ToolWindowPlacement;

/* The VDP Viewer as the user left it. Sizes are px at 96 DPI; cards lists the keys
** of the folding cards left open, comma separated. Each chip's group holds its
** views' toggles, one field each. */
typedef struct VdpViewerProperties {
    ToolWindowPlacement window;
    int  open;              /* when the program quit */
    int  mapOpen;
    int  paneOpen;
    int  paneWidth;
    int  pictureZoom;
    int  pictureFit;
    int  pagesOpen;
    int  pagesHeight;
    int  pagesSize;
    char viewV99x8[16];
    char viewV9990[16];
    char cardsV99x8[128];
    char cardsV9990[128];
    struct {
        int outBorders;
        int sprShown;
        int sprOnly;
        int boxes;
        int outGrid;
        int patNumbers;
        int patGrid;
        int transparent0;
        int layout;
        int bitmapGrid;
        int sprDropped;
        int sprGrid;
        int vramTint;
        int vramGrid;
        int g3dPage;
        int g3dPerf;
        int g3dPerfH;
        int g3dPerfWhyW;
        int g3dHeat;
    } v99x8;
    struct {
        int sprShown;
        int sprOnly;
        int outGrid;
        int ysClear;
        int bitmapGrid;
        int vramOrder;
        int vramTint;
        int vramGrid;
        int patLayer;
        int patNumbers;
        int patGrid;
        int transparent0;
        int sprDropped;
        int sprBoxes;
        int sprGrid;
        int curShown;
        int curOnly;
        int curBoxes;
    } v9990;
} VdpViewerProperties;

/* The Control Deck: where it was, and whether it was open when the program quit. */
typedef struct ControlDeckProperties {
    ToolWindowPlacement window;
    int  open;
} ControlDeckProperties;

/* The Detailed Mixer: where it was, what it shows and whether it was open when the program quit; its sound settings
** are not kept. */
typedef struct DetailedMixerProperties {
    ToolWindowPlacement window;
    int  open;
    char view[8];           /* "strips" or "rows" */
    char chips[512];        /* as the Audio Viewer's below */
    char folded[512];
} DetailedMixerProperties;

typedef struct AudioViewerProperties {
    ToolWindowPlacement window;
    int  open;              /* when the program quit */
    char chips[512];        /* ids in the order shown, "-" before hidden ones; chips not named are shown */
    char folded[512];
    int  outputOverlay;     /* left and right drawn over each other */
} AudioViewerProperties;

typedef struct Properties {
    EmulationProperties emulation;
    VideoProperties     video;
    VideoInProperties   videoIn;
    SoundProperties     sound;
    JoystickGeneric     joystick;
    JoystickProperties  joy1;
    JoystickProperties  joy2;
    KeyboardProperties  keyboard;
    CartridgeProperties cartridge;
    DiskdriveProperties diskdrive;
    Media               media;
    CassetteProperties  cassette;
    FileHistory         filehistory;
    PortProperties      ports;
    int                 language;
    Settings            settings;
    CaptureProperties   capture;
    NoWindProperties    nowind;
    VdpViewerProperties vdpViewer;
    ControlDeckProperties controlDeck;
    DetailedMixerProperties detailedMixer;
    AudioViewerProperties audioViewer;
} Properties;

Properties* propCreate(int useDefault, 
                       int langType, 
                       PropKeyboardLanguage kbdLang, 
                       int syncMode, 
                       const char* themeName);
void propSave(Properties* pProperties);
void propDestroy(Properties* pProperties);

/* defDir: preferred location for bluemsx.ini; altDir: fallback if absent. */
void propertiesSetDirectory(const char* defDir, const char* altDir);

/* Overrides the file propertiesSetDirectory resolved, so a run can be told to
** read and write one named settings file. Call it after, not before. */
void propertiesSetSettingsFile(const char* fileName);

/* The machine name in the settings file, or "" when it names none. Read it
** before propCreate, which quietly substitutes a name it cannot find. */
const char* propGetSavedMachineName(void);

/* The machines directory in the settings file, or "" when it names none. */
const char* propGetSavedMachinesDir(void);

/* 1 if a saved bluemsx.ini exists (call propertiesSetDirectory first). */
int propSettingsFileExists(void);

Properties* propGetGlobalProperties();

/* Resolves an OPLL analog filter preset to (lpfHz, hpfHz).  For
** PROP_OPLL_FILTER_CUSTOM the values stored in `chip` are returned
** unchanged; for the other presets the documented reference cutoffs
** are returned regardless of `chip`. */
void propertiesGetOpllFilterHz(int mode, const SoundChip* chip,
                               int* outLpfHz, int* outHpfHz);

/* True when `name` is a CARTNAME_* Special-Cart marker rather than a
** real ROM file path. */
int propertiesIsSpecialCartName(const char* name);

/* True when the display driver can draw the video filter monitorType. */
int propVideoFilterSupported(int driver, int monitorType);

/* Sets a filter the driver cannot draw to none; 1 when it changed. */
int propVideoFitFilter(Properties* properties);

#endif
