/*****************************************************************************
**
** Entry points of the web build.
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
/* The page calls these functions from a worker. None of them may block, because the worker
** receives messages only between calls. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <emscripten.h>
#include "MsxTypes.h"
#include "Led.h"
#include "Properties.h"
#include "AudioMixer.h"
#include "Board.h"
#include "Machine.h"
#include "FrameBuffer.h"
#include "MediaDb.h"
#include "Language.h"
#include "VDP.h"
#include "VideoManager.h"
#include "InputEvent.h"
#include "JoystickPort.h"
#include "RomLoader.h"
#include "RomTypeList.h"
#include "Disk.h"
#include "Patch.h"
#include "ziphelper.h"
#include "Emulator.h"
#include "Actions.h"
#include "VideoRender.h"
#include "ThemeTriggers.h"
#include "Web.h"

#define SLICE_MS     2
#define FRAGMENT     64                     /* samples, 32 stereo frames */
#define AUDIO_MAX    (44100 * 2)            /* stereo frames, two seconds at 44100 Hz */

static Mixer*  mixer;
static Int16   audio[AUDIO_MAX * 2];
static UInt32  audioFrames;
static char    errorText[600];
static char    warnings[2000];
static int     inSlice;
static BoardDeviceInfo deviceInfo;
static UInt32  unheard;
static EmuState runState = EMU_STOPPED;
static int     maxSpeed;
static int     boosting;
static int     wantStop, wantStart;
static int     boardOn;
static int     turboR;
static int     screenMode;
static struct { int fps, usage, speed; } stats;

void webStop(void);

static Int32 onAudio(void* ref, Int16* buffer, UInt32 count)
{
    if (audioFrames + count / 2 <= AUDIO_MAX) {
        memcpy(audio + audioFrames * 2, buffer, count * sizeof(Int16));
        audioFrames += count / 2;
    }
    return 0;
}

static UInt32 onDelay(void* ref) { return unheard; }

/* Sets the number of frames from webAudio that are not heard yet. The meters and the viewer
** use it to follow the audible sound. */
EMSCRIPTEN_KEEPALIVE void webUnheard(UInt32 frames) { unheard = frames; }

/* Called by the board at the start and at the end of a slice. Returns the length of the slice
** in ms, negative for a replay, or WEB_NO_RUN to stop. */
static int onSync(int boost, int cause)
{
    int ms;

    inSlice  = !inSlice;
    boosting = boost;
    if (!inSlice) {
        return WEB_NO_RUN;
    }
    ms = webRewindSync(maxSpeed || boost);
    if (ms == WEB_NO_RUN) {
        inSlice = 0;
    }
    return ms ? ms : SLICE_MS;
}

void RefreshScreen(int mode, int presented, int vintShows)
{
    screenMode = mode;
    webRewindFrame(presented, vintShows);
}

/* ---- run state functions of Emulator.c ------------------------------------ */

EmuState emulatorGetState(void) { return runState; }
void emulatorSetState(EmuState s)
{
    if (runState != EMU_STOPPED && (s == EMU_RUNNING || s == EMU_PAUSED)) runState = s;
}
void emulatorStart(const char* stateName) { wantStart = 1; }
void emulatorStop(void)
{
    if (runState != EMU_STOPPED) {
        wantStop = 1;
        runState = EMU_STOPPED;
    }
}
int  emulatorSuspend(void)        { return 0; }     /* the machine runs on this thread */
void emulatorResume(void)         {}
int  emulatorWaitParked(int ms)   { return 1; }
int  emulatorResumeIfPaused(void)
{
    if (runState != EMU_PAUSED) return 0;
    runState = EMU_RUNNING;
    return 1;
}

void emulatorSetFrequency(int log, int* frequency)
{
    int hz = emulatorLogFrequencyToHz(log);
    if (frequency != NULL) *frequency = hz;
    boardSetFrequency(hz);
}
int  emulatorGetMaxSpeed(void)    { return maxSpeed; }
void emulatorSetMaxSpeed(int on)  { maxSpeed = on; }

