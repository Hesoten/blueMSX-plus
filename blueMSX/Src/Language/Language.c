/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Language/Language.c,v $
**
** $Revision: 1.99 $
**
** $Date: 2009-04-04 20:57:19 $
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
#include "Language.h"
#include "LanguageStrings.h"
#include "ArchThread.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "LanguageEnglish.h"
#include "LanguageSwedish.h"
#include "LanguageSpannish.h"
#include "LanguageJapanese.h"
#include "LanguageKorean.h"
#include "LanguagePortuguese.h"
#include "LanguageFrench.h"
#include "LanguageDutch.h"
#include "LanguageItalian.h"
#include "LanguageFinnish.h"
#include "LanguageGerman.h"
#include "LanguagePolish.h"
#include "LanguageCatalan.h"
#include "LanguageRussian.h"
#include "LanguageChineseSimplified.h"
#include "LanguageChineseTraditional.h"
 
static LanguageStrings langEnglish;
static LanguageStrings langSwedish;
static LanguageStrings langSpanish;
static LanguageStrings langJapanese;
static LanguageStrings langKorean;
static LanguageStrings langPortuguese;
static LanguageStrings langRussian;
static LanguageStrings langFrench;
static LanguageStrings langDutch;
static LanguageStrings langItalian;
static LanguageStrings langFinnish;
static LanguageStrings langGerman;
static LanguageStrings langPolish;
static LanguageStrings langCatalan;
static LanguageStrings langChineseSimplified;
static LanguageStrings langChineseTraditional;

static LanguageStrings* lsSelected;
static ARCH_THREAD_LOCAL int englishOnThisThread;
static EmuLanguageType  lType = EMU_LANG_UNKNOWN;

typedef struct {
    EmuLanguageType type;
    char            english[32];
    char*           (*translation)();
} LanguageInfo;

static LanguageInfo languageInfo[] = {
    { EMU_LANG_CATALAN,     "Catalan",             langLangCatalan },
    { EMU_LANG_CHINESESIMP, "Chinese Simplified",  langLangChineseSimplified },
    { EMU_LANG_CHINESETRAD, "Chinese Traditional", langLangChineseTraditional },
    { EMU_LANG_DUTCH,       "Dutch",               langLangDutch },
    { EMU_LANG_ENGLISH,     "English",             langLangEnglish },
    { EMU_LANG_FINNISH,     "Finnish",             langLangFinnish },
    { EMU_LANG_FRENCH,      "French",              langLangFrench },
    { EMU_LANG_GERMAN,      "German",              langLangGerman },
    { EMU_LANG_ITALIAN,     "Italian",             langLangItalian },
    { EMU_LANG_JAPANESE,    "Japanese",            langLangJapanese },
    { EMU_LANG_KOREAN,      "Korean",              langLangKorean },
    { EMU_LANG_POLISH,      "Polish",              langLangPolish },
    { EMU_LANG_PORTUGUESE,  "Portuguese",          langLangPortuguese },
    { EMU_LANG_RUSSIAN,     "Russian",             langLangRussian },
    { EMU_LANG_SPANISH,     "Spanish",             langLangSpanish },
    { EMU_LANG_SWEDISH,     "Swedish",             langLangSwedish },
    { EMU_LANG_UNKNOWN,     "",                    langTextUnknown }
};

EmuLanguageType langFromName(char* name, int translate) {
    int i;
    for (i = 0; languageInfo[i].type != EMU_LANG_UNKNOWN; i++) {
        if (translate) {
            if (0 == strcmp(name, languageInfo[i].translation())) {
                break;
            }
        }
        else {
            if (0 == strcmp(name, languageInfo[i].english)) {
                break;
            }
        }
    }
    return languageInfo[i].type;
}


const char* langToName(EmuLanguageType languageType, int translate) {
    int i;
    for (i = 0; languageInfo[i].type != EMU_LANG_UNKNOWN; i++) {
        if (languageInfo[i].type == languageType) {
            break;
        }
    }
    if (translate) {
        return languageInfo[i].translation();
    }
    return languageInfo[i].english;
}

EmuLanguageType langGetType(int i) {
    return languageInfo[i].type;
}

void langInit() {
    langInitEnglish(&langEnglish);

    langInitEnglish(&langSwedish);
    langInitSwedish(&langSwedish);
    
    langInitEnglish(&langSpanish);
    langInitSpanish(&langSpanish);
    
    langInitEnglish(&langJapanese);
    langInitJapanese(&langJapanese);
    
    langInitEnglish(&langKorean);
    langInitKorean(&langKorean);
    
    langInitEnglish(&langPortuguese);
    langInitPortuguese(&langPortuguese);
    
    langInitEnglish(&langRussian);
    langInitRussian(&langRussian);

    langInitEnglish(&langFrench);
    langInitFrench(&langFrench);
    
    langInitEnglish(&langDutch);
    langInitDutch(&langDutch);
    
    langInitEnglish(&langItalian);
    langInitItalian(&langItalian);
    
    langInitEnglish(&langFinnish);
    langInitFinnish(&langFinnish);
    
    langInitEnglish(&langGerman);
    langInitGerman(&langGerman);

    langInitEnglish(&langPolish);
    langInitPolish(&langPolish);

    langInitEnglish(&langCatalan);
    langInitCatalan(&langCatalan);

    langInitEnglish(&langChineseSimplified);
    langInitChineseSimplified(&langChineseSimplified);

    langInitEnglish(&langChineseTraditional);
    langInitChineseTraditional(&langChineseTraditional);
    
    lsSelected = &langEnglish;
}

EmuLanguageType langGetLanguage() {
    return lType;
}

int langSetLanguage(EmuLanguageType languageType) {
    switch (languageType) {
    case EMU_LANG_ENGLISH:
        lsSelected = &langEnglish;
        break;
    case EMU_LANG_SWEDISH:
        lsSelected = &langSwedish;
        break;
    case EMU_LANG_SPANISH:
        lsSelected = &langSpanish;
        break;
    case EMU_LANG_JAPANESE:
        lsSelected = &langJapanese;
        break;
    case EMU_LANG_KOREAN:
        lsSelected = &langKorean;
        break;
    case EMU_LANG_PORTUGUESE:
        lsSelected = &langPortuguese;
        break;
    case EMU_LANG_RUSSIAN:
        lsSelected = &langRussian;
        break;
    case EMU_LANG_FRENCH:
        lsSelected = &langFrench;
        break;
    case EMU_LANG_DUTCH:
        lsSelected = &langDutch;
        break;
    case EMU_LANG_ITALIAN:
        lsSelected = &langItalian;
        break;
    case EMU_LANG_FINNISH:
        lsSelected = &langFinnish;
        break;
    case EMU_LANG_GERMAN:
        lsSelected = &langGerman;
        break;

    case EMU_LANG_POLISH:
        lsSelected = &langPolish;
        break;

    case EMU_LANG_CHINESESIMP:
        lsSelected = &langChineseSimplified;
        break;

    case EMU_LANG_CHINESETRAD:
        lsSelected = &langChineseTraditional;
        break;

    case EMU_LANG_CATALAN:
        lsSelected = &langCatalan;
        break;

    default:
        return 0;
    }
    
    lType = languageType;

    return 1;
}

void langUseEnglishOnThisThread(int english) {
    englishOnThisThread = english;
}

/* The language lines below read the selected language, or English while
** langUseEnglishOnThisThread is on for the calling thread. */
#define ls (englishOnThisThread ? &langEnglish : lsSelected)


//----------------------
// Language lines
//----------------------

char* langLangCatalan() { return ls->langCatalan; }
char* langLangChineseSimplified() { return ls->langChineseSimplified; }
char* langLangChineseTraditional() { return ls->langChineseTraditional; }
char* langLangDutch() { return ls->langDutch; }
char* langLangEnglish() { return ls->langEnglish; }
char* langLangFinnish() { return ls->langFinnish; }
char* langLangFrench() { return ls->langFrench; }
char* langLangGerman() { return ls->langGerman; }
char* langLangItalian() { return ls->langItalian; }
char* langLangJapanese() { return ls->langJapanese; }
char* langLangKorean() { return ls->langKorean; }
char* langLangPolish() { return ls->langPolish; }
char* langLangPortuguese() { return ls->langPortuguese; }
char* langLangRussian() { return ls->langRussian; }
char* langLangSpanish() { return ls->langSpanish; }
char* langLangSwedish() { return ls->langSwedish; }


//----------------------
// Generic lines
//----------------------

char* langTextDevice() { return ls->textDevice; }
char* langTextFilename() { return ls->textFilename; }
char* langTextFile() { return ls->textFile; }
char* langTextNone() { return ls->textNone; }
char* langTextUnknown() { return ls->textUnknown; }


//----------------------
// Warning and Error lines
//----------------------