/* Sets the values shown by themes: fps in frames per second, usage in tenths of a percent and
** speed in percent. */
EMSCRIPTEN_KEEPALIVE void webStats(int fps, int usage, int speed)
{
    stats.fps   = fps;
    stats.usage = usage;
    stats.speed = speed;
}
int    archGetFramesPerSecond(void)       { return stats.fps; }
UInt32 emulatorGetCpuUsage(void)          { return stats.usage; }
UInt32 emulatorGetCpuSpeed(void)          { return stats.speed; }
int    emulatorGetCurrentScreenMode(void) { return screenMode; }

/* Returns non-zero while the machine should run faster than real time, at maximum speed or
** during a load boost. */
EMSCRIPTEN_KEEPALIVE int webAhead(void) { return runState == EMU_RUNNING && (maxSpeed || boosting) && !webRewindHeld(); }

/* Sets maximum speed while the fast forward button is down. A paused machine runs during this
** time and is paused again afterwards. */
EMSCRIPTEN_KEEPALIVE void webFast(int on)
{
    static int paused;

    if (on && runState == EMU_PAUSED) {
        paused = 1;
        actionEmuTogglePause();
    }
    else if (!on && paused) {
        paused = 0;
        if (runState == EMU_RUNNING) actionEmuTogglePause();
    }
    maxSpeed = on;
    webRunState();
}

EMSCRIPTEN_KEEPALIVE int webState(void)  { return runState; }
EMSCRIPTEN_KEEPALIVE void webPause(void) { actionEmuTogglePause(); webRunState(); }

void webRunState(void)
{
    static EmuState told = EMU_STOPPED;

    if (wantStart) {
        wantStart = wantStop = 0;
        webEvent("start", 0, 0);        /* the page builds the machine in a new module */
        return;
    }
    if (wantStop) {
        wantStop = 0;
        webStop();
    }
    if (told != runState) {
        told = runState;
        if (told != EMU_PAUSED) webStepEnd();
        webEvent("state", runState, 0);
    }
}

int emulatorIsEmuThread(void) { return 1; }

UInt32 archGetSystemUpTime(UInt32 frequency)
{
    return (UInt32)(UInt64)(emscripten_get_now() * frequency / 1000);
}

int archFileExists(const char* fileName)
{
    struct stat s;
    return stat(fileName, &s) == 0;
}

int archFileDelete(const char* fileName) { return remove(fileName) == 0; }
const char* archGetCurrentDirectory(void) { return "."; }

static void loadDatabases(void)
{
    static int done;

    if (!done) {
        done = 1;
        mediaDbLoad("Databases");
        mediaDbSetDefaultRomType(ROM_UNKNOWN);
        mediaDbCreateRomdb();
    }
}

/* Returns one line per video chip: 1 when it is shown or 0, a tab and its name. */
EMSCRIPTEN_KEEPALIVE const char* webVideo(void)
{
    static char list[64 * 36];
    int count = videoManagerGetCount();
    int i, n = 0;

    list[0] = 0;
    for (i = 0; i < count; i++) {
        n += snprintf(list + n, sizeof(list) - n, "%d\t%s\n", videoManagerIsActive(i) ? 1 : 0, videoManagerGetName(i));
    }
    return list;
}
EMSCRIPTEN_KEEPALIVE void webShowVideo(int index) { videoManagerSetActive(index); }

/* Writes the name of the first file in the zip with one of the extensions to name, or "". */
static void findInZip(const char* path, const char* const* exts, char* name, int size)
{
    const char* dot = strrchr(path, '.');

    name[0] = 0;
    if (dot == NULL || strcasecmp(dot, ".zip") != 0) {
        return;
    }
    for (; *exts != NULL && name[0] == 0; exts++) {
        int count = 0;
        char* list = zipGetFileList(path, *exts, &count);
        if (list != NULL && count > 0) {
            snprintf(name, size, "%s", list);
        }
        free(list);
    }
}

static const char* setCart(int slot, const char* path, int type, const char* inZip)
{
    deviceInfo.carts[slot].inserted = 1;
    deviceInfo.carts[slot].type     = type;
    snprintf(deviceInfo.carts[slot].name, sizeof(deviceInfo.carts[slot].name), "%s", path);
    snprintf(deviceInfo.carts[slot].inZipName, sizeof(deviceInfo.carts[slot].inZipName), "%s", inZip);
    return "";
}

/* Sets the cartridge of a slot for the next webStart. path is a ROM file or a CARTNAME_* name.
** type is the RomType of a ROM file, or -1 to detect it, which loads the media databases.
** Returns "" or, when the file cannot be read, its name. */
EMSCRIPTEN_KEEPALIVE const char* webSetCart(int slot, const char* path, int type)
{
    static const char* const exts[] = { ".rom", ".mx1", ".mx2", ".ri", NULL };
    char  inZip[512];
    int   size = 0;
    UInt8* rom;

    if (propertiesIsSpecialCartName(path)) {
        return setCart(slot, path, romTypeListCartFromName(path), "");
    }
    findInZip(path, exts, inZip, sizeof(inZip));
    rom = romLoad(path, inZip[0] ? inZip : NULL, &size);
    if (rom == NULL) {
        const char* leaf = strrchr(path, '/');
        return leaf ? leaf + 1 : path;
    }
    if (type < 0) {
        loadDatabases();
        type = mediaDbGetRomType(mediaDbLookupRom(rom, size));
        if (type == ROM_UNKNOWN) {
            type = mediaDbGetRomType(mediaDbGuessRom(rom, size));
        }
    }
    free(rom);
    return setCart(slot, path, type, inZip);
}

/* Accesses an image through Module.hd(write, disk, offset, address, length) of the page, because
** an image can be larger than the memory of the module. Returns 0 on failure. */
EM_JS(int, hdAccess, (int write, int disk, double offset, UInt8* buffer, int length), {
    return Module["hd"](write, disk, offset, buffer, length) ? 1 : 0;
});

static int hdRead(void* ref, Int64 offset, UInt8* buffer, int length)
{
    return hdAccess(0, (int)(size_t)ref, (double)offset, buffer, length);
}

static int hdWrite(void* ref, Int64 offset, const UInt8* buffer, int length)
{
    return hdAccess(1, (int)(size_t)ref, (double)offset, (UInt8*)buffer, length);
}

/* Connects a hard disk of size bytes to unit 0 or 1 of the interface in a slot at the next
** webStart. Its disk number in Module.hd is slot * 2 + unit. */
EMSCRIPTEN_KEEPALIVE void webSetHardDisk(int slot, int unit, double size)
{
    static const DiskHostMedium medium = { hdRead, hdWrite };

    diskSetHostMedium(diskGetHdDriveId(slot, unit), &medium, (void*)(size_t)(slot * 2 + unit), (Int64)size);
}

/* A save state does not bring the hard disks back. They are inserted before the devices load
** their state, because an SD card inserted after that is a new card to the MSX, which then
** sets the current directory back to the root. */
int __real_boardInsertExternalDevices(void);
int __wrap_boardInsertExternalDevices(void)
{
    int i, inserted = __real_boardInsertExternalDevices();
    for (i = 0; i < 4; i++) {
        int drive = diskGetHdDriveId(i / 2, i % 2);
        if (diskIsHostMediumOffered(drive) && boardDriveAttached(drive)) {
            boardChangeDiskette(drive, DISK_HOSTMEDIUM_PREFIX "hd", "");
        }
    }
    return inserted;
}

/* Returns the number of hard disks supported by the cartridge in the slot. The machine must be
** running. */
EMSCRIPTEN_KEEPALIVE int webHardDiskUnits(int slot)
{
    int units = 0;

    while (units < 2 && boardDriveAttached(diskGetHdDriveId(slot, units))) units++;
    return units;
}

static int english;

/* Selects the language of the tool windows, ROM type names and errors. It can be called before
** or after webStart. */
EMSCRIPTEN_KEEPALIVE void webLanguage(int en)
{
    english = en;
    langSetLanguage(en ? EMU_LANG_ENGLISH : EMU_LANG_JAPANESE);
}