char* langWarningTitle() { return ls->warningTitle; }
char* langWarningDiscardChanges()  {return ls->warningDiscardChanges; }
char* langWarningOverwriteFile() { return ls->warningOverwriteFile; }
char* langWarningStateOldFormat() { return ls->warningStateOldFormat; }
char* langErrorTitle() { return ls->errorTitle; }
char* langErrorEnterFullscreen() { return ls->errorEnterFullscreen; }
char* langErrorDirectXFailed() { return ls->errorDirectXFailed; }
char* langErrorNoRomInZip() { return ls->errorNoRomInZip; }
char* langErrorNoDskInZip() { return ls->errorNoDskInZip; }
char* langErrorCreateDiskImage() { return ls->errorCreateDiskImage; }
char* langErrorCreateTapeImage() { return ls->errorCreateTapeImage; }
char* langErrorNoCasInZip() { return ls->errorNoCasInZip; }
char* langErrorUnknownFileType() { return ls->errorUnknownFileType; }
char* langErrorCartV9968WithV9990() { return ls->errorCartV9968WithV9990; }
char* langErrorCartTwice() { return ls->errorCartTwice; }
char* langErrorCartTwiceEthernet() { return ls->errorCartTwiceEthernet; }
char* langErrorCartTwiceSaveFile() { return ls->errorCartTwiceSaveFile; }
char* langErrorCartBuiltIn() { return ls->errorCartBuiltIn; }
char* langErrorCartBuiltInRemoved() { return ls->errorCartBuiltInRemoved; }
char* langErrorDirDiskTooLarge() { return ls->errorDirDiskTooLarge; }
char* langErrorDirDiskOnline() { return ls->errorDirDiskOnline; }
char* langErrorDirDiskSubdirs() { return ls->errorDirDiskSubdirs; }
char* langErrorDirDiskUnreadable() { return ls->errorDirDiskUnreadable; }
char* langDlgDirWriteSummary() { return ls->dlgDirWriteSummary; }
char* langDlgDirWriteMass() { return ls->dlgDirWriteMass; }
char* langDlgDirWriteApply() { return ls->dlgDirWriteApply; }
char* langDlgDirWriteDiscard() { return ls->dlgDirWriteDiscard; }
char* langDlgDirWriteDiscardSure() { return ls->dlgDirWriteDiscardSure; }
char* langErrorDirWriteInvalid() { return ls->errorDirWriteInvalid; }
char* langErrorDirWriteFailed() { return ls->errorDirWriteFailed; }
char* langErrorDirWriteHost() { return ls->errorDirWriteHost; }
char* langInfoDirWriteState() { return ls->infoDirWriteState; }
char* langInfoDirMemory() { return ls->infoDirMemory; }
char* langErrorNoHelp() { return ls->errorNoHelp; }
char* langErrorStartEmu() { return ls->errorStartEmu; }
char* langErrorStartEmuNoMachine()          { return ls->errorStartEmuNoMachine; }
char* langErrorStartEmuMachinesDirMissing() { return ls->errorStartEmuMachinesDirMissing; }
char* langErrorStartEmuUseOwnMachinesDir() { return ls->errorStartEmuUseOwnMachinesDir; }
char* langErrorStartEmuMachineNotFound()    { return ls->errorStartEmuMachineNotFound; }
char* langErrorStartEmuConfigInvalid()      { return ls->errorStartEmuConfigInvalid; }
char* langErrorMissingFiles() { return ls->errorMissingFiles; }
char* langErrorSharedRomsFailed() { return ls->errorSharedRomsFailed; }
char* langErrorFileUnusable() { return ls->errorFileUnusable; }
char* langErrorFlashInvalid()      { return ls->errorFlashInvalid; }
char* langErrorFlashSramSize()     { return ls->errorFlashSramSize; }
char* langErrorFlashUnreadable()   { return ls->errorFlashUnreadable; }
char* langErrorFlashNotKept()      { return ls->errorFlashNotKept; }
char* langErrorFlashFixFile()      { return ls->errorFlashFixFile; }
char* langErrorFlashFixInUse()     { return ls->errorFlashFixInUse; }
char* langErrorFlashUnwritable()   { return ls->errorFlashUnwritable; }
char* langErrorFlashFixWritable()  { return ls->errorFlashFixWritable; }
char* langErrorPortableReadonly()  {return ls->errorPortableReadonly; }
char* langErrorMidiOpenFailed()    { return ls->errorMidiOpenFailed; }
char* langInfoColorDepth()                 { return ls->infoColorDepth; }
char* langInfoTitle()                      { return ls->infoTitle; }
char* langInfoGameReaderNoDll()            { return ls->infoGameReaderNoDll; }
char* langInfoGameReaderNoDevice()         { return ls->infoGameReaderNoDevice; }
char* langDlgGameReaderGetDll()            { return ls->dlgGameReaderGetDll; }
char* langDlgGameReaderWebDumper()         { return ls->dlgGameReaderWebDumper; }
char* langErrorKeyboardThemeMissing()      { return ls->errorKeyboardThemeMissing; }
char* langErrorMixerThemeMissing()         { return ls->errorMixerThemeMissing; }
char* langErrorRecorderTitle()             { return ls->errorRecorderTitle; }
char* langErrorRecorderSaveReplay()        { return ls->errorRecorderSaveReplay; }
char* langErrorRecorderReplayMissing()     { return ls->errorRecorderReplayMissing; }
char* langErrorRecorderRequiresDX12()      { return ls->errorRecorderRequiresDX12; }
char* langErrorRecorderRequiresDX12Title() { return ls->errorRecorderRequiresDX12Title; }
char* langInfoRecorderComplete()           { return ls->infoRecorderComplete; }
char* langInfoToastSaved()                 { return ls->infoToastSaved; }
char* langInfoToastAlreadyRecording()      { return ls->infoToastAlreadyRecording; }
char* langErrorRecorderStopped()           { return ls->errorRecorderStopped; }
char* langInfoRecorderNothingSaved()       { return ls->infoRecorderNothingSaved; }
char* langErrorRecorderStillSaving()       { return ls->errorRecorderStillSaving; }
char* langInfoToastMouseConnected()        { return ls->infoToastMouseConnected; }
char* langInfoToastMouseDisconnected()     { return ls->infoToastMouseDisconnected; }
char* langPropControlsMouseSens()          { return ls->propControlsMouseSens; }
char* langDlgRecorderPickTitle()       { return ls->dlgRecorderPickTitle; }
char* langDlgRecorderPickSourceCap()   { return ls->dlgRecorderPickSourceCap; }
char* langDlgRecorderPickOutputMp4()   { return ls->dlgRecorderPickOutputMp4; }
char* langMenuFileRecordVideo()        { return ls->menuFileRecordVideo; }
char* langMenuFileStopRecordVideo()    { return ls->menuFileStopRecordVideo; }
char* langShortcutRecordVideoStart()   { return ls->shortcutRecordVideoStart; }
char* langShortcutRecordVideoStartAs() { return ls->shortcutRecordVideoStartAs; }
char* langShortcutRecordVideoStop()    { return ls->shortcutRecordVideoStop; }
char* langShortcutRecordVideoToggle()  { return ls->shortcutRecordVideoToggle; }
char* langShortcutAudioCaptureAs()     { return ls->shortcutAudioCaptureAs; }
char* langShortcutVideoRecordAs()      { return ls->shortcutVideoRecordAs; }
char* langShortcutScreenshotAs()       { return ls->shortcutScreenshotAs; }

char* langPropCapture()                { return ls->propCapture; }
char* langPropCaptureAudioGB()         { return ls->propCaptureAudioGB; }
char* langPropCaptureVideoGB()         { return ls->propCaptureVideoGB; }
char* langPropCaptureScreenshotGB()    { return ls->propCaptureScreenshotGB; }
char* langPropCaptureReplayGB()        { return ls->propCaptureReplayGB; }
char* langPropCaptureSaveDir()         { return ls->propCaptureSaveDir; }
char* langPropCaptureFormat()          { return ls->propCaptureFormat; }
char* langPropCaptureCodec()           { return ls->propCaptureCodec; }
char* langPropCaptureAutoName()        { return ls->propCaptureAutoName; }
char* langPropCapturePromptName()      { return ls->propCapturePromptName; }
char* langPropCaptureShowToast()       { return ls->propCaptureShowToast; }
char* langPropCaptureSpeed()           { return ls->propCaptureSpeed; }
char* langPropCaptureSpeedShown()      { return ls->propCaptureSpeedShown; }
char* langPropCaptureSpeedNormal()     { return ls->propCaptureSpeedNormal; }


//----------------------
// File related lines
//----------------------

char* langFileRom() { return ls->fileRom; }
char* langFileAll() { return ls->fileAll; }
char* langFileCpuState() { return ls->fileCpuState; }
char* langFileVideoCapture() { return ls->fileVideoCapture; }
char* langFileDisk() { return ls->fileDisk; }
char* langFileCas() { return ls->fileCas; }
char* langFileAvi() { return ls->fileAvi; }


//----------------------
// Menu related lines
//----------------------

char* langMenuNoRecentFiles() { return ls->menuNoRecentFiles; }
char* langMenuInsert() { return ls->menuInsert; }
char* langMenuEject() { return ls->menuEject; }

char* langMenuCartGameReader() { return ls->menuCartGameReader; }
char* langMenuCartIde() { return ls->menuCartIde; }
char* langMenuCartBeerIde() { return ls->menuCartBeerIde; }
char* langMenuCartGIde() { return ls->menuCartGIde; }
char* langMenuCartSunriseIde() { return ls->menuCartSunriseIde; }
char* langMenuCartScsi() { return ls->menuCartScsi; }
char* langMenuCartMegaSCSI() { return ls->menuCartMegaSCSI; }
char* langMenuCartWaveSCSI() { return ls->menuCartWaveSCSI; }
char* langMenuCartGoudaSCSI() { return ls->menuCartGoudaSCSI; }
char* langMenuCartSCC() { return ls->menuCartSCC; }
char* langMenuCartJoyrexPsg() { return ls->menuJoyrexPsg; }
char* langMenuCartSCCPlus() { return ls->menuCartSCCPlus; }
char* langMenuCartFMPac()  { return ls->menuCartFMPac; }
char* langMenuCartPac()  { return ls->menuCartPac; }
char* langMenuCartHBI55() { return ls->menuCartHBI55; }
char* langMenuCartInsertSpecial() { return ls->menuCartInsertSpecial; }
char* langMenuCartMegaRam() { return ls->menuCartMegaRam; }
char* langMenuCartExternalRam() { return ls->menuCartExternalRam; }
char* langMenuCartEseRam() { return ls->menuCartEseRam; }
char* langMenuCartEseSCC() { return ls->menuCartEseSCC; }
char* langMenuCartMegaFlashRom() { return ls->menuCartMegaFlashRom; }
char* langMenuCartFlashCart() { return ls->menuCartFlashCart; }
char* langMenuCartSound() { return ls->menuCartSound; }
char* langMenuCartVdp() { return ls->menuCartVdp; }

char* langMenuDiskInsertNew() { return ls->menuDiskInsertNew; }
char* langMenuDiskInsertPhysical() { return ls->menuDiskInsertPhysical; }
char* langMenuDiskDirInsertCdrom() { return ls->menuDiskInsertCdrom; }
char* langMenuDiskDirInsert() { return ls->menuDiskDirInsert; }
char* langMenuDiskAutoStart() { return ls->menuDiskAutoStart; }
char* langMenuCartAutoReset() { return ls->menuCartAutoReset; }

char* langMenuCasInsertNew() { return ls->menuCasInsertNew; }
char* langMenuCasRewindAfterInsert() { return ls->menuCasRewindAfterInsert; }
char* langMenuCasSaveMonitor() { return ls->menuCasSaveMonitor; }
char* langMenuCasUseReadOnly() { return ls->menuCasUseReadOnly; }
char* langMenuCasSaveAs() { return ls->lmenuCasSaveAs; }
char* langMenuCasSetPosition() { return ls->menuCasSetPosition; }
char* langMenuCasRewind() { return ls->menuCasRewind; }

char* langMenuVideoLoad() { return ls->menuVideoLoad; }
char* langMenuVideoPlay() { return ls->menuVideoPlay; }
char* langMenuVideoRecord() { return ls->menuVideoRecord; }
char* langMenuVideoRecording() { return ls->menuVideoRecording; }
char* langMenuVideoRecAppend() { return ls->menuVideoRecAppend; }
char* langMenuVideoStop() { return ls->menuVideoStop; }
char* langMenuVideoRender() { return ls->menuVideoRender; }