/* Returns one line per ROM type that can be selected for a file: type, category and name,
** separated by tabs. */
EMSCRIPTEN_KEEPALIVE const char* webRomTypes(void)
{
    static char text[16384];
    int length = 0;
    int i;
    RomType type;

    for (i = 0; (type = romTypeListMapperAt(i)) != ROM_UNKNOWN && length < (int)sizeof(text) - 200; i++) {
        length += snprintf(text + length, 200, "%d\t%d\t%s\n", type, romTypeListMapperCategory(type), romTypeToString(type));
    }
    return text;
}

static void onDeviceFiles(const BoardDeviceFile* files, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        const char* leaf = strrchr(files[i].path, '/');
        int length = strlen(warnings);
        snprintf(warnings + length, sizeof(warnings) - length, "%d\t%s\n", files[i].problem == DEVICE_FILE_MISSING ? 0 : 1,
                 leaf ? leaf + 1 : files[i].path);
    }
}

/* Returns one line per device file that could not be used: 0 (missing) or 1 (unusable), a tab
** and the file name. */
EMSCRIPTEN_KEEPALIVE const char* webWarnings(void) { return warnings; }

/* Drive 0 is drive A. An empty path ejects the disk. */
EMSCRIPTEN_KEEPALIVE void webInsertDisk(int drive, const char* path)
{
    static const char* const exts[] = { ".dsk", ".di1", ".di2", ".720", ".360", NULL };
    char name[512];
    char inZip[512];

    snprintf(name, sizeof(name), "%s", path);
    findInZip(path, exts, inZip, sizeof(inZip));
    boardChangeDiskette(drive, name, inZip);
    strcpy(propGetGlobalProperties()->media.disks[drive].fileName, name);
}

/* Writes buffered data to the disk images, which may be incomplete before this call. */
EMSCRIPTEN_KEEPALIVE void webFlushDisks(void) { fflush(NULL); }

EMSCRIPTEN_KEEPALIVE int webSaveState(const char* path)
{
    fflush(NULL);
    return runState != EMU_STOPPED && boardSaveState(path, 0);
}

static void setupMixer(const Properties* properties, int sampleRate)
{
    const MixerChannel* channel = properties->sound.mixerChannel;
    int i;

    mixer = mixerCreate();
    mixerSetStereo(mixer, 1);
    mixerSetSampleRate(mixer, sampleRate);
    mixerSetWriteCallback(mixer, onAudio, NULL, FRAGMENT);
    mixerSetDelayCallback(mixer, onDelay, NULL);
    for (i = 0; i < MIXER_CHANNEL_TYPE_COUNT; i++, channel++) {
        mixerSetChannelTypeVolume(mixer, i, channel->volume);
        mixerSetChannelTypePan(mixer, i, channel->pan);
        mixerEnableChannelType(mixer, i, channel->enable);
    }
    mixerSetMasterVolume(mixer, properties->sound.masterVolume);
    mixerEnableMaster(mixer, properties->sound.masterEnable);
}

static Machine* loadMachine(const char* name)
{
    Machine* machine;
    int i;

    machineSetDirectory("Machines");
    machine = machineCreate(name);
    if (machine == NULL) {
        return NULL;
    }
    /* Some config.ini files use backslashes in paths. */
    for (i = 0; i < machine->slotInfoCount; i++) {
        char* c;
        for (c = machine->slotInfo[i].name; *c != 0; c++) {
            if (*c == '\\') *c = '/';
        }
    }
    return machine;
}

/* Returns 0 and sets errorText when a cartridge conflicts with the machine or the other slot. */
static int checkCartTwins(const char* machineName)
{
    const BoardDeviceInfo* d = &deviceInfo;
    int i;

    for (i = 0; i < 2; i++) {
        int other = i == 1 && d->carts[0].inserted;
        CartTwin twin = !d->carts[i].inserted ? CART_TWIN_NONE :
            romTypeListCartTwin(d->carts[i].type, propertiesIsSpecialCartName(d->carts[i].name),
                                other ? d->carts[0].type : ROM_UNKNOWN,
                                other && propertiesIsSpecialCartName(d->carts[0].name), machineName);
        if (twin != CART_TWIN_NONE) {
            snprintf(errorText, sizeof(errorText), romTypeListCartTwinText(d->carts[i].type, twin),
                     romTypeToString(d->carts[i].type));
            return 0;
        }
    }
    return 1;
}