char* langMenuPrnFormfeed() { return ls->menuPrnFormfeed; }

char* langMenuZoom1x() { return ls->menuZoom1x; }
char* langMenuZoom2x() { return ls->menuZoom2x; }
char* langMenuZoom3x() { return ls->menuZoom3x; }
char* langMenuZoom4x() { return ls->menuZoom4x; }
char* langMenuZoom5x() { return ls->menuZoom5x; }
char* langMenuZoom6x() { return ls->menuZoom6x; }
char* langMenuZoom7x() { return ls->menuZoom7x; }
char* langMenuZoom8x() { return ls->menuZoom8x; }
char* langMenuZoomFullscreen() { return ls->menuZoomFullscreen; }

char* langMenuPropsEmulation() { return ls->menuPropsEmulation; }
char* langMenuPropsVideo() { return ls->menuPropsVideo; }
char* langMenuPropsSound() { return ls->menuPropsSound; }
char* langMenuPropsMidi() { return ls->menuPropsMidi; }
char* langMenuPropsControls() { return ls->menuPropsControls; }
char* langMenuPropsEffects() { return ls->menuPropsEffects; }
char* langMenuPropsSettings() { return ls->menuPropsSettings; }
char* langMenuPropsFile() { return ls->menuPropsFile; }
char* langMenuPropsDisk() { return ls->menuPropsDisk; }
char* langMenuPropsLanguage() { return ls->menuPropsLanguage; }
char* langMenuPropsPorts() { return ls->menuPropsPorts; }
char* langMenuPropsCapture() { return ls->menuPropsCapture; }

char* langMenuVideoSource()        { return ls->menuVideoSource; }
char* langMenuVideoSourceDefault() { return ls->menuVideoSourceDefault; }
char* langMenuVideoChipAutodetect() { return ls->menuVideoChipAutodetect; }
char* langMenuVideoInSource() { return ls->menuVideoInSource; }
char* langMenuVideoInBitmap() { return ls->menuVideoInBitmap; }
    
char* langMenuEthInterface() { return ls->menuEthInterface; }
char* langMenuEthAcceptOthers() { return ls->menuEthAcceptOthers; }

char* langMenuHelpHelp() { return ls->menuHelpHelp; }
char* langMenuHelpAbout() { return ls->menuHelpAbout; }

char* langMenuFileCart() { return ls->menuFileCart; }
char* langMenuFileDisk() { return ls->menuFileDisk; }
char* langMenuFileCas() { return ls->menuFileCas; }
char* langMenuFilePrn() { return ls->menuFilePrn; }
char* langMenuFileLoadState() { return ls->menuFileLoadState; }
char* langMenuFileSaveState() { return ls->menuFileSaveState; }
char* langMenuFileQLoadState() { return ls->menuFileQLoadState; }
char* langMenuFileQSaveState() { return ls->menuFileQSaveState; }
char* langMenuFileCaptureAudio() { return ls->menuFileCaptureAudio; }
char* langMenuFileStopAudio() { return ls->menuFileStopAudio; }
char* langMenuFileCaptureVideo() { return ls->menuFileCaptureVideo; }
char* langMenuFileScreenShot() { return ls->menuFileScreenShot; }
char* langMenuFileExit() { return ls->menuFileExit; }
char* langMenuFileHarddisk() { return ls->menuFileHarddisk; }
char* langMenuFileHarddiskNoPresent() { return ls->menuFileHarddiskNoPesent; }
char* langMenuFileHarddiskRemoveAll() { return ls->menuFileHarddiskRemoveAll; }

char* langMenuRunRun() { return ls->menuRunRun; }
char* langMenuRunPause() { return ls->menuRunPause; }
char* langMenuRunStop() { return ls->menuRunStop; }
char* langMenuRunSoftReset() { return ls->menuRunSoftReset; }
char* langMenuRunHardReset() { return ls->menuRunHardReset; }
char* langMenuRunCleanReset() { return ls->menuRunCleanReset; }

char* langMenuToolsMachine() { return ls->menuToolsMachine; }
char* langMenuToolsShortcuts() { return ls->menuToolsShortcuts; }
char* langMenuToolsCtrlEditor() { return ls->menuToolsCtrlEditor; }
char* langMenuToolsMixer() { return ls->menuToolsMixer; }
char* langMenuToolsMixerDetailed() { return ls->menuToolsMixerDetailed; }
char* langMenuToolsAudioViewer() { return ls->menuToolsAudioViewer; }
char* langMenuToolsVdpViewer() { return ls->menuToolsVdpViewer; }
char* langMenuToolsControlDeck() { return ls->menuToolsControlDeck; }
char* langMenuToolsLoadMemory() { return ls->menuToolsLoadMemory; }
char* langMenuToolsAgentControl() { return ls->menuToolsAgentControl; }
char* langMenuToolsAgentActivity() { return ls->menuToolsAgentActivity; }
char* langMenuAgentOff() { return ls->menuAgentOff; }
char* langMenuAgentReadOnly() { return ls->menuAgentReadOnly; }
char* langMenuAgentFull() { return ls->menuAgentFull; }
char* langActivityTitle() { return ls->activityTitle; }
char* langActivityListening() { return ls->activityListening; }
char* langActivityNotListening() { return ls->activityNotListening; }
char* langActivityStillClosing() { return ls->activityStillClosing; }
char* langActivityNoTool() { return ls->activityNoTool; }
char* langActivityRevokedTag() { return ls->activityRevokedTag; }
char* langActivityConnected() { return ls->activityConnected; }
char* langActivityColTime() { return ls->activityColTime; }
char* langActivityColClient() { return ls->activityColClient; }
char* langActivityColOperation() { return ls->activityColOperation; }
char* langActivityColTarget() { return ls->activityColTarget; }
char* langActivityColResult() { return ls->activityColResult; }
char* langActivityFailed() { return ls->activityFailed; }
char* langActivityFailedWhy() { return ls->activityFailedWhy; }
char* langActivityWhyNoMachine() { return ls->activityWhyNoMachine; }
char* langActivityWhyNotPaused() { return ls->activityWhyNotPaused; }
char* langActivityWhyBusy() { return ls->activityWhyBusy; }
char* langActivityWhyBadAddress() { return ls->activityWhyBadAddress; }
char* langActivityWhyOutOfRange() { return ls->activityWhyOutOfRange; }
char* langActivityNotKeptSame() { return ls->activityNotKeptSame; }
char* langActivityNotKeptRom() { return ls->activityNotKeptRom; }
char* langActivityNotKeptChange() { return ls->activityNotKeptChange; }
char* langActivityWhyReadOnly() { return ls->activityWhyReadOnly; }
char* langActivityWhyCutOff() { return ls->activityWhyCutOff; }
char* langActivityWasNow() { return ls->activityWasNow; }
char* langActivityNow() { return ls->activityNow; }
char* langActivityWas() { return ls->activityWas; }
char* langActivityRefused() { return ls->activityRefused; }
char* langActivityTimedOut() { return ls->activityTimedOut; }
char* langActivityInstructions() { return ls->activityInstructions; }
char* langActivityCandidates() { return ls->activityCandidates; }
char* langActivityLeft() { return ls->activityLeft; }
char* langActivityDropped() { return ls->activityDropped; }
char* langActivityVerbRead() { return ls->activityVerbRead; }
char* langActivityVerbWrite() { return ls->activityVerbWrite; }
char* langActivityVerbRun() { return ls->activityVerbRun; }
char* langActivityVerbPause() { return ls->activityVerbPause; }
char* langActivityVerbStep() { return ls->activityVerbStep; }
char* langActivityVerbReset() { return ls->activityVerbReset; }
char* langActivityVerbBreakSet() { return ls->activityVerbBreakSet; }
char* langActivityVerbBreakClear() { return ls->activityVerbBreakClear; }
char* langActivityVerbWatchSet() { return ls->activityVerbWatchSet; }
char* langActivityVerbWatchClear() { return ls->activityVerbWatchClear; }
char* langActivityVerbHuntStart() { return ls->activityVerbHuntStart; }
char* langActivityVerbHuntRefine() { return ls->activityVerbHuntRefine; }
char* langActivityVerbHuntList() { return ls->activityVerbHuntList; }
char* langActivityVerbHuntEnd() { return ls->activityVerbHuntEnd; }
char* langActivityVerbConnect() { return ls->activityVerbConnect; }
char* langActivityVerbDisconnect() { return ls->activityVerbDisconnect; }
char* langActivityVerbRevoked() { return ls->activityVerbRevoked; }
char* langActivityVerbKeyTap() { return ls->activityVerbKeyTap; }
char* langActivityVerbLoadSymbols() { return ls->activityVerbLoadSymbols; }
char* langActivityVerbUndo() { return ls->activityVerbUndo; }
char* langActivityVerbSnapshot() { return ls->activityVerbSnapshot; }
char* langActivityVerbRegWrite() { return ls->activityVerbRegWrite; }
char* langActivityVerbBankSwitch() { return ls->activityVerbBankSwitch; }
char* langActivityVerbScreenSave() { return ls->activityVerbScreenSave; }
char* langActivityVerbType() { return ls->activityVerbType; }
char* langActivityVerbResetSoft() { return ls->activityVerbResetSoft; }
char* langActivityVerbKeyPress() { return ls->activityVerbKeyPress; }
char* langActivityVerbKeyRelease() { return ls->activityVerbKeyRelease; }
char* langActivityVerbSnapshotRestore() { return ls->activityVerbSnapshotRestore; }
char* langActivityVerbStepOver() { return ls->activityVerbStepOver; }
char* langActivityVerbStepOut() { return ls->activityVerbStepOut; }
char* langActivityVerbRunUntilStop() { return ls->activityVerbRunUntilStop; }
char* langActivityVerbBreakClearAll() { return ls->activityVerbBreakClearAll; }
char* langActivityVerbScreenText() { return ls->activityVerbScreenText; }
char* langActivityVerbSnapshotDelete() { return ls->activityVerbSnapshotDelete; }
char* langActivityVerbMemorySave() { return ls->activityVerbMemorySave; }
char* langMenuToolsDebugger() { return ls->menuToolsDebugger; }
char* langMenuToolsTrainer() { return ls->menuToolsTrainer; }
char* langMenuToolsTraceLogger() { return ls->menuToolsTraceLogger; }

char* langMenuFile() { return ls->menuFile; }
char* langMenuRun() { return ls->menuRun; }
char* langMenuWindow() { return ls->menuWindow; }
char* langMenuOptions() { return ls->menuOptions; }
char* langMenuTools() { return ls->menuTools; }
char* langMenuHelp() { return ls->menuHelp; }


//----------------------
// Dialog related lines
//----------------------

char* langDlgOK() { return ls->dlgOK; }
char* langDlgOpen() { return ls->dlgOpen; }
char* langDlgCancel() { return ls->dlgCancel; }
char* langDlgYes()    { return ls->dlgYes; }
char* langDlgNo()     { return ls->dlgNo; }
char* langDlgSave() { return ls->dlgSave; }
char* langDlgSaveAs() { return ls->dlgSaveAs; }
char* langDlgRun() { return ls->dlgRun; }
char* langDlgClose() { return ls->dlgClose; }

char* langDlgLoadRom() { return ls->dlgLoadRom; }
char* langDlgLoadDsk() { return ls->dlgLoadDsk; }
char* langDlgLoadCas() { return ls->dlgLoadCas; }
char* langDlgLoadRomDskCas() { return ls->dlgLoadRomDskCas; }
char* langDlgLoadRomDesc() { return ls->dlgLoadRomDesc; }
char* langDlgLoadDskDesc() { return ls->dlgLoadDskDesc; }
char* langDlgLoadCasDesc() { return ls->dlgLoadCasDesc; }
char* langDlgLoadRomDskCasDesc() { return ls->dlgLoadRomDskCasDesc; }
char* langDlgLoadState() { return ls->dlgLoadState; }
char* langDlgLoadVideoCapture() { return ls->dlgLoadVideoCapture; }
char* langDlgSaveState() { return ls->dlgSaveState; }
char* langDlgSaveCassette() { return ls->dlgSaveCassette; }
char* langDlgSaveVideoClipAs() { return ls->dlgSaveVideoClipAs; }
char* langDlgSaveCaptureAudio() { return ls->dlgSaveCaptureAudio; }
char* langDlgSaveCaptureVideo() { return ls->dlgSaveCaptureVideo; }
char* langDlgSaveCaptureReplay() { return ls->dlgSaveCaptureReplay; }
char* langDlgSaveCaptureScreenshot() { return ls->dlgSaveCaptureScreenshot; }
char* langDlgAmountCompleted() { return ls->dlgAmountCompleted; }
char* langDlgInsertRom1() { return ls->dlgInsertRom1; }
char* langDlgInsertRom2() { return ls->dlgInsertRom2; }
char* langDlgInsertDiskA() { return ls->dlgInsertDiskA; }
char* langDlgInsertDiskB() { return ls->dlgInsertDiskB; }
char* langDlgInsertHarddisk() { return ls->dlgInsertHarddisk; }
char* langDlgInsertCas() { return ls->dlgInsertCas; }
char* langDlgCreateCas() { return ls->dlgCreateCas; }
char* langDlgRomType() { return ls->dlgRomType; }
char* langDlgDiskSize() { return ls->dlgDiskSize; }

char* langDlgTapeTitle() { return ls->dlgTapeTitle; }
char* langDlgTapeFrameText() { return ls->dlgTapeFrameText; }
char* langDlgTapeCurrentPos() { return ls->dlgTapeCurrentPos; }
char* langDlgTapeTotalTime() { return ls->dlgTapeTotalTime; }
char* langDlgTapeSetPosText() { return ls->dlgTapeSetPosText; }
char* langDlgTapeCustom() { return ls->dlgTapeCustom; }
char* langDlgTabPosition() { return ls->dlgTabPosition; }
char* langDlgTabType() { return ls->dlgTabType; }
char* langDlgTabFilename() { return ls->dlgTabFilename; }
char* langDlgZipReset() { return ls->dlgZipReset; }

char* langDlgPhysDriveTitle() { return ls->dlgPhysDriveTitle; }
char* langDlgPhysDriveChoose() { return ls->dlgPhysDriveChoose; }
char* langDlgPhysDriveNone() { return ls->dlgPhysDriveNone; }
char* langDlgPhysDriveWarning() { return ls->dlgPhysDriveWarning; }
char* langDlgPhysDriveNoWarning() { return ls->dlgPhysDriveNoWarning; }
char* langDlgPhysDriveContinue() { return ls->dlgPhysDriveContinue; }
char* langDlgPhysDriveInUse() { return ls->dlgPhysDriveInUse; }
char* langDlgPhysDriveFailed() { return ls->dlgPhysDriveFailed; }
char* langInfoRewindNoMedium() { return ls->infoRewindNoMedium; }
char* langInfoRewindNoNetwork() { return ls->infoRewindNoNetwork; }

char* langDlgAboutTitle() { return ls->dlgAboutTitle; }

char* langDlgLangLangText() { return ls->dlgLangLangText; }
char* langDlgLangTitle() { return ls->dlgLangLangTitle; }

char* langDlgAboutAbout() { return ls->dlgAboutAbout; }
char* langDlgAboutVersion() { return ls->dlgAboutVersion; }
char* langDlgAboutBuildNumber() { return ls->dlgAboutBuildNumber; }
char* langDlgAboutBuildDate() { return ls->dlgAboutBuildDate; }
char* langDlgAboutForkNote() { return ls->dlgAboutForkNote; }
char* langDlgAboutOrigDevel() { return ls->dlgAboutOrigDevel; }
char* langDlgAboutCbios() { return ls->dlgAboutCbios; }
char* langDlgAboutCreat() { return ls->dlgAboutCreat; }
char* langDlgAboutDevel() { return ls->dlgAboutDevel; }
char* langDlgAboutThanks() { return ls->dlgAboutThanks; }
char* langDlgAboutLisence() { return ls->dlgAboutLisence; }


//----------------------
// Properties related lines
//----------------------

char* langPropTitle() { return ls->propTitle; }
char* langPropEmulation() { return ls->propEmulation; }
char* langPropD3D() { return ls->propD3D; }
char* langPropVideo() { return ls->propVideo; }
char* langPropSound() { return ls->propSound; }
char* langPropControls() { return ls->propControls; }
char* langPropPerformance() { return ls->propPerformance; }
char* langPropEffects() { return ls->propEffects; }
char* langPropSettings() { return ls->propSettings; }
char* langPropFile()  { return ls->propFile; }
char* langPropDisk()  { return ls->propDisk; }
char* langPropPorts() { return ls->propPorts; }
char* langPropMidi()  { return ls->propMidi; }

char* langPropEmuGeneralGB() { return ls->propEmuGeneralGB; }
char* langPropEmuFamilyText() { return ls->propEmuFamilyText; }
char* langPropEmuMemoryGB() { return ls->propEmuMemoryGB; }
char* langPropEmuRamSizeText() { return ls->propEmuRamSizeText; }
char* langPropEmuVramSizeText() { return ls->propEmuVramSizeText; }
char* langPropEmuSpeedGB() { return ls->propEmuSpeedGB; }
char* langPropEmuSpeedText() { return ls->propEmuSpeedText; }
char* langPropEmuVdpCmdSpeedText() { return ls->propEmuVdpCmdSpeedText; }
char* langPropEmuFrontSwitchGB() { return ls->propEmuFrontSwitchGB; }
char* langPropEmuFrontSwitch() { return ls->propEmuFrontSwitch; }
char* langPropEmuBoostText() { return ls->propEmuBoostText; }
char* langPropEmuFdcTiming() { return ls->propEmuFdcTiming; }
char* langPropEmuCasBoost() { return ls->propEmuCasBoost; }
char* langPropEmuHddSdBoost() { return ls->propEmuHddSdBoost; }
char* langPropEmuReversePlay() { return ls->propEmuReversePlay; }
char* langPropEmuNoSpriteLimits() { return ls->propEmuNoSpriteLimits; }
char* langPropEnableMsxKeyboardQuirk() { return ls->propEnableMsxKeyboardQuirk; }
char* langPropEmuPauseSwitch() { return ls->propEmuPauseSwitch; }
char* langPropEmuAudioSwitch() { return ls->propEmuAudioSwitch; }
char* langPropVideoFreqText() { return ls->propVideoFreqText; }
char* langPropVideoFreqAuto() { return ls->propVideoFreqAuto; }
char* langPropSndOversampleText() { return ls->propSndOversampleText; }
char* langPropSndOpllAnalogText()       { return ls->propSndOpllAnalogText; }
char* langPropSndOpllAnalogLpfText()    { return ls->propSndOpllAnalogLpfText; }
char* langEnumOpllFilterOff()           { return ls->enumOpllFilterOff; }
char* langEnumOpllFilterBright()        { return ls->enumOpllFilterBright; }
char* langEnumOpllFilterClear()         { return ls->enumOpllFilterClear; }
char* langEnumOpllFilterStandard()      { return ls->enumOpllFilterStandard; }
char* langEnumOpllFilterSoft()          { return ls->enumOpllFilterSoft; }
char* langEnumOpllFilterMellow()        { return ls->enumOpllFilterMellow; }
char* langEnumOpllFilterCustom()        { return ls->enumOpllFilterCustom; }
char* langPropSndYkInGB() { return ls->propSndYkInGB; }
char* langPropSndMidiInGB() { return ls->propSndMidiInGB; }
char* langPropSndMidiOutGB() { return ls->propSndMidiOutGB; }
char* langPropSndMidiChannel() { return ls->propSndMidiChannel; }
char* langPropSndMidiAll() { return ls->propSndMidiAll; }

char* langPropMonMonGB() { return ls->propMonMonGB; }
char* langPropMonTypeText() { return ls->propMonTypeText; }
char* langPropMonEmuText() { return ls->propMonEmuText; }
char* langPropVideoTypeText() { return ls->propVideoTypeText; }
char* langPropMonHorizStretch() { return ls->propMonHorizStretch; }
char* langPropMonVertStretch() { return ls->propMonVertStretch; }
char* langPropMonDeInterlace() { return ls->propMonDeInterlace; }
char* langPropMonBlendFrames() { return ls->propBlendFrames; }
char* langPropMonBrightness() { return ls->propMonBrightness; }
char* langPropMonContrast() { return ls->propMonContrast; }
char* langPropMonSaturation() { return ls->propMonSaturation; }
char* langPropMonGamma() { return ls->propMonGamma; }
char* langPropMonScanlines() { return ls->propMonScanlines; }
char* langPropMonScanlinesBright() { return ls->propMonScanlinesBright; }
char* langPropMonScanlinesBrightAuto() { return ls->propMonScanlinesBrightAuto; }
char* langPropMonScanlinesShape() { return ls->propMonScanlinesShape; }
char* langPropMonScanlinesDepth() { return ls->propMonScanlinesDepth; }
char* langPropMonScanlinesSharpness() { return ls->propMonScanlinesSharpness; }
char* langEnumScanShapeGentle() { return ls->enumScanShapeGentle; }
char* langEnumScanShapeStandard() { return ls->enumScanShapeStandard; }
char* langEnumScanShapeSharp() { return ls->enumScanShapeSharp; }
char* langEnumScanShapeTrinitron() { return ls->enumScanShapeTrinitron; }
char* langEnumScanShapeCustom() { return ls->enumScanShapeCustom; }
char* langPropMonHdrEnable() { return ls->propMonHdrEnable; }
char* langPropMonHdrPaperWhite() { return ls->propMonHdrPaperWhite; }
char* langPropMonHdrSystemMode() { return ls->propMonHdrSystemMode; }
char* langPropMonHdrRestartHint() { return ls->propMonHdrRestartHint; }
char* langPropMonHdrRecord() { return ls->propMonHdrRecord; }
char* langPropMonColorGhosting() { return ls->propMonColorGhosting; }
char* langPropMonEffectsGB() { return ls->propMonEffectsGB; }