/* Builds the machine. Call it once per module, after webSetCart and webSetHardDisk. state is a
** file from webSaveState, whose disks and ROMs must exist at the same paths. state, settings
** (webSettings) and values (webValues) may be "". Returns 0 on failure and sets webError. */
EMSCRIPTEN_KEEPALIVE int webStart(const char* machineName, const char* state, int sampleRate,
                                  const char* settings, const char* values)
{
    Properties* properties;
    Machine* machine;
    int i;

    properties = propCreate(1, 0, 0, 0, "");
    langInit();
    webLanguage(english);

    webToolLoadSettings(settings);
    webValuesLoad(values);
    properties->emulation.pauseSwitch = 0;      /* as at every start of the Windows version */

    setupMixer(properties, sampleRate);
    frameBufferSetActive(frameBufferDataCreate(1024, FB_MAX_LINES, 1));
    inputEventReset();
    joystickPortSetType(0, JOYSTICK_PORT_JOYSTICK);

    actionInit(videoCreate(), properties, mixer);
    deviceInfo.video.vdpSyncMode = properties->emulation.vdpSyncMode;
    snprintf(properties->emulation.machineName, sizeof(properties->emulation.machineName), "%s", machineName);
    for (i = 0; i < 2; i++) {
        strcpy(properties->media.carts[i].fileName, deviceInfo.carts[i].inserted ? deviceInfo.carts[i].name : "");
    }

    loadDatabases();
    boardSetDirectory("/SRAM");
    machine = loadMachine(machineName);
    if (machine == NULL) {
        snprintf(errorText, sizeof(errorText), "%s", machineName);
        return 0;
    }
    turboR = machine->cpu.hasR800;
    boardSetMachine(machine);
    boardSetYm2413Enable(properties->sound.chip.enableYM2413);
    boardSetY8950Enable(properties->sound.chip.enableY8950);
    boardSetMoonsoundEnable(properties->sound.chip.enableMoonsound);
    boardSetDeviceFilesHandler(onDeviceFiles);
    if (!checkCartTwins(machineName)) {
        return 0;
    }
    webRewindReset();
    if (!boardRunBegin(machine, &deviceInfo, mixer, state[0] ? (char*)state : NULL,
                       emulatorLogFrequencyToHz(properties->emulation.speed),
                       webRewindPeriod(), webRewindSnapshots(), onSync)) {
        snprintf(errorText, sizeof(errorText), "%s",
                 boardGetMissingFileCount() > 0 ? boardGetMissingFile(0) : machineName);
        boardRunEnd(0);
        return 0;
    }
    for (i = 0; i < 2; i++) {
        strcpy(properties->media.disks[i].fileName, deviceInfo.disks[i].inserted ? deviceInfo.disks[i].name : "");
    }
    inSlice  = 0;       /* boardRunBegin has already called onSync once */
    boardOn  = 1;
    runState = EMU_RUNNING;
    webValuesApply();
    webRunState();
    return 1;
}

EMSCRIPTEN_KEEPALIVE const char* webError(void) { return errorText; }

/* Runs until webAudio contains at least the given number of stereo frames. Returns the number
** it contains, which can be lower when the machine makes no sound for one second. */
EMSCRIPTEN_KEEPALIVE UInt32 webRun(UInt32 frames)
{
    int limit = 1000 / SLICE_MS;    /* slices, at most one second of board time */

    if ((runState != EMU_RUNNING || webRewindHeld()) && audioFrames < frames) {
        memset(audio + audioFrames * 2, 0, (frames - audioFrames) * 4);
        audioFrames = frames;
    }
    while (audioFrames < frames && limit-- > 0) {
        boardRunSlice();
        mixerSync(mixer);
    }
    return audioFrames;
}