char* langPropPerfVideoDrvGB() { return ls->propPerfVideoDrvGB; }
char* langPropPerfVideoDispDrvText() { return ls->propPerfVideoDispDrvText; }
char* langPropPerfFrameSkipText() { return ls->propPerfFrameSkipText; }
char* langPropPerfAudioDrvGB() { return ls->propPerfAudioDrvGB; }
char* langPropPerfAudioDrvText() { return ls->propPerfAudioDrvText; }
char* langPropPerfAudioBufSzText() { return ls->propPerfAudioBufSzText; }
char* langPropPerfAudioBufSzActualFmt() { return ls->propPerfAudioBufSzActualFmt; }
char* langPropPerfEmuGB() { return ls->propPerfEmuGB; }
char* langPropPerfSyncModeText() { return ls->propPerfSyncModeText; }
char* langPropFullscreenResText() { return ls->propFullscreenResText; }

char* langPropSndChipEmuGB() { return ls->propSndChipEmuGB; }
char* langPropSndMsxMusic() { return ls->propSndMsxMusic; }
char* langPropSndMsxAudio() { return ls->propSndMsxAudio; }
char* langPropSndMoonsound() { return ls->propSndMoonsound; }
char* langPropSndMt32ToGm() { return ls->propSndMt32ToGm; }
char* langPropSoundChipsActive() { return ls->propSoundChipsActive; }
char* langPropSoundChipsHint() { return ls->propSoundChipsHint; }
char* langPropSoundChipsYm2413GB() { return ls->propSoundChipsYm2413GB; }
char* langPropSoundChipsY8950GB() { return ls->propSoundChipsY8950GB; }

char* langPropPortsLptGB() { return ls->propPortsLptGB; }
char* langPropPortsComGB() { return ls->propPortsComGB; }
char* langPropPortsLptText() { return ls->propPortsLptText; }
char* langPropPortsCom1Text() { return ls->propPortsCom1Text; }
char* langPropPortsNone() { return ls->propPortsNone; }
char* langPropPortsSimplCovox() { return ls->propPortsSimplCovox; }
char* langPropPortsFile() { return ls->propPortsFile; }
char* langPropPortsComFile()  { return ls->propPortsComFile; }
char* langPropPortsOpenLogFile() { return ls->propPortsOpenLogFile; }
char* langPropPortsEmulateMsxPrn() { return ls->propPortsEmulateMsxPrn; }

char* langPropSetFileHistoryGB() { return ls->propSetFileHistoryGB; }
char* langPropSetFileHistorySize() { return ls->propSetFileHistorySize; }
char* langPropSetFileHistoryClear() { return ls->propSetFileHistoryClear; }
char* langPropFileTypes() { return ls->propFileTypes; }
char* langPropOpenDefaultApps() { return ls->propOpenDefaultApps; }
char* langPropWindowsEnvGB() { return ls->propWindowsEnvGB; }
char* langPropScreenSaver() { return ls->propSetScreenSaver; }
char* langPropPriorityBoost() { return ls->propPriorityBoost; }
char* langPropScreenshotPng() { return ls->propScreenshotPng; }
char* langPropEjectMediaOnExit() { return ls->propEjectMediaOnExit; }
char* langPropClearFileHistory() { return ls->propClearHistory; }
char* langPropOpenRomGB() { return ls->propOpenRomGB; }
char* langPropDefaultRomType() { return ls->propDefaultRomType; }
char* langPropGuessRomType() { return ls->propGuessRomType; }

char* langPropSettDefSlotGB() { return ls->propSettDefSlotGB; }
char* langPropSettDefSlots() { return ls->propSettDefSlots; }
char* langPropSettDefSlot() { return ls->propSettDefSlot; }
char* langPropSettDefDrives() { return ls->propSettDefDrives; }
char* langPropSettDefDrive() { return ls->propSettDefDrive; }

char* langPropThemeGB() { return ls->propThemeGB; }
char* langPropTheme() { return ls->propTheme; }
char* langPropThemeNone() { return ls->propThemeNone; }
char* langPropMenuBar() { return ls->propMenuBar; }
char* langPropMenuBarAlways() { return ls->propMenuBarAlways; }
char* langPropMenuBarHover() { return ls->propMenuBarHover; }
char* langPropMenuBarHidden() { return ls->propMenuBarHidden; }
char* langSysMenuShowMenuBar() { return ls->sysMenuShowMenuBar; }

char* langPropCdromGB() { return ls->propCdromGB; }
char* langPropCdromMethod() { return ls->propCdromMethod; }
char* langPropCdromMethodNone() { return ls->propCdromMethodNone; }
char* langPropCdromMethodIoctl() { return ls->propCdromMethodIoctl; }
char* langPropCdromMethodAspi() { return ls->propCdromMethodAspi; }
char* langPropCdromDrive() { return ls->propCdromDrive; }

//----------------------
// Dropdown related lines
//----------------------

char* langEnumVideoMonColor() { return ls->enumVideoMonColor; }
char* langEnumVideoMonGrey() { return ls->enumVideoMonGrey; }
char* langEnumVideoMonGreen() { return ls->enumVideoMonGreen; }
char* langEnumVideoMonAmber() { return ls->enumVideoMonAmber; }

char* langEnumVideoTypePAL() { return ls->enumVideoTypePAL; }
char* langEnumVideoTypeNTSC() { return ls->enumVideoTypeNTSC; }

char* langEnumVideoEmuNone() { return ls->enumVideoEmuNone; }
char* langEnumVideoEmuYc() { return ls->enumVideoEmuYc; }
char* langEnumVideoEmuMonitor() { return ls->enumVideoEmuMonitor; }
char* langEnumVideoEmuYcBlur() { return ls->enumVideoEmuYcBlur; }
char* langEnumVideoEmuComp() { return ls->enumVideoEmuComp; }
char* langEnumVideoEmuCompBlur() { return ls->enumVideoEmuCompBlur; }
char* langEnumVideoEmuScale2x() { return ls->enumVideoEmuScale2x; }
char* langEnumVideoEmuHq2x() { return ls->enumVideoEmuHq2x; }


char* langEnumVideoDrvDirectDrawHW() { return ls->enumVideoDrvDirectDrawHW; }
char* langEnumVideoDrvDirectDraw() { return ls->enumVideoDrvDirectDraw; }
char* langEnumVideoDrvGDI() { return ls->enumVideoDrvGDI; }
char* langEnumVideoDrvD3D() { return ls->enumVideoDrvD3D; }

char* langEnumVideoFrameskip0() { return ls->enumVideoFrameskip0; }
char* langEnumVideoFrameskip1() { return ls->enumVideoFrameskip1; }
char* langEnumVideoFrameskip2() { return ls->enumVideoFrameskip2; }
char* langEnumVideoFrameskip3() { return ls->enumVideoFrameskip3; }
char* langEnumVideoFrameskip4() { return ls->enumVideoFrameskip4; }
char* langEnumVideoFrameskip5() { return ls->enumVideoFrameskip5; }

char* langEnumD3DARAuto() { return ls->enumD3DARAuto; }
char* langEnumD3DARStretch() { return ls->enumD3DARStretch; }
char* langEnumD3DARPAL() { return ls->enumD3DARPAL; }
char* langEnumD3DARNTSC() { return ls->enumD3DARNTSC; }
char* langEnumD3DAR11() { return ls->enumD3DAR11; }

char* langEnumD3DScaleNearest() { return ls->enumD3DScaleNearest; }
char* langEnumD3DScaleBilinear() { return ls->enumD3DScaleBilinear; }
char* langEnumD3DScaleSharp() { return ls->enumD3DScaleSharp; }
char* langEnumD3DScalePrescaled() { return ls->enumD3DScalePrescaled; }

char* langEnumD3DCropNone() { return ls->enumD3DCropNone; }
char* langEnumD3DCropMSX1() { return ls->enumD3DCropMSX1; }
char* langEnumD3DCropMSX1Plus8() { return ls->enumD3DCropMSX1Plus8; }
char* langEnumD3DCropMSX2() { return ls->enumD3DCropMSX2; }
char* langEnumD3DCropMSX2Plus8() { return ls->enumD3DCropMSX2Plus8; }
char* langEnumD3DCropCustom() { return ls->enumD3DCropCustom; }

char* langPropD3DParametersGB() { return ls->propD3DParametersGB; }
char* langPropD3DAspectRatioText() { return ls->propD3DAspectRatioText; }
char* langPropD3DScalingFilterText() { return ls->propD3DScalingFilterText; }
char* langPropD3DExtendBorderColorText() { return ls->propD3DExtendBorderColorText; }

char* langpropD3DCroppingGB() { return ls->propD3DCroppingGB; }
char* langpropD3DCroppingTypeText() { return ls->propD3DCroppingTypeText; }
char* langpropD3DCroppingLeftText() { return ls->propD3DCroppingLeftText; }
char* langpropD3DCroppingRightText() { return ls->propD3DCroppingRightText; }
char* langpropD3DCroppingTopText() { return ls->propD3DCroppingTopText; }
char* langpropD3DCroppingBottomText() { return ls->propD3DCroppingBottomText; }

char* langEnumSoundDrvNone()    { return ls->enumSoundDrvNone; }
char* langEnumSoundDrvWMM()     { return ls->enumSoundDrvWMM; }
char* langEnumSoundDrvDirectX() { return ls->enumSoundDrvDirectX; }
char* langEnumSoundDrvWasapi()  { return ls->enumSoundDrvWasapi; }

char* langEnumEmuSync1ms() { return ls->enumEmuSync1ms; }
char* langEnumEmuSyncAuto() { return ls->enumEmuSyncAuto; }
char* langEnumEmuSyncNone() { return ls->enumEmuSyncNone; }
char* langEnumEmuSyncVblank() { return ls->enumEmuSyncVblank; }
char* langEnumEmuAsyncVblank() { return ls->enumEmuAsyncVblank; }

char* langEnumControlsJoyNone() { return ls->enumControlsJoyNone; }
char* langEnumControlsJoyMouse() { return ls->enumControlsJoyMouse; }
char* langEnumControlsJoyTetrisDongle() { return ls->enumControlsJoyTetris2Dongle; }
char* langEnumControlsJoyMagicKeyDongle() { return ls->enumControlsJoyTMagicKeyDongle; }
char* langEnumControlsJoy2Button() { return ls->enumControlsJoy2Button; }
char* langEnumControlsJoyGunStick() { return ls->enumControlsJoyGunstick; }
char* langEnumControlsJoyAsciiLaser() { return ls->enumControlsJoyAsciiLaser; }
char* langEnumControlsJoyArkanoidPad() { return ls->enumControlsArkanoidPad; }
char* langEnumControlsJoyColeco() { return ls->enumControlsJoyColeco; }
    
char* langEnumDiskMsx35Dbl9Sect() { return ls->enumDiskMsx35Dbl9Sect; }
char* langEnumDiskMsx35Dbl8Sect() { return ls->enumDiskMsx35Dbl8Sect; }
char* langEnumDiskMsx35Sgl9Sect() { return ls->enumDiskMsx35Sgl9Sect; }
char* langEnumDiskMsx35Sgl8Sect() { return ls->enumDiskMsx35Sgl8Sect; }
char* langEnumDiskSvi525Dbl() { return ls->enumDiskSvi525Dbl; }
char* langEnumDiskSvi525Sgl() { return ls->enumDiskSvi525Sgl; }
char* langEnumDiskSf3Sgl() { return ls->enumDiskSf3Sgl; }
char* langEnumDiskSize() { return ls->enumDiskSize; }
char* langEnumDiskFormat() { return ls->enumDiskFormat; }
char* langEnumDiskFormatUnformatted(void) { return ls->enumDiskFormatUnformatted; }


//----------------------
// Configuration related lines
//----------------------

char* langDlgSavePreview() { return ls->dlgSavePreview; }
char* langDlgSaveDate() { return ls->dlgSaveDate; }

char* langDlgRenderVideoCapture() { return ls->dlgRenderVideoCapture; }

char* langConfTitle() { return ls->confTitle; }
char* langConfConfigText() { return ls->confConfigText; }
char* langConfSlotLayout() { return ls->confSlotLayout; }
char* langConfMemory() { return ls->confMemory; }
char* langConfChipEmulation() { return ls->confChipEmulation; }
char* langConfChipExtras() { return ls->confChipExtras; }

char* langConfOpenRom() { return ls->confOpenRom; }
char* langConfSaveTitle() { return ls->confSaveTitle; }
char* langConfSaveText() { return ls->confSaveText; }
char* langConfSaveAsTitle() { return ls->confSaveAsTitle; }
char* langConfSaveAsMachineName() { return ls->confSaveAsMachineName; }
char* langConfDiscardTitle() { return ls->confDiscardTitle; }
char* langConfExitSaveTitle() { return ls->confExitSaveTitle; }
char* langConfExitSaveText() { return ls->confExitSaveText; }

char* langConfSlotLayoutGB() { return ls->confSlotLayoutGB; }
char* langConfSlotExtSlotGB() { return ls->confSlotExtSlotGB; }
char* langConfBoardGB() { return ls->confBoardGB; }
char* langConfBoardText() { return ls->confBoardText; }
char* langConfSlotPrimary() { return ls->confSlotPrimary; }
char* langConfSlotExpanded() { return ls->confSlotExpanded; }

char* langConfCartridge() { return ls->confSlotCart; }
char* langConfSlot() { return ls->confSlot; }
char* langConfSubslot() { return ls->confSubslot; }

char* langConfMemAdd() { return ls->confMemAdd; }
char* langConfMemEdit() { return ls->confMemEdit; }
char* langConfMemRemove() { return ls->confMemRemove; }
char* langConfMemSlot() { return ls->confMemSlot; }
char* langConfMemAddress() { return ls->confMemAddresss; }
char* langConfMemType() { return ls->confMemType; }
char* langConfMemRomImage() { return ls->confMemRomImage; }

char* langConfChipVideoGB() { return ls->confChipVideoGB; }
char* langConfChipVideoChip() { return ls->confChipVideoChip; }
char* langConfChipVideoRam() { return ls->confChipVideoRam; }
char* langConfChipSoundGB() { return ls->confChipSoundGB; }
char* langConfChipPsgStereoText() { return ls->confChipPsgStereoText; }

char* langConfCmosGB() { return ls->confCmosGB; }
char* langConfCmosEnableText() { return ls->confCmosEnable; }
char* langConfCmosBatteryText() { return ls->confCmosBattery; }

char* langConfChipCpuFreqGB() { return ls->confCpuFreqGB; }
char* langConfChipZ80FreqText() { return ls->confZ80FreqText; }
char* langConfChipR800FreqText() { return ls->confR800FreqText; }
char* langConfChipFdcGB() { return ls->confFdcGB; }
char* langConfChipFdcNumDrivesText() { return ls->confCFdcNumDrivesText; }

char* langConfEditMemTitle() { return ls->confEditMemTitle; }
char* langConfEditMemGB() { return ls->confEditMemGB; }
char* langConfEditMemType() { return ls->confEditMemType; }
char* langConfEditMemFile() { return ls->confEditMemFile; }
char* langConfEditMemAddress() { return ls->confEditMemAddress; }
char* langConfEditMemSize() { return ls->confEditMemSize; }
char* langConfEditMemSlot() { return ls->confEditMemSlot; }


//----------------------
// Shortcut lines
//----------------------

char* langShortcutKey() { return ls->shortcutKey; }
char* langShortcutDescription() { return ls->shortcutDescription; }