EMSCRIPTEN_KEEPALIVE Int16* webAudio(void)      { return audio; }
EMSCRIPTEN_KEEPALIVE void   webAudioClear(void) { audioFrames = 0; }
/* code is an EC_* value of InputEvent.h. */
EMSCRIPTEN_KEEPALIVE void webKey(int code, int down)
{
    if (code > 0 && code < EC_KEYCOUNT) {
        eventMap[code] = down;
    }
}

/* webLamps bits of all accesses since its last call, because an access can end between calls. */
static int accessed;

void __real_boardSetFdcActive(void);
void __wrap_boardSetFdcActive(void)
{
    accessed |= 4;
    __real_boardSetFdcActive();
}

void __real_boardSetHddSdActive(void);
void __wrap_boardSetHddSdActive(void)
{
    accessed |= 8;
    __real_boardSetHddSdActive();
}

/* IDE drives do not call boardSetHddSdActive. */
DSKE __real_diskReadSector(int driveId, UInt8* buffer, int sector, int side, int track, int density, int* sectorSize);
DSKE __wrap_diskReadSector(int driveId, UInt8* buffer, int sector, int side, int track, int density, int* sectorSize)
{
    if (driveId >= MAX_FDC_COUNT) accessed |= 8;
    return __real_diskReadSector(driveId, buffer, sector, side, track, density, sectorSize);
}

UInt8 __real_diskWriteSector(int driveId, UInt8* buffer, int sector, int side, int track, int density);
UInt8 __wrap_diskWriteSector(int driveId, UInt8* buffer, int sector, int side, int track, int density)
{
    if (webReplaying()) return 1;
    if (driveId >= MAX_FDC_COUNT) accessed |= 8;
    return __real_diskWriteSector(driveId, buffer, sector, side, track, density);
}

/* A rewind replay does not repeat disk writes, because the drive may contain another disk by then. */
UInt8 __real_diskWrite(int driveId, UInt8* buffer, int sector);
UInt8 __wrap_diskWrite(int driveId, UInt8* buffer, int sector)
{
    return webReplaying() ? 1 : __real_diskWrite(driveId, buffer, sector);
}

int __real__diskWrite2(int driveId, UInt8* buffer, int sector, int numSectors);
int __wrap__diskWrite2(int driveId, UInt8* buffer, int sector, int numSectors)
{
    return webReplaying() ? 1 : __real__diskWrite2(driveId, buffer, sector, numSectors);
}

/* Returns the lamps lit since the last call: 1 CAPS, 2 KANA, 4 FDD, 8 HDD, 16 PAUSE, 32 turbo R,
** 64 cassette. page/leds.js uses the same bits. */
EMSCRIPTEN_KEEPALIVE int webLamps(void)
{
    int lamps = accessed | (ledGetCapslock() ? 1 : 0) | (ledGetKana() ? 2 : 0) |
                (ledGetFdd1() || ledGetFdd2() ? 4 : 0) | (ledGetPause() ? 16 : 0) | (ledGetTurboR() ? 32 : 0) |
                (ledGetCas() ? 64 : 0);

    accessed = 0;
    /* The BIOS patches and the tape code only turn these lamps on. */
    PatchDiskSetBusy(0, 0);
    PatchDiskSetBusy(1, 0);
    ledSetCas(0);
    return lamps;
}

EMSCRIPTEN_KEEPALIVE int webTurboR(void) { return turboR; }

EMSCRIPTEN_KEEPALIVE int webDrives(void)
{
    int drives = 0;

    while (drives < 2 && boardDriveAttached(drives)) drives++;
    return drives;
}

/* Stops the machine, which writes its save files to the base directory. */
EMSCRIPTEN_KEEPALIVE void webStop(void)
{
    if (boardOn) {
        boardOn  = 0;
        runState = EMU_STOPPED;
        boardRunEnd(1);
        ledSetAll(0);
        accessed = 0;
    }
}

EMSCRIPTEN_KEEPALIVE void webKeysUp(void) { inputEventReset(); }