char* langShortcutSaveConfig() { return ls->shortcutSaveConfig; }
char* langShortcutOverwriteConfig() { return ls->shortcutOverwriteConfig; }
char* langShortcutCreateConfig() { return ls->shortcutCreateConfig; }
char* langShortcutExitConfig() { return ls->shortcutExitConfig; }
char* langShortcutDiscardConfig() { return ls->shortcutDiscardConfig; }
char* langShortcutSaveConfigAs() { return ls->shortcutSaveConfigAs; }
char* langShortcutConfigName() { return ls->shortcutConfigName; }
char* langShortcutNewProfile() { return ls->shortcutNewProfile; }
char* langShortcutConfigTitle() { return ls->shortcutConfigTitle; }
char* langShortcutAssign() { return ls->shortcutAssign; }
char* langShortcutPressText() { return ls->shortcutPressText; }
char* langShortcutHotkeyHint() { return ls->shortcutHotkeyHint; }
char* langKeyboardMappedHint() { return ls->keyboardMappedHint; }
char* langShortcutTooltipAlsoBound() { return ls->shortcutTooltipAlsoBound; }
char* langKeyboardKeyFormat() { return ls->keyboardKeyFormat; }
char* langKeyconfigResetTab() { return ls->keyconfigResetTab; }
char* langShortcutScheme() { return ls->shortcutScheme; }
char* langShortcutCartInsert1() { return ls->shortcutCartInsert1; }
char* langShortcutCartRemove1() { return ls->shortcutCartRemove1; }
char* langShortcutCartInsert2() { return ls->shortcutCartInsert2; }
char* langShortcutCartRemove2() { return ls->shortcutCartRemove2; }
char* langShortcutCartSpecialMenu1() { return ls->shortcutSpecialMenu1; }
char* langShortcutCartSpecialMenu2() { return ls->shortcutSpecialMenu2; }
char* langShortcutCartAutoReset() { return ls->shortcutCartAutoReset; }
char* langShortcutDiskInsertA() { return ls->shortcutDiskInsertA; }
char* langShortcutDiskDirInsertA() { return ls->shortcutDiskDirInsertA; }
char* langShortcutDiskRemoveA() { return ls->shortcutDiskRemoveA; }
char* langShortcutDiskChangeA() { return ls->shortcutDiskChangeA; }
char* langShortcutDiskAutoResetA() { return ls->shortcutDiskAutoResetA; }
char* langShortcutDiskInsertB() { return ls->shortcutDiskInsertB; }
char* langShortcutDiskDirInsertB() { return ls->shortcutDiskDirInsertB; }
char* langShortcutDiskRemoveB() { return ls->shortcutDiskRemoveB; }
char* langShortcutCasInsert() { return ls->shortcutCasInsert; }
char* langShortcutCasEject() { return ls->shortcutCasEject; }
char* langShortcutCasAutorewind() { return ls->shortcutCasAutorewind; }
char* langShortcutCasReadOnly() { return ls->shortcutCasReadOnly; }
char* langShortcutCasSetPosition() { return ls->shortcutCasSetPosition; }
char* langShortcutCasRewind() { return ls->shortcutCasRewind; }
char* langShortcutCasSave() { return ls->shortcutCasSave; }
char* langShortcutPrnFormFeed() { return ls->shortcutPrnFormFeed; }
char* langShortcutCpuStateLoad() { return ls->shortcutCpuStateLoad; }
char* langShortcutCpuStateSave() { return ls->shortcutCpuStateSave; }
char* langShortcutCpuStateQload() { return ls->shortcutCpuStateQload; }
char* langShortcutCpuStateQsave() { return ls->shortcutCpuStateQsave; }
char* langShortcutCpuStateQsaveUndo() { return ls->shortcutCpuStateQsaveUndo; }
char* langShortcutAudioCapture() { return ls->shortcutAudioCapture; }
char* langShortcutScreenshotOrig() { return ls->shortcutScreenshotOrig; }
char* langShortcutScreenshotSmall() { return ls->shortcutScreenshotSmall; }
char* langShortcutScreenshotLarge() { return ls->shortcutScreenshotLarge; }
char* langShortcutQuit() { return ls->shortcutQuit; }
char* langShortcutRunPause() { return ls->shortcutRunPause; }
char* langShortcutStop() { return ls->shortcutStop; }
char* langShortcutResetHard() { return ls->shortcutResetHard; }
char* langShortcutResetSoft() { return ls->shortcutResetSoft; }
char* langShortcutResetClean() { return ls->shortcutResetClean; }
char* langShortcutSize1x() { return ls->shortcutSize1x; }
char* langShortcutSize2x() { return ls->shortcutSize2x; }
char* langShortcutSize3x() { return ls->shortcutSize3x; }
char* langShortcutSize4x() { return ls->shortcutSize4x; }
char* langShortcutSize5x() { return ls->shortcutSize5x; }
char* langShortcutSize6x() { return ls->shortcutSize6x; }
char* langShortcutSize7x() { return ls->shortcutSize7x; }
char* langShortcutSize8x() { return ls->shortcutSize8x; }
char* langShortcutSizeFullscreen() { return ls->shortcutSizeFullscreen; }
char* langShortcutSizeMinimized() { return ls->shortcutSizeMinimized; }
char* langShortcutToggleFullscren() { return ls->shortcutToggleFullscren; }
char* langShortcutMenuBarToggle() { return ls->shortcutMenuBarToggle; }
char* langShortcutVolumeIncrease() { return ls->shortcutVolumeIncrease; }
char* langShortcutVolumeDecrease() { return ls->shortcutVolumeDecrease; }
char* langShortcutVolumeMute() { return ls->shortcutVolumeMute; }
char* langShortcutVolumeStereo() { return ls->shortcutVolumeStereo; }
char* langShortcutYm2413BackendCycle() { return ls->shortcutYm2413BackendCycle; }
char* langShortcutY8950BackendCycle() { return ls->shortcutY8950BackendCycle; }
char* langShortcutSwitchMsxAudio() { return ls->shortcutSwitchMsxAudio; }
char* langShortcutSwitchFront() { return ls->shortcutSwitchFront; }
char* langShortcutSwitchPause() { return ls->shortcutSwitchPause; }
char* langShortcutToggleMouseLock() { return ls->shortcutToggleMouseLock; }
char* langShortcutEmuSpeedMax() { return ls->shortcutEmuSpeedMax; }
char* langShortcutEmuPlayReverse() { return ls->shortcutEmuPlayReverse; }
char* langShortcutEmuFrameAdvance() { return ls->shortcutEmuFrameAdvance; }
char* langShortcutEmuAdvanceToChange() { return ls->shortcutEmuAdvanceToChange; }
char* langShortcutEmuBackFrame() { return ls->shortcutEmuBackFrame; }
char* langShortcutEmuBackToChange() { return ls->shortcutEmuBackToChange; }
char* langShortcutEmuSpeedMaxToggle() { return ls->shortcutEmuSpeedToggle; }
char* langShortcutEmuSpeedNormal() { return ls->shortcutEmuSpeedNormal; }
char* langShortcutEmuSpeedInc() { return ls->shortcutEmuSpeedInc; }
char* langShortcutEmuSpeedDec() { return ls->shortcutEmuSpeedDec; }
char* langShortcutThemeSwitch() { return ls->shortcutThemeSwitch; }
char* langShortcutShowEmuProp() { return ls->shortcutShowEmuProp; }
char* langShortcutShowVideoProp() { return ls->shortcutShowVideoProp; }
char* langShortcutShowAudioProp() { return ls->shortcutShowAudioProp; }
char* langShortcutShowCtrlProp() { return ls->shortcutShowCtrlProp; }
char* langShortcutShowEffectsProp() { return ls->shortcutShowEffectsProp; }
char* langShortcutShowSettProp() { return ls->shortcutShowSettProp; }
char* langShortcutShowPorts() { return ls->shortcutShowPorts; }
char* langShortcutShowLanguage() { return ls->shortcutShowLanguage; }
char* langShortcutShowMachines() { return ls->shortcutShowMachines; }
char* langShortcutShowShortcuts() { return ls->shortcutShowShortcuts; }
char* langShortcutShowKeyboard() { return ls->shortcutShowKeyboard; }
char* langShortcutShowMixer() { return ls->shortcutShowMixer; }
char* langShortcutShowDebugger() { return ls->shortcutShowDebugger; }
char* langShortcutShowTrainer() { return ls->shortcutShowTrainer; }
char* langShortcutShowHelp() { return ls->shortcutShowHelp; }
char* langShortcutShowAbout() { return ls->shortcutShowAbout; }
char* langShortcutShowFiles() { return ls->shortcutShowFiles; }
char* langShortcutToggleSpriteEnable() { return ls->shortcutToggleSpriteEnable; }
char* langShortcutToggleFdcTiming() { return ls->shortcutToggleFdcTiming; }
char* langShortcutToggleHddSdBoost() { return ls->shortcutToggleHddSdBoost; }
char* langShortcutToggleNoSpriteLimits() { return ls->shortcutToggleNoSpriteLimits; }
char* langShortcutEnableMsxKeyboardQuirk() { return ls->shortcutEnableMsxKeyboardQuirk; }
char* langShortcutToggleCpuTrace() { return ls->shortcutToggleCpuTrace; }
char* langShortcutVideoLoad() { return ls->shortcutVideoLoad; }
char* langShortcutVideoPlay() { return ls->shortcutVideoPlay; }
char* langShortcutVideoRecord() { return ls->shortcutVideoRecord; }
char* langShortcutVideoStop() { return ls->shortcutVideoStop; }
char* langShortcutVideoRender() { return ls->shortcutVideoRender; }


//----------------------
// Keyboard config lines
//----------------------

char* langKeyconfigSelectedKey() { return ls->keyconfigSelectedKey; }
char* langKeyconfigMappedTo() { return ls->keyconfigMappedTo; }
char* langKeyconfigMappingScheme() { return ls->keyconfigMappingScheme; }


//----------------------
// Rom type lines
//----------------------

char* langRomTypeStandard() { return ls->romTypeStandard; }
char* langRomTypeMsxdos2() { return "MSXDOS 2"; }
char* langRomTypeKonamiScc() { return "Konami SCC"; }
char* langRomTypeManbow2() { return "Manbow 2"; }
char* langRomTypeMegaFlashRomScc() { return "MegaFlashROM SCC"; }
char* langRomTypeKonami() { return "Konami"; }
char* langRomTypeAscii8() { return "ASCII 8"; }
char* langRomTypeAscii16() { return "ASCII 16"; }
char* langRomTypeGameMaster2() { return "Game Master 2 (SRAM)"; }
char* langRomTypeAscii8Sram() { return "ASCII 8 (SRAM)"; }
char* langRomTypeAscii16Sram() { return "ASCII 16 (2kB SRAM)"; }
char* langRomTypeAscii16Sram8() { return "ASCII 16 (8kB SRAM)"; }
char* langRomTypeRtype() { return "R-Type"; }
char* langRomTypeCrossblaim() { return "Cross Blaim"; }
char* langRomTypeHarryFox() { return "Harry Fox"; }
char* langRomTypeMajutsushi() { return "Konami Majutsushi"; }
char* langRomTypeZenima80() { return ls->romTypeZenima80; }
char* langRomTypeZenima90() { return ls->romTypeZenima90; }
char* langRomTypeZenima126() { return ls->romTypeZenima126; }
char* langRomTypeScc() { return "SCC"; }
char* langRomTypeSccPlus() { return "SCC-I"; }
char* langRomTypeSnatcher() { return "The Snatcher"; }
char* langRomTypeSdSnatcher() { return "SD Snatcher"; }
char* langRomTypeSccMirrored() { return ls->romTypeSccMirrored; }
char* langRomTypeSccExtended() { return ls->romTypeSccExtended; }
char* langRomTypeFmpac() { return "FM-PAC (SRAM)"; }
char* langRomTypeFmpak() { return "FMPAK"; }
char* langRomTypeKonamiGeneric() { return ls->romTypeKonamiGeneric; }
char* langRomTypeSuperPierrot() { return "Super Pierrot"; }
char* langRomTypeMirrored() { return ls->romTypeMirrored; }
char* langRomTypeNormal() { return ls->romTypeNormal; }
char* langRomTypeDiskPatch() { return ls->romTypeDiskPatch; }
char* langRomTypeCasPatch() { return ls->romTypeCasPatch; }
char* langRomTypeTc8566afFdc() { return ls->romTypeTc8566afFdc; }
char* langRomTypeTc8566afTrFdc() { return ls->romTypeTc8566afTrFdc; }
char* langRomTypeMicrosolFdc() { return ls->romTypeMicrosolFdc; }
char* langRomTypeNationalFdc() { return ls->romTypeNationalFdc; }
char* langRomTypePhilipsFdc() { return ls->romTypePhilipsFdc; }
char* langRomTypeSvi707Fdc() { return ls->romTypeSvi707Fdc; }
char* langRomTypeSvi738Fdc() { return ls->romTypeSvi738Fdc; }
char* langRomTypeMappedRam() { return ls->romTypeMappedRam; }
char* langRomTypeMirroredRam1k() { return ls->romTypeMirroredRam1k; }
char* langRomTypeMirroredRam2k() { return ls->romTypeMirroredRam2k; }
char* langRomTypeNormalRam() { return ls->romTypeNormalRam; }
char* langRomTypeKanji() { return "Kanji"; }
char* langRomTypeHolyQuran() { return "Holy Quran"; }
char* langRomTypeMatsushitaSram() { return "Matsushita SRAM"; }
char* langRomTypeMatsushitaSramTurbo() { return "Matsushita SRAM - Turbo 5.37MHz"; }
char* langRomTypePanasonic8()  { return "Panasonic FM 8kB SRAM"; }
char* langRomTypePanasonicWx16() { return "Panasonic WX 16kB SRAM"; }
char* langRomTypePanasonic16() { return "Panasonic 16kB SRAM"; }
char* langRomTypePanasonic32() { return "Panasonic 32kB SRAM"; }
char* langRomTypePanasonicModem() { return "Panasonic Modem"; }
char* langRomTypeDram() { return "Panasonic DRAM"; }
char* langRomTypeBunsetsu() { return "Bunsetsu"; }
char* langRomTypeJisyo() { return "Jisyo"; }
char* langRomTypeKanji12() { return "Kanji12"; }
char* langRomTypeNationalSram() { return "National (SRAM)"; }
char* langRomTypeS1985() { return "S1985"; }
char* langRomTypeS1990() { return "S1990"; }
char* langRomTypeTurborPause() { return ls->romTypeTurborPause; }
char* langRomTypeF4deviceNormal() { return ls->romTypeF4deviceNormal; }
char* langRomTypeF4deviceInvert() { return ls->romTypeF4deviceInvert; }
char* langRomTypeMsxMidi() { return "MSX-MIDI"; }
char* langRomTypeMsxMidiExternal() { return "MSX-MIDI external"; }
char* langRomTypeTurborTimer() { return ls->romTypeTurborTimer; }
char* langRomTypeKoei() { return "Koei (SRAM)"; }
char* langRomTypeBasic() { return "Basic ROM"; }
char* langRomTypeHalnote() { return "Halnote"; }
char* langRomTypeLodeRunner() { return "Lode Runner"; }
char* langRomTypeNormal4000() { return ls->romTypeNormal4000; }
char* langRomTypeNormalC000() { return ls->romTypeNormalC000; }
char* langRomTypeKonamiSynth() { return "Konami Synthesizer"; }
char* langRomTypeKonamiKbdMast() { return "Konami Keyboard Master"; }
char* langRomTypeKonamiWordPro() { return "Konami Word Pro"; }
char* langRomTypePac() { return "PAC (SRAM)"; }
char* langRomTypeMegaRam() { return "MegaRAM"; }
char* langRomTypeMegaRam128() { return "128kB MegaRAM"; }
char* langRomTypeMegaRam256() { return "256kB MegaRAM"; }
char* langRomTypeMegaRam512() { return "512kB MegaRAM"; }
char* langRomTypeMegaRam768() { return "768kB MegaRAM"; }
char* langRomTypeMegaRam2mb() { return "2MB MegaRAM"; }
char* langRomTypeExtRam() { return ls->romTypeExtRam; }
char* langRomTypeExtRam16() { return ls->romTypeExtRam16; }
char* langRomTypeExtRam32() { return ls->romTypeExtRam32; }
char* langRomTypeExtRam48() { return ls->romTypeExtRam48; }
char* langRomTypeExtRam64() { return ls->romTypeExtRam64; }
char* langRomTypeExtRam512() { return ls->romTypeExtRam512; }
char* langRomTypeExtRam1mb() { return ls->romTypeExtRam1mb; }
char* langRomTypeExtRam2mb() { return ls->romTypeExtRam2mb; }
char* langRomTypeExtRam4mb() { return ls->romTypeExtRam4mb; }
char* langRomTypeMsxMusic() { return "MSX-MUSIC"; }
char* langRomTypeMsxAudio() { return "MSX-AUDIO"; }
char* langRomTypeY8950() { return "Y8950"; }
char* langRomTypeMoonsound() { return "MoonSound"; }
char* langRomTypeSvi328Cart() { return ls->romTypeSvi328Cart; }
char* langRomTypeSvi328Fdc() { return ls->romTypeSvi328Fdc; }
char* langRomTypeSvi328Prn() { return ls->romTypeSvi328Prn; }
char* langRomTypeSvi328Uart() { return ls->romTypeSvi328Uart; }
char* langRomTypeSvi328col80() { return ls->romTypeSvi328col80; }
char* langRomTypeSvi328RsIde() { return ls->romTypeSvi328RsIde; }
char* langRomTypeSvi727col80() { return ls->romTypeSvi727col80; }
char* langRomTypeColecoCart() { return ls->romTypeColecoCart; }
char* langRomTypeSg1000Cart() { return ls->romTypeSg1000Cart; }
char* langRomTypeSc3000Cart() { return ls->romTypeSc3000Cart; }
char* langRomTypeV9968Cart() { return ls->romTypeV9968Cart; }
char* langRomTypeY8960Cart() { return ls->romTypeY8960Cart; }
char* langRomTypeTheCastle() { return "SG-1000 The Castle"; }
char* langRomTypeSonyHbi55() { return "Sony HBI-55"; }
char* langRomTypeMsxPrinter() { return ls->romTypeMsxPrinter; }
char* langRomTypeTurborPcm() { return ls->romTypeTurborPcm; }
char* langRomTypeGameReader() { return "GameReader"; }
char* langRomTypeSunriseIde() { return "Sunrise IDE"; }
char* langRomTypeBeerIde() { return "Beer IDE"; }
char* langRomTypeGide() { return "GIDE"; }
char* langRomTypeVmx80() { return "Microsol VMX-80"; }
char* langRomTypeNms8280Digitiz() { return ls->romTypeNms8280Digitiz; }
char* langRomTypeHbiV1Digitiz() { return ls->romTypeHbiV1Digitiz; }
char* langRomTypePlayBall() { return "Sony Playball"; }
char* langRomTypeFmdas() { return "F&M Direct Assembler System"; }
char* langRomTypeSfg01() { return "Yamaha SFG-01"; }
char* langRomTypeSfg05() { return "Yamaha SFG-05"; }
char* langRomTypeObsonet() { return "Obsonet"; }
char* langRomTypeDumas() { return "Dumas"; }
char* langRomTypeNoWind() { return "NoWind USB"; }
char* langRomTypeSegaBasic() { return "Sega Basic"; }
char* langRomTypeMegaSCSI() { return "MEGA-SCSI"; }
char* langRomTypeMegaSCSI128() { return "128kb MEGA-SCSI"; }
char* langRomTypeMegaSCSI256() { return "256kb MEGA-SCSI"; }
char* langRomTypeMegaSCSI512() { return "512kb MEGA-SCSI"; }
char* langRomTypeMegaSCSI1mb() { return "1MB MEGA-SCSI"; }
char* langRomTypeEseRam() { return "Ese-RAM"; }
char* langRomTypeEseRam128() { return "128kb Ese-RAM"; }
char* langRomTypeEseRam256() { return "256kb Ese-RAM"; }
char* langRomTypeEseRam512() { return "512kb Ese-RAM"; }
char* langRomTypeEseRam1mb() { return "1MB Ese-RAM"; }
char* langRomTypeWaveSCSI() { return "WAVE-SCSI"; }
char* langRomTypeWaveSCSI128() { return "128kb WAVE-SCSI"; }
char* langRomTypeWaveSCSI256() { return "256kb WAVE-SCSI"; }
char* langRomTypeWaveSCSI512() { return "512kb WAVE-SCSI"; }
char* langRomTypeWaveSCSI1mb() { return "1MB WAVE-SCSI"; }
char* langRomTypeEseSCC() { return "Ese-SCC"; }
char* langRomTypeEseSCC128() { return "128kb Ese-SCC"; }
char* langRomTypeEseSCC256() { return "256kb Ese-SCC"; }
char* langRomTypeEseSCC512() { return "512kb Ese-SCC"; }
char* langRomTypeGoudaSCSI() { return "Gouda SCSI"; }

//----------------------
// Debug type lines
//----------------------

char* langDbgMemVisible() { return ls->dbgMemVisible; }
char* langDbgMemRamNormal() { return ls->dbgMemRamNormal; }
char* langDbgMemRamMapped() { return ls->dbgMemRamMapped; }
char* langDbgMemVram() { return "VRAM"; }
char* langDbgMemYmf278() { return ls->dbgMemYmf278; }
char* langDbgMemAy8950() { return ls->dbgMemAy8950; }
char* langDbgMemScc() { return ls->dbgMemScc; }
char* langDbgCallstack() { return ls->dbgCallstack; }
char* langDbgRegs() { return ls->dbgRegs; }
char* langDbgRegsCpu() { return ls->dbgRegsCpu; }
char* langDbgRegsYmf262() { return ls->dbgRegsYmf262; }
char* langDbgRegsYmf278() { return ls->dbgRegsYmf278; }
char* langDbgRegsAy8950() { return ls->dbgRegsAy8950; }
char* langDbgRegsYm2413() { return ls->dbgRegsYm2413; }
char* langDbgDevRamMapper() { return ls->dbgDevRamMapper; }
char* langDbgDevRam() { return ls->dbgDevRam; }
char* langDbgDevIdeBeer() { return "Beer IDE"; }
char* langDbgDevIdeGide() { return "GIDE"; }
char* langDbgDevIdeSviRs() { return "SVI-328 RS IDE"; }
char* langDbgDevScsiGouda() { return "Gouda SCSI"; }
char* langDbgDevF4Device() { return ls->dbgDevF4Device; }
char* langDbgDevFmpac() { return "FM-PAC"; }
char* langDbgDevFmpak() { return "FMPAK"; }
char* langDbgDevKanji() { return "Kanji"; }
char* langDbgDevKanji12() { return "Kanji 12"; }
char* langDbgDevKonamiKbd() { return "Konami Keyboard Master"; }
char* langDbgDevKorean80() { return ls->dbgDevKorean80; }
char* langDbgDevKorean90() { return ls->dbgDevKorean90; }
char* langDbgDevKorean128() { return ls->dbgDevKorean128; }
char* langDbgDevMegaRam() { return "Mega RAM"; }
char* langDbgDevFdcMicrosol() { return ls->dbgDevFdcMicrosol; }
char* langDbgDevMoonsound() { return "MoonSound"; }
char* langDbgDevMsxAudio() { return "MSX-AUDIO"; }
char* langDbgDevMsxAudioMidi() { return "MSX-AUDIO MIDI"; }
char* langDbgDevMsxMusic() { return "MSX-MUSIC"; }
char* langDbgDevPrinter() { return ls->dbgDevPrinter; }
char* langDbgDevRs232() { return "RS232"; }
char* langDbgDevS1990() { return "S1990"; }
char* langDbgDevSfg05() { return "Yamaha SFG-05"; }
char* langDbgDevHbi55() { return "Sony HBI-55"; }
char* langDbgDevSviFdc() { return ls->dbgDevSviFdc; }
char* langDbgDevSviPrn() { return ls->dbgDevSviPrn; }
char* langDbgDevSvi80Col() { return ls->dbgDevSvi80Col; }
char* langDbgDevPcm() { return "PCM"; }
char* langDbgDevMatsushita() { return "Matsushita"; }
char* langDbgDevS1985() { return "S1985"; }
char* langDbgDevCrtc6845() { return "CRTC6845"; }
char* langDbgDevTms9929A() { return "TMS9929A"; }
char* langDbgDevTms99x8A() { return "TMS99x8A"; }
char* langDbgDevTms9918A() { return "TMS9918A"; }
char* langDbgDevV9938() { return "V9938"; }
char* langDbgDevV9958() { return "V9958"; }
char* langDbgDevV9968() { return "V9968"; }
char* langDbgDevZ80() { return "Z80"; }
char* langDbgDevMsxMidi() { return "MSX MIDI"; }
char* langDbgDevPpi() { return "PPI"; }
char* langDbgDevRtc() { return ls->dbgDevRtc; }
char* langDbgDevTrPause() { return ls->dbgDevTrPause; }
char* langDbgDevAy8910() { return "AY8910 PSG"; }
char* langDbgDevScc() { return "SCC"; }


//----------------------
// Tool windows
//----------------------

char* langToolStr(int id) { return id >= 0 && id < TS_COUNT ? ls->tool[id] : ""; }

//----------------------
// Debug type lines
// Note: Can only be translated to european languages
//----------------------
char* langAboutScrollThanksTo() { return ls->aboutScrollThanksTo; }
char* langAboutScrollAndYou() { return ls->aboutScrollAndYou; }