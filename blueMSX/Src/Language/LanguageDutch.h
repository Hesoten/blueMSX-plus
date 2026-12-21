/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Language/LanguageDutch.h,v $
**
** $Revision: 1.61 $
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
#ifndef LANGUAGE_DUTCH_H
#define LANGUAGE_DUTCH_H

#include "LanguageStrings.h"

void langInitDutch(LanguageStrings* ls)
{
    //----------------------
    // Language lines
    //----------------------

    ls->langCatalan             = "Catalaans";
    ls->langChineseSimplified   = "Chinees Simpel";
    ls->langChineseTraditional  = "Chinees Traditioneel";
    ls->langDutch               = "Nederlands";
    ls->langEnglish             = "Engels";
    ls->langFinnish             = "Fins";
    ls->langFrench              = "Frans";
    ls->langGerman              = "Duits";
    ls->langItalian             = "Italiaans";
    ls->langJapanese            = "Japans";
    ls->langKorean              = "Koreaans";
    ls->langPolish              = "Pools";
    ls->langPortuguese          = "Portugees";
    ls->langRussian             = "Russisch";
    ls->langSpanish             = "Spaans";
    ls->langSwedish             = "Zweeds";


    //----------------------
    // Generic lines
    //----------------------

    ls->textDevice              = "Apparaat:";
    ls->textFilename            = "Bestandsnaam:";
    ls->textFile                = "Bestand";
    ls->textNone                = "Geen";
    ls->textUnknown             = "Onbekend";


    //----------------------
    // Warning and Error lines
    //----------------------

    ls->warningTitle            = "blueMSX+ - Waarschuwing";
    ls->warningDiscardChanges   = "Wilt u de wijzigingen ongedaan maken?";
    ls->warningOverwriteFile    = "Wilt u het volgende bestand overschrijven?";
    ls->warningStateOldFormat   = "Dit is een state save in oud formaat. Hervatten kan mislukken. Toch laden?";
    ls->errorTitle              = "blueMSX+ - Foutmelding";
    ls->errorEnterFullscreen    = "Het is niet gelukt om over te schakelen naar de volledige schermmodus.          \n";
    ls->errorDirectXFailed      = "Het is niet gelukt om DirectX te initialiseren. \nDe GDI wordt nu gebruikt.\nKijk de videoinstellingen na...";
    ls->errorNoRomInZip         = "Er zijn geen .ROM-bestanden gevonden in het ZIP-bestand.";
    ls->errorNoDskInZip         = "Er zijn geen .DSK-bestanden gevonden in het ZIP-bestand.";
    ls->errorCreateDiskImage    = "Kan de schijfkopie niet aanmaken.";
    ls->errorCreateTapeImage    = "Kan het cassettebestand niet aanmaken.";
    ls->errorNoCasInZip         = "Er zijn geen .CAS-bestanden gevonden in het ZIP-bestand.";
    ls->errorUnknownFileType    = "Kan het bestand niet openen: onbekend bestandstype.";
    ls->errorCartV9968WithV9990 = "De V9968-cartridge kan niet samen met een GFX9000 of Video9000 worden ingevoerd, omdat beide het beeld overnemen. Verwijder eerst de andere cartridge.";
    ls->errorCartTwice          = "De %s-cartridge kan niet in beide slots tegelijk worden ingevoerd, omdat beide dezelfde I/O-poorten zouden gebruiken. Verwijder eerst de andere cartridge.";
    ls->errorCartTwiceEthernet  = "De %s-cartridge kan niet in beide slots tegelijk worden ingevoerd, omdat beide dezelfde Ethernet-koppeling zouden gebruiken. Verwijder eerst de andere cartridge.";
    ls->errorCartTwiceSaveFile  = "De %s-cartridge kan niet in beide slots tegelijk worden ingevoerd, omdat beide hetzelfde opslagbestand zouden gebruiken. Verwijder eerst de andere cartridge.";
    ls->errorCartBuiltIn        = "Deze machine heeft %s ingebouwd; het kan niet als cartridge worden geplaatst.";
    ls->errorCartBuiltInRemoved = "Deze machine heeft %s ingebouwd; de cartridge is verwijderd.";
    ls->errorDirDiskTooLarge    = "%d bestand(en) pasten niet op de schijf en zijn weggelaten.";
    ls->errorDirDiskOnline      = "%d bestand(en) die alleen online beschikbaar zijn, zijn weggelaten. Maak ze beschikbaar op dit apparaat om ze op te nemen.";
    ls->errorDirDiskSubdirs     = "%d map(pen) zijn weggelaten omdat het gekozen formaat ze niet kan bevatten.";
    ls->errorDirDiskUnreadable  = "Het invoeren van de map is mislukt omdat deze niet kon worden gelezen:\n%s";
    ls->dlgDirWriteSummary      = "De MSX heeft de inhoud van deze map gewijzigd:\n%s\n\nNieuwe bestanden: %d\nGewijzigde bestanden: %d\nVerwijderde bestanden (verplaatst naar .blueMSX-trash): %d\nOvergeslagen: %d\n\nDe wijzigingen naar de map schrijven?";
    ls->dlgDirWriteMass         = "De meeste bestanden zijn verwijderd. Mogelijk heeft de MSX het volume geformatteerd.";
    ls->dlgDirWriteApply        = "Schrijven";
    ls->dlgDirWriteDiscard      = "Verwerpen";
    ls->dlgDirWriteDiscardSure  = "De wijzigingen die de MSX heeft aangebracht echt verwerpen? Ze kunnen niet worden hersteld.";
    ls->errorDirWriteInvalid    = "De wijzigingen die de MSX in deze map heeft aangebracht, kunnen niet worden geschreven, omdat het bestandssysteem op de schijf (de FAT en de mappen) half geschreven of beschadigd is:\n%s\n\nAls de MSX mogelijk nog naar de schijf aan het schrijven was, kies dan Nee, wacht tot hij klaar is (de MSX-DOS-prompt of de Ok van BASIC) en probeer het opnieuw. Als de MSX de schijf heeft geformatteerd of opnieuw gepartitioneerd, kunnen de wijzigingen niet worden geschreven.\n\nDe wijzigingen verwerpen?";
    ls->errorDirWriteFailed     = "%d item(s) konden niet worden teruggeschreven. log.txt in deze map somt ze op:\n%s";
    ls->errorDirWriteHost       = "De wijzigingen van de MSX konden niet naar deze map worden geschreven:\n%s\n\nDe map is mogelijk alleen-lezen of de schijf is vol.\n\nDe wijzigingen verwerpen?";
    ls->infoDirWriteState       = "De MSX draait vanuit een opgeslagen status. Wijzigingen in deze map worden pas teruggeschreven nadat de MSX is uit- en weer ingeschakeld.";
    ls->infoDirMemory           = "Het geheugen voor de wijzigingen in de map is nu meer dan %d MB.";
    ls->errorNoHelp             = "De handleiding van blueMSX+ kon niet worden geopend.";
    ls->errorStartEmu           = "Het is niet gelukt om de MSX emulator te starten.";
    ls->errorStartEmuNoMachine           = "Er is geen MSX-machine ingesteld voor emulatie. Kies er een bij Opties -> Emulatie -> MSX-familie.";
    ls->errorStartEmuMachinesDirMissing  = "De map Machines is niet gevonden.";
    ls->errorStartEmuUseOwnMachinesDir   = "Wilt u voortaan de volgende map Machines gebruiken?";
    ls->errorStartEmuMachineNotFound     = "De geselecteerde machineconfiguratie '%s' is niet gevonden.";
    ls->errorStartEmuConfigInvalid       = "Kon config.ini van machineconfiguratie '%s' niet lezen. Het bestand is mogelijk beschadigd of afkomstig uit een niet-compatibele versie.";
    ls->errorMissingFiles       = "De volgende bestanden konden niet worden geladen:";
    ls->errorSharedRomsFailed   = "Kon niet laden uit Shared Roms:";
    ls->errorFileUnusable       = " (inhoudsafwijking)";
    ls->errorFlashInvalid       = "De opgeslagen gegevens van %s zijn beschadigd en konden niet worden geladen.";
    ls->errorFlashSramSize      = "De opgeslagen gegevens van %s hebben de verkeerde grootte en konden niet worden geladen.";
    ls->errorFlashUnreadable    = "De opgeslagen gegevens van %s konden niet worden geopend. Misschien gebruikt een ander programma ze.";
    ls->errorFlashNotKept       = "Het start wel, maar wat je opslaat blijft niet bewaard.";
    ls->errorFlashFixFile       = "Verwijder of verplaats het onderstaande bestand en start opnieuw om dit op te lossen.";
    ls->errorFlashFixInUse      = "Sluit het programma dat het onderstaande bestand gebruikt en start opnieuw om dit op te lossen.";
    ls->errorFlashUnwritable    = "De opgeslagen gegevens van %s konden niet worden geschreven.";
    ls->errorFlashFixWritable   = "Zorg dat er naar het onderstaande bestand kan worden geschreven en start opnieuw om dit op te lossen.";
    ls->errorPortableReadonly   = "Het draagbare apparaat is Alleen-Lezen";
    ls->errorMidiOpenFailed     = "Kon MIDI-apparaat '%s' niet openen. Mogelijk in gebruik door andere toepassing.";
    ls->infoTitle               = "blueMSX+ Info";
    ls->infoGameReaderNoDll     = "MSXGr.dll is nodig om de MSX Game Reader te gebruiken.\nDe originele DLL van ASCII werkt niet op het huidige Windows; installeer MSXGr-WinUSB (van Sebbeug) of gebruik de MSX Game Reader - Web Dumper (van Kunihiko Ohnaka).";
    ls->infoGameReaderNoDevice  = "Geen MSX Game Reader gevonden voor cartridgesleuf %d. Controleer of deze goed is aangesloten.";
    ls->dlgGameReaderGetDll     = "MSXGr-WinUSB downloaden";
    ls->dlgGameReaderWebDumper  = "Web Dumper openen";
    ls->infoColorDepth          = "blueMSX+ werkt het best met 16 of 32 bits kleurdiepte.";
    ls->errorKeyboardThemeMissing = "Kon het thema van de Toetsenbord-editor niet vinden.";
    ls->errorMixerThemeMissing    = "Kon het thema van de Mixer niet vinden.";
    ls->errorRecorderTitle      = "blueMSX+ - Recorder";
    ls->errorRecorderSaveReplay = "Replaybestand kon niet worden opgeslagen:\n  %s\n\nControleer of de doelmap bestaat en beschrijfbaar is.";
    ls->errorRecorderReplayMissing = "Replaybestand niet gevonden:\n  %s\n\nNeem eerst een replay op, of gebruik Laden om een bestaand .cap-bestand te kiezen.";
    ls->errorRecorderRequiresDX12   = "Schakel het videostuurprogramma over naar Direct3D 12 en start opname?";
    ls->errorRecorderRequiresDX12Title = "blueMSX+ - Videostuurprogramma wijzigen";
    ls->infoRecorderComplete    = "Videobestand opgeslagen:\n  %s";
    ls->infoToastSaved          = "Opgeslagen: %s";
    ls->infoToastAlreadyRecording   = "Opname al actief";
    ls->errorRecorderStopped        = "Video-opname gestopt door een fout";
    ls->infoRecorderNothingSaved    = "Er is niets opgenomen, dus er is geen bestand opgeslagen.";
    ls->errorRecorderStillSaving    = "De video-opname wordt nog opgeslagen, dus de replay kon niet naar video worden gerenderd.";
    ls->infoToastMouseConnected    = "PC-muis verbonden met MSX";
    ls->infoToastMouseDisconnected = "PC-muis losgekoppeld van MSX";
    ls->propControlsMouseSens      = "Gevoeligheid:";
    ls->dlgRecorderPickTitle        = "blueMSX+ - Replay naar video renderen";
    ls->dlgRecorderPickSourceCap    = "Replaybestand om te renderen (.cap):";
    ls->dlgRecorderPickOutputMp4    = "Uitvoer-videobestand (.mp4):";
    ls->menuFileRecordVideo         = "Video opnemen";
    ls->menuFileStopRecordVideo     = "Video-opname stoppen";
    ls->shortcutRecordVideoStart    = "Video opnemen: Start";
    ls->shortcutRecordVideoStartAs  = "Video opnemen: Starten als";
    ls->shortcutRecordVideoStop     = "Video opnemen: Stop";
    ls->shortcutRecordVideoToggle   = "Video opnemen: Schakelen";
    ls->shortcutAudioCaptureAs      = "Audio opnemen: Starten als";
    ls->shortcutVideoRecordAs       = "Replay: Opnemen als";
    ls->shortcutScreenshotAs        = "Schermafbeelding: Opslaan als";

    ls->propCapture                 = "Opname";
    ls->propCaptureAudioGB          = " Audio-opname ";
    ls->propCaptureVideoGB          = " Video-opname ";
    ls->propCaptureScreenshotGB     = " Schermafbeelding ";
    ls->propCaptureReplayGB         = " Replay-opname ";
    ls->propCaptureSaveDir          = "Map:";
    ls->propCaptureFormat           = "Formaat:";
    ls->propCaptureCodec            = "Codec:";
    ls->propCaptureAutoName         = "Bestandsnaam automatisch";
    ls->propCapturePromptName       = "Vraag om bestandsnaam";
    ls->propCaptureShowToast        = "Toon melding bij voltooien";
    ls->propCaptureSpeed            = "Bij andere emulatiesnelheid:";
    ls->propCaptureSpeedShown       = "Opnemen zoals getoond";
    ls->propCaptureSpeedNormal      = "Opnemen op normaal tempo";


    //----------------------
    // File related lines
    //----------------------

    ls->fileRom                 = "ROM bestand";
    ls->fileAll                 = "Alle bestanden";
    ls->fileCpuState            = "CPU-status";
    ls->fileVideoCapture        = "Videoopname";
    ls->fileDisk                = "Diskettebestand";
    ls->fileCas                 = "Cassettebestand";
    ls->fileAvi                 = "Videobestand";


    //----------------------
    // Menu related lines
    //----------------------

    ls->menuNoRecentFiles       = "- Geen recente bestanden -";
    ls->menuInsert              = "Invoeren";
    ls->menuEject               = "Uitwerpen";

    ls->menuCartGameReader      = "Game Reader";
    ls->menuCartIde             = "IDE";
    ls->menuCartBeerIde         = "Beer";
    ls->menuCartGIde            = "GIDE";
    ls->menuCartSunriseIde      = "Sunrise";  
    ls->menuCartScsi            = "SCSI";
    ls->menuCartMegaSCSI        = "MEGA-SCSI";
    ls->menuCartWaveSCSI        = "WAVE-SCSI";
    ls->menuCartGoudaSCSI       = "Gouda SCSI";
    ls->menuJoyrexPsg           = "Joyrex PSG Cartridge"; // New in 2.9
    ls->menuCartSCC             = "SCC Cartridge";
    ls->menuCartSCCPlus         = "SCC-I Cartridge";
    ls->menuCartFMPac           = "FM-PAC Cartridge";
    ls->menuCartPac             = "PAC Cartridge";
    ls->menuCartHBI55           = "Sony HBI-55 Cartridge";
    ls->menuCartInsertSpecial   = "Voer Speciale Cartridge in";
    ls->menuCartMegaRam         = "MegaRAM";
    ls->menuCartExternalRam     = "Extern RAM-geheugen";
    ls->menuCartEseRam          = "Ese-RAM";
    ls->menuCartEseSCC          = "Ese-SCC";
    ls->menuCartMegaFlashRom    = "MegaFlashROM";
    ls->menuCartFlashCart       = "Flash-cartridges";
    ls->menuCartSound           = "Geluidscartridges";
    ls->menuCartVdp             = "VDP-cartridges";

    ls->menuDiskInsertNew       = "Voer Nieuw Diskettebestand in";
    ls->menuDiskInsertPhysical  = "Voer Fysiek Station in";
    ls->menuDiskInsertCdrom     = "Voer CD-ROM in";
    ls->menuDiskDirInsert       = "Voer Map in";
    ls->menuDiskAutoStart       = "Herstart na invoeren";
    ls->menuCartAutoReset       = "Herstart na invoeren/uitwerpen";

    ls->menuCasInsertNew        = "Voer Nieuw Cassettebestand in";
    ls->menuCasRewindAfterInsert= "Terugspoelen na invoeren";
    ls->menuCasSaveMonitor      = "Meeluisteren tijdens opslaan";
    ls->menuCasUseReadOnly      = "Gebruik Cassettebestand als Alleen-Lezen";
    ls->lmenuCasSaveAs          = "Cassettebestand opslaan als...";
    ls->menuCasSetPosition      = "Bepaal positie";
    ls->menuCasRewind           = "Terugspoelen cassette";

    ls->menuVideoLoad           = "Laden...";
    ls->menuVideoPlay           = "Laatste opname afspelen";
    ls->menuVideoRecord         = "Opnemen";
    ls->menuVideoRecording      = "Bezig met opnemen";
    ls->menuVideoRecAppend      = "Opnemen (invoeren)";
    ls->menuVideoStop           = "Stoppen";
    ls->menuVideoRender         = "Maak Videobestand";

    ls->menuPrnFormfeed         = "Paginadoorvoer";

    ls->menuZoom1x              = "1x venster";
    ls->menuZoom2x              = "2x venster";
    ls->menuZoom3x              = "3x venster";
    ls->menuZoom4x              = "4x venster";
    ls->menuZoom5x              = "5x venster";
    ls->menuZoom6x              = "6x venster";
    ls->menuZoom7x              = "7x venster";
    ls->menuZoom8x              = "8x venster";
    ls->menuZoomFullscreen      = "Volledig scherm";

    ls->menuPropsEmulation      = "Emulatie";
    ls->menuPropsVideo          = "Beeld";
    ls->menuPropsSound          = "Geluid";
    ls->menuPropsMidi           = "MIDI";
    ls->menuPropsControls       = "Besturing";
    ls->menuPropsEffects        = "Effecten";               // New in 2.9
    ls->menuPropsSettings       = "Instellingen";
    ls->menuPropsFile           = "Bestand";
    ls->menuPropsDisk           = "Diskettes";
    ls->menuPropsLanguage       = "Taal";
    ls->menuPropsPorts          = "Poorten";
    ls->menuPropsCapture        = "Opname";

    ls->menuVideoSource         = "Video Uit-bron";
    ls->menuVideoSourceDefault  = "Geen Video Uit-bron verbonden";
    ls->menuVideoChipAutodetect = "Automatische detectie Videochip";
    ls->menuVideoInSource       = "Video In-bron";
    ls->menuVideoInBitmap       = "Afbeedingsbestand";

    ls->menuEthInterface        = "Ethernet koppeling";
    ls->menuEthAcceptOthers     = "Verbindingen van andere apparaten accepteren";

    ls->menuHelpHelp            = "Online handleiding";
    ls->menuHelpAbout           = "Over blueMSX+";

    ls->menuFileCart            = "Cartridgeslot";
    ls->menuFileDisk            = "Diskettestation";
    ls->menuFileCas             = "Cassette";
    ls->menuFilePrn             = "Printer";
    ls->menuFileLoadState       = "Laad CPU-status";
    ls->menuFileSaveState       = "Opslaan CPU-status";
    ls->menuFileQLoadState      = "Snel laden CPU-status";
    ls->menuFileQSaveState      = "Snel opslaan CPU-status";
    ls->menuFileCaptureAudio    = "Opslaan Geluid";
    ls->menuFileStopAudio       = "Audio stoppen";
    ls->menuFileCaptureVideo    = "Opslaan Video";
    ls->menuFileScreenShot      = "Schermafdruk maken";
    ls->menuFileExit            = "Afsluiten";

    ls->menuFileHarddisk        = "Harde schijf / SD-kaart";
    ls->menuFileHarddiskNoPesent= "Geen harde schijfcontrollers aanwezig";
    ls->menuFileHarddiskRemoveAll= "Werp alle harde schijven uit";

    ls->menuRunRun              = "Start";
    ls->menuRunPause            = "Pauze";
    ls->menuRunStop             = "Stop";
    ls->menuRunSoftReset        = "Zachte Herstart";
    ls->menuRunHardReset        = "Harde Herstart";
    ls->menuRunCleanReset       = "Algemene Herstart";

    ls->menuToolsMachine        = "Machineconfiguratie";
    ls->menuToolsShortcuts      = "Snelkoppelingen";
    ls->menuToolsCtrlEditor     = "Besturing";
    ls->menuToolsMixer          = "Geluidsmixer";
    ls->menuToolsMixerDetailed  = "Gedetailleerde geluidsmixer";
    ls->menuToolsAudioViewer    = "Audioviewer";
    ls->menuToolsVdpViewer      = "VDP-viewer";
    ls->menuToolsControlDeck    = "Emulatiebediening";
    ls->menuToolsLoadMemory     = "Laden Geheugen";
    ls->menuToolsAgentControl   = "Agentbesturing";
    ls->menuToolsAgentActivity  = "Agentactiviteit...";
    ls->menuAgentOff            = "Uit";
    ls->menuAgentReadOnly       = "Alleen-lezen";
    ls->menuAgentFull           = "Volledig";
    ls->activityTitle        = "blueMSX+ agentactiviteit";
    ls->activityListening    = "Luistert op 127.0.0.1:%d     toegang: %s";
    ls->activityNotListening = "Luistert niet. Extra, Agentbesturing, Alleen-lezen of Volledig.";
    ls->activityStillClosing = "Luistert nog niet: een verzoek van voordat Agentbesturing werd uitgezet, wordt nog afgerond. Kies zo meteen opnieuw Alleen-lezen of Volledig.";
    ls->activityNoTool       = "Er is geen tool verbonden.";
    ls->activityRevokedTag   = "afgesloten";
    ls->activityConnected    = "Verbonden: %s";
    ls->activityColTime      = "Tijd";
    ls->activityColClient    = "Client";
    ls->activityColOperation = "Bewerking";
    ls->activityColTarget    = "Doel";
    ls->activityColResult    = "Resultaat";
    ls->activityFailed       = "mislukt";
    ls->activityFailedWhy    = "mislukt (%s)";
    ls->activityWhyNoMachine = "emulator gestopt";
    ls->activityWhyNotPaused = "niet gepauzeerd";
    ls->activityWhyBusy      = "emulator bezet";
    ls->activityWhyBadAddress = "ongeldig adres";
    ls->activityWhyOutOfRange = "buiten bereik";
    ls->activityNotKeptSame  = "niet behouden (nog steeds %s)";
    ls->activityNotKeptRom   = "niet behouden: ROM (nog steeds %s)";
    ls->activityNotKeptChange = "niet behouden (%s)";
    ls->activityWhyReadOnly  = "toegang is Alleen-lezen";
    ls->activityWhyCutOff    = "verbinding afgesloten";
    ls->activityWasNow       = "was %s nu %s";
    ls->activityNow          = "nu %s";
    ls->activityWas          = "was %s";
    ls->activityRefused      = "geweigerd (%s)";
    ls->activityTimedOut     = "wachttijd verlopen";
    ls->activityInstructions = "%u instructies";
    ls->activityCandidates   = "%u kandidaten";
    ls->activityLeft         = "%u over";
    ls->activityDropped      = "Oudere regels verwijderd: %u";
    ls->activityVerbRead       = "lezen";
    ls->activityVerbWrite      = "schrijven";
    ls->activityVerbRun        = "hervatten";
    ls->activityVerbPause      = "pauzeren";
    ls->activityVerbStep       = "stap";
    ls->activityVerbReset      = "harde herstart";
    ls->activityVerbBreakSet   = "breekpunt zetten";
    ls->activityVerbBreakClear = "breekpunt wissen";
    ls->activityVerbWatchSet   = "watch zetten";
    ls->activityVerbWatchClear = "watch wissen";
    ls->activityVerbHuntStart  = "zoeken starten";
    ls->activityVerbHuntRefine = "zoeken verfijnen";
    ls->activityVerbHuntList   = "treffers tonen";
    ls->activityVerbHuntEnd    = "zoeken beëindigen";
    ls->activityVerbConnect    = "verbonden";
    ls->activityVerbDisconnect = "verbroken";
    ls->activityVerbRevoked    = "afgesloten";
    ls->activityVerbKeyTap     = "toets aantikken";
    ls->activityVerbLoadSymbols = "symbolen laden";
    ls->activityVerbUndo       = "schrijven ongedaan maken";
    ls->activityVerbSnapshot   = "snapshot maken";
    ls->activityVerbRegWrite   = "register instellen";
    ls->activityVerbBankSwitch = "bank wisselen";
    ls->activityVerbScreenSave = "schermafdruk opslaan";
    ls->activityVerbType       = "tekst typen";
    ls->activityVerbResetSoft  = "zachte herstart";
    ls->activityVerbKeyPress   = "toets indrukken";
    ls->activityVerbKeyRelease = "toets loslaten";
    ls->activityVerbSnapshotRestore = "snapshot herstellen";
    ls->activityVerbStepOver   = "step over";
    ls->activityVerbStepOut    = "step out";
    ls->activityVerbRunUntilStop = "uitvoeren tot stop";
    ls->activityVerbBreakClearAll = "alle breekpunten wissen";
    ls->activityVerbScreenText = "schermtekst lezen";
    ls->activityVerbSnapshotDelete = "snapshot verwijderen";
    ls->activityVerbMemorySave = "geheugen opslaan";
    ls->menuToolsDebugger       = "Debugger";
    ls->menuToolsTrainer        = "Trainer";
    ls->menuToolsTraceLogger    = "Trace Logger";

    ls->menuFile                = "Bestand";
    ls->menuRun                 = "Emulatie";
    ls->menuWindow              = "Scherm";
    ls->menuOptions             = "Opties";
    ls->menuTools               = "Extra";
    ls->menuHelp                = "Help";


    //----------------------
    // Dialog related lines
    //----------------------

    ls->dlgOK                   = "OK";
    ls->dlgOpen                 = "Openen";
    ls->dlgCancel               = "Annuleren";
    ls->dlgYes                  = "Ja";
    ls->dlgNo                   = "Nee";
    ls->dlgSave                 = "Opslaan";
    ls->dlgSaveAs               = "Opslaan als...";
    ls->dlgRun                  = "Start";
    ls->dlgClose                = "Afsluiten";

    ls->dlgLoadRom              = "blueMSX+ - Selecteer een ROM om te laden";
    ls->dlgLoadDsk              = "blueMSX+ - Selecteer een DSK om te laden";
    ls->dlgLoadCas              = "blueMSX+ - Selecteer een CAS om te laden";
    ls->dlgLoadRomDskCas        = "blueMSX+ - Selecteer een ROM, DSK, of CAS-bestand om te laden";
    ls->dlgLoadRomDesc          = "Selecteer een ROM om te laden:";
    ls->dlgLoadDskDesc          = "Selecteer een diskette om te laden:";
    ls->dlgLoadCasDesc          = "Selecteer een cassette om te laden:";
    ls->dlgLoadRomDskCasDesc    = "Selecteer een cartridge, diskette of cassette om te laden:";
    ls->dlgLoadState            = "Laad CPU-status";
    ls->dlgLoadVideoCapture     = "Laad Video-opname";
    ls->dlgSaveState            = "Opslaan CPU-status";
    ls->dlgSaveCassette         = "blueMSX+ - Opslaan Cassettebestand";
    ls->dlgSaveVideoClipAs      = "Videoclip opslaan als...";
    ls->dlgSaveCaptureAudio     = "Audio-opname opslaan als";
    ls->dlgSaveCaptureVideo     = "Video-opname opslaan als";
    ls->dlgSaveCaptureReplay    = "Replay opslaan als";
    ls->dlgSaveCaptureScreenshot = "Schermafbeelding opslaan als";
    ls->dlgAmountCompleted      = "Aantal gereed:";
    ls->dlgInsertRom1           = "Voer ROM-cartridge in Slot 1";
    ls->dlgInsertRom2           = "Voer ROM-cartridge in Slot 2";
    ls->dlgInsertDiskA          = "Voer diskettebestand in Station A";
    ls->dlgInsertDiskB          = "Voer diskettebestand in Station B";
    ls->dlgInsertHarddisk       = "Voer harde schijf in";
    ls->dlgInsertCas            = "Voer cassettebestand in casettespeler";
    ls->dlgCreateCas            = "Nieuw cassettebestand aanmaken";
    ls->dlgRomType              = "ROM Type:";
    ls->dlgDiskSize             = "Diskomvang:";

    ls->dlgTapeTitle            = "blueMSX+ - Cassettepositie";
    ls->dlgTapeFrameText        = "Cassettepositie";
    ls->dlgTapeCurrentPos       = "Huidige positie";
    ls->dlgTapeTotalTime        = "Totale tijd";
    ls->dlgTapeCustom           = "Laat Speciale Bestanden zien";
    ls->dlgTapeSetPosText       = "Cassettepositie:";
    ls->dlgTabPosition          = "Positie";
    ls->dlgTabType              = "Type";
    ls->dlgTabFilename          = "Bestandsnaam";
    ls->dlgZipReset             = "Herstart na invoeren";

    ls->dlgPhysDriveTitle       = "blueMSX+ - Fysiek station";
    ls->dlgPhysDriveChoose      = "Kies het verwisselbare station dat u wilt invoeren:";
    ls->dlgPhysDriveNone        = "Er is geen verwisselbaar station gevonden.";
    ls->dlgPhysDriveWarning     = "Voor directe toegang tot een fysiek station zijn beheerdersrechten nodig.\n\n"
                                  "Windows heeft geen toegang tot het station zolang het in blueMSX+ is ingevoerd. Bewerkingen vanaf de MSX, maar ook een fout in de emulator of een crash tijdens het schrijven, kunnen het bestandssysteem en de gegevens op het station beschadigen of wissen. Maak eerst een back-up van belangrijke gegevens.\n\n"
                                  "Koppel het station niet los voordat u het hebt uitgeworpen.";
    ls->dlgPhysDriveNoWarning   = "Deze waarschuwing niet meer tonen";
    ls->dlgPhysDriveContinue    = "Doorgaan";
    ls->dlgPhysDriveInUse       = "Het station is in gebruik door Windows of een ander programma. Sluit de bestanden en vensters die het gebruiken en probeer het opnieuw.";
    ls->dlgPhysDriveFailed      = "Het station kon niet worden geopend.";
    ls->infoRewindNoMedium      = "Terugspoelen is niet beschikbaar zolang er een fysiek station is ingevoerd of zolang wijzigingen die de MSX in een map heeft aangebracht nog niet naar die map zijn geschreven.";
    ls->infoRewindNoNetwork     = "Terugspoelen is niet beschikbaar terwijl het netwerk in gebruik is of vlak nadat het is gebruikt.";

    ls->dlgAboutTitle           = "Over blueMSX+";

    ls->dlgLangLangText         = "Kies de taal die blueMSX+ moet gebruiken";
    ls->dlgLangLangTitle        = "blueMSX+ - Taal";

    ls->dlgAboutAbout           = "Info\r\n===";
    ls->dlgAboutVersion         = "Versie:";
    ls->dlgAboutBuildNumber     = "Gemaakt:";
    ls->dlgAboutBuildDate       = "Datum:";
    ls->dlgAboutCreat           = "Gemaakt door Daniel Vik";
    ls->dlgAboutDevel           = "ONTWIKKELAARS\r\n==========";
    ls->dlgAboutThanks          = "MET DANK AAN\r\n=========";
    ls->dlgAboutLisence         = "LICENTIE\r\n"
                                  "======\r\n\r\n"
                                  "Deze software wordt gegeven 'as-is', zonder enige vorm van garantie. "
                                  "De auteur(s) is/zijn niet verantwoordelijk voor elke vorm van schade "
                                  "die onstaat door het gebruik van deze software.\r\n\r\n"
                                  "Bezoek www.bluemsx.com voor meer details.";

    ls->dlgSavePreview          = "Voorbeeld weergeven";
    ls->dlgSaveDate             = "Opgeslagen op:";

    ls->dlgRenderVideoCapture   = "blueMSX+ - Videoclip wordt gemaakt...";


    //----------------------
    // Properties related lines
    //----------------------

    ls->propTitle               = "blueMSX+ - Eigenschappen";
    ls->propEmulation           = "Emulatie";
    ls->propD3D                 = "Direct3D";
    ls->propVideo               = "Beeld";
    ls->propSound               = "Geluid";
    ls->propMidi                = "MIDI";
    ls->propControls            = "Besturing";
    ls->propPerformance         = "Prestaties";
    ls->propEffects             = "Effecten";             // New in 2.9
    ls->propSettings            = "Instellingen";
    ls->propFile                = "Bestand";
    ls->propDisk                = "Diskettes";
    ls->propPorts               = "Poorten";

    ls->propEmuGeneralGB        = "Algemeen ";
    ls->propEmuFamilyText       = "MSX-familie:";
    ls->propEmuMemoryGB         = "Geheugen ";
    ls->propEmuRamSizeText      = "RAM-grootte:";
    ls->propEmuVramSizeText     = "VRAM-grootte:";
    ls->propEmuSpeedGB          = "Emulatiesnelheid ";
    ls->propEmuSpeedText        = "Emulatorkern:";
    ls->propEmuVdpCmdSpeedText  = "VDP-cmd. wachttijd:";
    ls->propEmuFrontSwitchGB    = "Panasonic schakelaars ";
    ls->propEmuFrontSwitch      = " Voorpanel Schakelaar";
    ls->propEmuNoSpriteLimits   = " Sprite-limiet uitschakelen";  // New in 2.9
    ls->propEnableMsxKeyboardQuirk = " MSX-toetsenbord eigenaardigheid emuleren";  // New in 2.9
    ls->propEmuBoostText        = "Versnellen bij apparaattoegang:";
    ls->propEmuFdcTiming        = " FDD";
    ls->propEmuCasBoost         = " Cassette";
    ls->propEmuHddSdBoost       = " HDD/SD-kaart";
    ls->propEmuReversePlay      = " Achterwaarts afspelen inschakelen"; // New in 2.8.3
    ls->propEmuPauseSwitch      = " Pauze Schakelaar";
    ls->propEmuAudioSwitch      = " MSX-AUDIO cartridge Schakelaar";
    ls->propVideoFreqText       = "Videofrequentie:";
    ls->propVideoFreqAuto       = "Automatisch";
    ls->propSndOversampleText   = "Oversample:";
    ls->propSndYkInGB           = "YK-01/YK-10/YK-20 In ";
    ls->propSndMidiInGB         = "MIDI In ";
    ls->propSndMidiOutGB        = "MIDI Out ";
    ls->propSndMidiChannel      = "MIDI-kanaal:";
    ls->propSndMidiAll          = "Alle";

    ls->propMonMonGB            = "Monitor ";
    ls->propMonTypeText         = "Monitortype:";
    ls->propMonEmuText          = "Monitoremulatie:";
    ls->propVideoTypeText       = "Beeldtype:";
    ls->propMonHorizStretch     = " Horizontaal uitrekken";
    ls->propMonVertStretch      = " Verticaal uitrekken";
    ls->propMonDeInterlace      = " Deïnterlace";
    ls->propBlendFrames         = " Opeenv. frames mengen";
    ls->propMonBrightness       = "Helderheid:";
    ls->propMonContrast         = "Contrast:";
    ls->propMonSaturation       = "Verzadiging:";
    ls->propMonGamma            = "Gamma:";
    ls->propMonScanlines        = " Beeldlijnen:";
    ls->propMonScanlinesBright  = "Helderh. c.:";
    ls->propMonScanlinesBrightAuto = " Auto";
    ls->propMonScanlinesShape   = "Voorinst.:";
    ls->propMonScanlinesDepth   = "Diepte:";
    ls->propMonScanlinesSharpness = "Scherpte:";
    ls->enumScanShapeGentle     = "Zacht";
    ls->enumScanShapeStandard   = "Standaard";
    ls->enumScanShapeSharp      = "Scherp";
    ls->enumScanShapeTrinitron  = "Trinitron";
    ls->enumScanShapeCustom     = "Aangepast";
    ls->propMonHdrEnable        = "HDR";
    ls->propMonHdrPaperWhite    = "Witte helderheid:";
    ls->propMonHdrSystemMode    = "Systeem-HDR-modus:";
    ls->propMonHdrRestartHint   = "Herstart blueMSX om de HDR-moduswijziging toe te passen.";
    ls->propMonHdrRecord        = " Opnemen in HDR";
    ls->propMonColorGhosting    = " RF-modulator:";
    ls->propMonEffectsGB        = "Effecten ";

    ls->propPerfVideoDrvGB      = "Beeldinstellingen ";
    ls->propPerfVideoDispDrvText= "Stuurprogramma:";
    ls->propPerfFrameSkipText   = "Frames overslaan:";
    ls->propPerfAudioDrvGB      = "Geluidsinstellingen ";
    ls->propPerfAudioDrvText    = "Stuurprogramma:";
    ls->propPerfAudioBufSzText  = "Buffergrootte:";
    ls->propPerfAudioBufSzActualFmt = "(actuele buffer: %u ms)";
    ls->propPerfEmuGB           = "Emulatie ";
    ls->propPerfSyncModeText    = "Synchronisatiemodus";
    ls->propFullscreenResText   = "Resolutie volledig scherm:";

    ls->propSndChipEmuGB        = "Emulatie geluidschip ";
    ls->propSoundChipsActive    = "Actieve backend:";
    ls->propSoundChipsHint      = "Meerdere actieve backends maken A/B-vergelijking mogelijk.";
    ls->propSoundChipsYm2413GB  = " MSX-MUSIC backend ";
    ls->propSoundChipsY8950GB   = " MSX-AUDIO backend ";
    ls->propSndOpllAnalogText   = "Analoge filter:";
    ls->propSndOpllAnalogLpfText = "LPF afsnijding:";
    ls->enumOpllFilterOff       = "Uit";
    ls->enumOpllFilterBright    = "Helder (LPF 12 kHz)";
    ls->enumOpllFilterClear     = "Zuiver (LPF 8 kHz)";
    ls->enumOpllFilterStandard  = "Standaard (LPF 5 kHz)";
    ls->enumOpllFilterSoft      = "Zacht (LPF 3.5 kHz)";
    ls->enumOpllFilterMellow    = "Mild (LPF 2.3 kHz)";
    ls->enumOpllFilterCustom    = "Aangepast";
    ls->propSndMsxMusic         = " MSX-MUSIC";
    ls->propSndMsxAudio         = " MSX-AUDIO";
    ls->propSndMoonsound        = " MoonSound";
    ls->propSndMt32ToGm         = " Map MT-32-instrumenten naar General MIDI-indeling";

    ls->propPortsLptGB          = "Parallelle poort ";
    ls->propPortsComGB          = "Seriele poorten ";
    ls->propPortsLptText        = "Poort:";
    ls->propPortsCom1Text       = "Poort 1:";
    ls->propPortsNone           = "Geen";
    ls->propPortsSimplCovox     = "SiMPL / Covox DAC";
    ls->propPortsFile           = "Afdrukken naar bestand";
    ls->propPortsComFile        = "Stuur naar bestand";
    ls->propPortsOpenLogFile    = "Logbestand openen";
    ls->propPortsEmulateMsxPrn  = "Emulatie:";

    ls->propSetFileHistoryGB     = "Bestandsgeschiedenis ";
    ls->propSetFileHistorySize   = "Aantal bestanden in geschiedenis:";
    ls->propSetFileHistoryClear  = "Leegmaken Geschiedenis";
    ls->propFileTypes            = " .rom/.dsk/.cas/.sta registreren in \"Openen met\"";
    ls->propOpenDefaultApps      = "Windows-standaardapps openen";
    ls->propWindowsEnvGB         = "Windows Omgeving ";
    ls->propSetScreenSaver       = " Scherm aan houden tijdens blueMSX+ (geen slaap/beveiliger)";
    ls->propPriorityBoost       = " Windows game-scheduler (MMCSS) gebruiken voor emulatie";
    ls->propScreenshotPng       = " Gebruik PNG formaat in plaats van BMP bij schermafdrukken";
    ls->propEjectMediaOnExit    = " Werp alle media uit bij afsluiten";
    ls->propClearHistory         = "Weet u zeker dat u de bestandsgeschiedenis wilt wissen?";
    ls->propOpenRomGB           = "Openen ROM bestand";
    ls->propDefaultRomType      = "Standaardtype:";
    ls->propGuessRomType        = "Raden type";

    ls->propSettDefSlotGB       = "Slepen en neerzetten ";
    ls->propSettDefSlots        = "Voer cartridge in:";
    ls->propSettDefSlot         = " Slot";
    ls->propSettDefDrives       = "Voer diskette in:";
    ls->propSettDefDrive        = " Station";

    ls->propThemeGB             = "Thema ";
    ls->propTheme               = "Thema";
    ls->propThemeNone           = "Geen (alleen venster)";
    ls->propMenuBar             = "Menubalk";
    ls->propMenuBarAlways       = "Altijd zichtbaar";
    ls->propMenuBarHover        = "Zichtbaar als de aanwijzer bovenaan staat";
    ls->propMenuBarHidden       = "Verborgen";
    ls->sysMenuShowMenuBar      = "Menubalk weergeven";

    ls->propCdromGB             = "CD-ROM ";
    ls->propCdromMethod         = "Leesmethode:";
    ls->propCdromMethodNone     = "Geen";
    ls->propCdromMethodIoctl    = "IOCTL";
    ls->propCdromMethodAspi     = "ASPI";
    ls->propCdromDrive          = "Station:";

    ls->propD3DParametersGB         = "Parameters ";                // New in 2.9
    ls->propD3DAspectRatioText      = "Beeldverhouding";               // New in 2.9
    ls->propD3DScalingFilterText     = "Schaalfilter";
    ls->propD3DExtendBorderColorText    = " Randkleur uitbreiden";   // New in 2.9

    ls->propD3DCroppingGB               = "Bijsnijden ";              // New in 2.9
    ls->propD3DCroppingTypeText         = "Bijsnijdtype:";         // New in 2.9
    ls->propD3DCroppingLeftText         = "Links:";                  // New in 2.9
    ls->propD3DCroppingRightText        = "Rechts:";                 // New in 2.9
    ls->propD3DCroppingTopText          = "Boven:";                   // New in 2.9
    ls->propD3DCroppingBottomText       = "Onder:";                // New in 2.9


    //----------------------
    // Dropdown related lines
    //----------------------

    ls->enumVideoMonColor       = "Kleur";
    ls->enumVideoMonGrey        = "Zwart-Wit";
    ls->enumVideoMonGreen       = "Groen";
    ls->enumVideoMonAmber       = "Amber";

    ls->enumVideoTypePAL        = "PAL";
    ls->enumVideoTypeNTSC       = "NTSC";

    ls->enumVideoEmuNone        = "Geen";
    ls->enumVideoEmuYc          = "Y/C-kabel (Scherp)";
    ls->enumVideoEmuMonitor     = "Monitor";
    ls->enumVideoEmuYcBlur      = "Ruis Y/C-kabel (Scherp)";
    ls->enumVideoEmuComp        = "Compositie (Wazig)";
    ls->enumVideoEmuCompBlur    = "Ruis Compositie (Wazig)";
    ls->enumVideoEmuScale2x     = "Schaal 2x";
    ls->enumVideoEmuHq2x        = "Hq2x";


    ls->enumVideoDrvDirectDrawHW = "DirectDraw HW accel.";
    ls->enumVideoDrvDirectDraw  = "DirectDraw";
    ls->enumVideoDrvGDI         = "GDI";
    ls->enumVideoDrvD3D         = "Direct3D";

    ls->enumVideoFrameskip0     = "Geen";
    ls->enumVideoFrameskip1     = "1 frame";
    ls->enumVideoFrameskip2     = "2 frames";
    ls->enumVideoFrameskip3     = "3 frames";
    ls->enumVideoFrameskip4     = "4 frames";
    ls->enumVideoFrameskip5     = "5 frames";

    ls->enumD3DARAuto           = "Auto";           // New in 2.9
    ls->enumD3DARStretch        = "Uitrekken";        // New in 2.9
    ls->enumD3DARPAL            = "PAL";            // New in 2.9
    ls->enumD3DARNTSC           = "NTSC";           // New in 2.9
    ls->enumD3DAR11             = "1:1";            // New in 2.9
    ls->enumD3DScaleNearest          = "Dichtstbijzijnd";
    ls->enumD3DScaleBilinear         = "Bilineair";
    ls->enumD3DScaleSharp            = "Scherp bilineair";
    ls->enumD3DScalePrescaled     = "Bilineair (2x prescale)";

    ls->enumD3DCropNone         = "Geen";           // New in 2.9
    ls->enumD3DCropMSX1         = "MSX1";           // New in 2.9
    ls->enumD3DCropMSX1Plus8    = "MSX1+8";         // New in 2.9
    ls->enumD3DCropMSX2         = "MSX2";           // New in 2.9
    ls->enumD3DCropMSX2Plus8    = "MSX2+8";         // New in 2.9
    ls->enumD3DCropCustom       = "Aangepast";         // New in 2.9

    ls->enumSoundDrvNone        = "Geen Geluid";
    ls->enumSoundDrvWMM         = "WMM-stuurprogramma";
    ls->enumSoundDrvDirectX     = "DirectX-stuurprogramma";
    ls->enumSoundDrvWasapi      = "WASAPI-stuurprogramma";

    ls->enumEmuSync1ms          = "Synchroon met MSX refresh";
    ls->enumEmuSyncAuto         = "Automatisch (snel)";
    ls->enumEmuSyncNone         = "Geen";
    ls->enumEmuSyncVblank       = "Synchroon met PC Vblank";
    ls->enumEmuAsyncVblank      = "Asynchroon met PC Vblank";

    ls->enumControlsJoyNone            = "Geen";
    ls->enumControlsJoyMouse           = "Muis";
    ls->enumControlsJoyTetris2Dongle   = "Tetris 2-dongle";
    ls->enumControlsJoyTMagicKeyDongle = "MagicKey-dongle";
    ls->enumControlsJoy2Button         = "Joystick (2 knoppen)";
    ls->enumControlsJoyGunstick        = "Gun Stick";
    ls->enumControlsJoyAsciiLaser      = "ASCII Plus-X Terminator Laser";
    ls->enumControlsArkanoidPad        = "Arkanoid Pad";
    ls->enumControlsJoyColeco          = "ColecoVision Joystick";

    ls->enumDiskMsx35Dbl9Sect    = "MSX 3.5\" Dubbelzijdig, 9 Sectoren";
    ls->enumDiskMsx35Dbl8Sect    = "MSX 3.5\" Dubbelzijdig, 8 Sectoren";
    ls->enumDiskMsx35Sgl9Sect    = "MSX 3.5\" Enkelzijdig, 9 Sectoren";
    ls->enumDiskMsx35Sgl8Sect    = "MSX 3.5\" Enkelzijdig, 8 Sectoren";
    ls->enumDiskSvi525Dbl        = "SVI-328 5.25\" Dubbelzijdig";
    ls->enumDiskSvi525Sgl        = "SVI-328 5.25\" Enkelzijdig";
    ls->enumDiskSf3Sgl           = "Sega SF-7000 3\" Enkelzijdig";
    ls->enumDiskSize             = "Schijfgrootte";
    ls->enumDiskFormat           = "Formaat:";
    ls->enumDiskFormatUnformatted= "Niet geformatteerd";


    //----------------------
    // Configuration related lines
    //----------------------

    ls->confTitle               = "blueMSX+ - Machineconfiguratie aanpassen";
    ls->confConfigText          = "Configuratie:";
    ls->confSlotLayout          = "Slotinstellingen";
    ls->confMemory              = "Geheugen";
    ls->confChipEmulation       = "Chipemulatie";
    ls->confChipExtras          = "Extra's";

    ls->confOpenRom             = "Open ROM bestand";
    ls->confSaveTitle           = "blueMSX+ - Machineconfiguratie opslaan";
    ls->confSaveText            = "Deze machine configuratie vervangen? :";
    ls->confSaveAsTitle         = "Configuratie opslaan als...";
    ls->confSaveAsMachineName   = "Configuratienaam:";
    ls->confDiscardTitle        = "blueMSX+ - Configuratie";
    ls->confExitSaveTitle       = "blueMSX+ - Machineconfiguratie afsluiten";
    ls->confExitSaveText        = "De gemaakte wijzigingen in de huidige configuratie worden niet opgeslagen. Wilt u doorgaan?";

    ls->confSlotLayoutGB        = "Slotinstellingen ";
    ls->confSlotExtSlotGB       = "Externe Slots ";
    ls->confBoardGB             = "Systeem ";
    ls->confBoardText           = "Systeemtype:";
    ls->confSlotPrimary         = "Primair";
    ls->confSlotExpanded        = "Uitgebreid (vier sub-slots)";

    ls->confSlotCart            = "Cartridge";
    ls->confSlot                = "Slot";
    ls->confSubslot             = "Subslot";

    ls->confMemAdd              = "Invoeren...";
    ls->confMemEdit             = "Aanpassen...";
    ls->confMemRemove           = "Uitwerpen";
    ls->confMemSlot             = "Slot";
    ls->confMemAddresss         = "Adres";
    ls->confMemType             = "Type";
    ls->confMemRomImage         = "ROM bestand";

    ls->confChipVideoGB         = "Weergave ";
    ls->confChipVideoChip       = "Videochip:";
    ls->confChipVideoRam        = "VideoRAM:";
    ls->confChipSoundGB         = "Geluid ";
    ls->confChipPsgStereoText    = " PSG Stereo";

    ls->confCmosGB              = "CMOS ";
    ls->confCmosEnable          = " Aanzetten CMOS";
    ls->confCmosBattery         = " Geladen batterij gebruiken";

    ls->confCpuFreqGB           = "CPU-frequentie ";
    ls->confZ80FreqText         = "Z80-frequentie:";
    ls->confR800FreqText        = "R800-frequentie:";
    ls->confFdcGB               = "Diskettecontroller ";
    ls->confCFdcNumDrivesText   = "Aantal stations:";

    ls->confEditMemTitle        = "blueMSX+ - Aanpassen Mapper";
    ls->confEditMemGB           = "Mapperdetails ";
    ls->confEditMemType         = "Type:";
    ls->confEditMemFile         = "Bestand:";
    ls->confEditMemAddress      = "Addres:";
    ls->confEditMemSize         = "Grootte:";
    ls->confEditMemSlot         = "Slot:";


    //----------------------
    // Shortcut lines
    //----------------------

    ls->shortcutKey             = "Sneltoets";
    ls->shortcutDescription     = "Snelkoppeling";

    ls->shortcutSaveConfig      = "blueMSX+ - Configuratie opslaan";
    ls->shortcutOverwriteConfig = "Huidige configuratie overschrijven?:";
    ls->shortcutCreateConfig    = "Nieuwe configuratie opslaan?:";
    ls->shortcutExitConfig      = "blueMSX+ - Snelkoppelingconfiguratie afsluiten";
    ls->shortcutDiscardConfig   = "Weet u zeker dat u de gemaakte wijzigingen in de huidige configuratie niet wilt toepassen?";
    ls->shortcutSaveConfigAs    = "blueMSX+ - Configuratie opslaan als...";
    ls->shortcutConfigName      = "Snelkoppelingsnaam:";
    ls->shortcutNewProfile      = "< Nieuw Profiel >";
    ls->shortcutConfigTitle     = "blueMSX+ - Snelkoppelingconfiguratie";
    ls->shortcutAssign          = "Toewijzen";
    ls->shortcutPressText       = "Snelkoppelingstoets(en):";
    ls->shortcutHotkeyHint      = "(max 3 toetsen)";
    ls->keyboardMappedHint      = "(max 3 toetsen)";
    ls->shortcutTooltipAlsoBound = "Ook toegewezen aan: ";
    ls->keyboardKeyFormat       = "toets %s";
    ls->keyconfigResetTab       = "Toetsen van dit tabblad herstellen";
    ls->shortcutScheme          = "Schema:";
    ls->shortcutCartInsert1     = "Voer Cartridge in Slot 1";
    ls->shortcutCartRemove1     = "Werp Cartridge uit Slot 1";
    ls->shortcutCartInsert2     = "Voer Cartridge in Slot 2";
    ls->shortcutCartRemove2     = "Werp Cartridge uit Slot 2";
    ls->shortcutSpecialMenu1    = "Toon Speciaal menu voor ROM in Slot 1";
    ls->shortcutSpecialMenu2    = "Toon Speciaal menu voor ROM in Slot 2";
    ls->shortcutCartAutoReset   = "Herstart na invoeren cartridge";
    ls->shortcutDiskInsertA     = "Voeren Diskette in Station A";
    ls->shortcutDiskDirInsertA  = "Invoeren Map als Diskette A";
    ls->shortcutDiskRemoveA     = "Werp Diskette uit Station A";
    ls->shortcutDiskChangeA     = "Snel veranderen van diskette in Station A";
    ls->shortcutDiskAutoResetA  = "Herstart na invoeren diskette in Station A";
    ls->shortcutDiskInsertB     = "Voer Diskette in Station B";
    ls->shortcutDiskDirInsertB  = "Invoeren Map als Diskette B";
    ls->shortcutDiskRemoveB     = "Werp Diskette uit Station B";
    ls->shortcutCasInsert       = "Voer Cassette in";
    ls->shortcutCasEject        = "Werp Cassette uit";
    ls->shortcutCasAutorewind   = "Automatisch cassette terugspoelen ja/nee";
    ls->shortcutCasReadOnly     = "Alleen-Lezen cassettebestand ja/nee";
    ls->shortcutCasSetPosition  = "Bepalen Cassettepositie";
    ls->shortcutCasRewind       = "Terugspoelen Cassette";
    ls->shortcutCasSave         = "Opslaan Cassettebestand";
    ls->shortcutPrnFormFeed     = "Printer paginadoorvoer";
    ls->shortcutCpuStateLoad    = "Laden CPU-status";
    ls->shortcutCpuStateSave    = "Opslaan CPU-status";
    ls->shortcutCpuStateQload   = "Snel laden CPU-status";
    ls->shortcutCpuStateQsave   = "Snel opslaan CPU-status";
    ls->shortcutAudioCapture    = "Start/stop het audio opslaan";
    ls->shortcutScreenshotOrig  = "Opslaan schermafdruk";
    ls->shortcutScreenshotSmall = "Opslaan klein ongefilterde schermafdruk";
    ls->shortcutScreenshotLarge = "Opslaan groot ongefilterde schermafdruk";
    ls->shortcutQuit            = "Afsluiten blueMSX+";
    ls->shortcutRunPause        = "Starten/Pauseren emulatie";
    ls->shortcutStop            = "Stoppen emulatie";
    ls->shortcutResetHard       = "Harde Herstart";
    ls->shortcutResetSoft       = "Zachte Herstart";
    ls->shortcutResetClean      = "Algemene Herstart";
    ls->shortcutSize1x          = "Stel 1x venstergrootte in";
    ls->shortcutSize2x          = "Stel 2x venstergrootte in";
    ls->shortcutSize3x          = "Stel 3x venstergrootte in";
    ls->shortcutSize4x          = "Stel 4x venstergrootte in";
    ls->shortcutSize5x          = "Stel 5x venstergrootte in";
    ls->shortcutSize6x          = "Stel 6x venstergrootte in";
    ls->shortcutSize7x          = "Stel 7x venstergrootte in";
    ls->shortcutSize8x          = "Stel 8x venstergrootte in";
    ls->shortcutSizeFullscreen  = "Kiezen volledig scherm";
    ls->shortcutYm2413BackendCycle = "Schakel MSX-MUSIC audio backend";
    ls->shortcutY8950BackendCycle  = "Schakel MSX-AUDIO audio backend";
    ls->shortcutSizeMinimized   = "Minimaliseer scherm";
    ls->shortcutToggleFullscren = "Kiezen volledig scherm of onvolledig scherm";
    ls->shortcutMenuBarToggle   = "Menubalk weergeven/verbergen";
    ls->shortcutVolumeIncrease  = "Geluidsterkte verhogen";
    ls->shortcutVolumeDecrease  = "Geluidsterkte verminderen";
    ls->shortcutVolumeMute      = "Geluid uitzetten";
    ls->shortcutVolumeStereo    = "Wisselen mono of stereo mode";
    ls->shortcutSwitchMsxAudio  = "MSX-AUDIO schakelaar aan/uit";
    ls->shortcutSwitchFront     = "Panasonic voorpanel schakelaar aan/uit";
    ls->shortcutSwitchPause     = "Pauze schakelaar aan/uit";
    ls->shortcutToggleMouseLock = "PC-muis met MSX verbinden/loskoppelen";
    ls->shortcutEmuSpeedMax     = "Maximale emulatie snelheid";
    ls->shortcutEmuPlayReverse  = "Emulatie terugspoelen";                     // New in 2.8.3
    ls->shortcutEmuFrameAdvance = "Eén frame vooruit";
    ls->shortcutEmuAdvanceToChange = "Vooruit tot de volgende schermupdate";
    ls->shortcutEmuBackFrame    = "Eén frame terug";
    ls->shortcutEmuBackToChange = "Terug tot de vorige schermupdate";
    ls->shortcutEmuSpeedToggle  = "Maximum snelheid van de emulatie aan/uit";
    ls->shortcutEmuSpeedNormal  = "Normale emulatie snelheid";
    ls->shortcutEmuSpeedInc     = "Verhoog emulatie snelheid";
    ls->shortcutEmuSpeedDec     = "Verlaag emulatie snelheid";
    ls->shortcutThemeSwitch     = "Ander thema kiezen";
    ls->shortcutShowEmuProp     = "Toon Emulatie-eigenschappen";
    ls->shortcutShowVideoProp   = "Toon Beeldeigenschappen";
    ls->shortcutShowAudioProp   = "Toon Geluidseigenschappen";
    ls->shortcutShowCtrlProp    = "Toon Besturingseigenschappen";
    ls->shortcutShowEffectsProp = "Effect-eigenschappen tonen";     // New in 2.9
    ls->shortcutShowSettProp    = "Toon Instellingen eigenschappen";
    ls->shortcutShowPorts       = "Toon Poorteigenschappen";
    ls->shortcutShowLanguage    = "Taalconfiguratie weergeven";
    ls->shortcutShowMachines    = "Machineconfiguratie weergeven";
    ls->shortcutShowShortcuts   = "Snelkoppelingen weergeven";
    ls->shortcutShowKeyboard    = "Besturingsconfiguratie weergeven";
    ls->shortcutShowMixer       = "Geluidsmixer weergeven";
    ls->shortcutShowDebugger    = "Debugger weergeven";
    ls->shortcutShowTrainer     = "Trainer weergeven";
    ls->shortcutShowHelp        = "Help weergeven";
    ls->shortcutShowAbout       = "Toon 'Over blueMSX+' venster";
    ls->shortcutShowFiles       = "Toon Bestandseigenschappen";
    ls->shortcutToggleSpriteEnable = "Tonen/Verbergen sprites";
    ls->shortcutToggleFdcTiming = "FDD-toegangversnelling in/uit";
    ls->shortcutToggleHddSdBoost = "HDD/SD-toegangversnelling in/uit";
    ls->shortcutToggleNoSpriteLimits = "Sprite-limiet aan/uit";                 // New in 2.9
    ls->shortcutEnableMsxKeyboardQuirk = "MSX-toetsenbord eigenaardigheid emuleren";              // New in 2.9
    ls->shortcutToggleCpuTrace  = "CPU tracer aan/uit";
    ls->shortcutVideoLoad       = "Replay: Laden uit bestand";
    ls->shortcutVideoPlay       = "Replay: Laatste opname afspelen";
    ls->shortcutVideoRecord     = "Replay: Opnemen";
    ls->shortcutVideoStop       = "Replay: Stoppen";
    ls->shortcutVideoRender     = "Replay: Exporteren naar video";


    //----------------------
    // Keyboard config lines
    //----------------------

    ls->keyconfigSelectedKey    = "Geselecteerde toets:";
    ls->keyconfigMappedTo       = "Gekoppeld aan:";
    ls->keyconfigMappingScheme  = "Koppelschema:";


    //----------------------
    // ROM type lines
    //----------------------

    ls->romTypeStandard         = "Standaard";
    ls->romTypeZenima80         = "Zemina 80 in 1";
    ls->romTypeZenima90         = "Zemina 90 in 1";
    ls->romTypeZenima126        = "Zemina 126 in 1";
    ls->romTypeSccMirrored      = "SCC mirrored";
    ls->romTypeSccExtended      = "SCC extended";
    ls->romTypeKonamiGeneric    = "Konami Generic";
    ls->romTypeMirrored         = "Mirrored ROM";
    ls->romTypeNormal           = "Normal ROM";
    ls->romTypeDiskPatch        = "Normal + Disk Patch";
    ls->romTypeCasPatch         = "Normal + Cassette Patch";
    ls->romTypeTc8566afFdc      = "TC8566AF Disk Controller";
    ls->romTypeTc8566afTrFdc    = "TC8566AF Turbo-R Disk Controller";
    ls->romTypeMicrosolFdc      = "Microsol Disk Controller";
    ls->romTypeNationalFdc      = "National Disk Controller";
    ls->romTypePhilipsFdc       = "Philips Disk Controller";
    ls->romTypeSvi707Fdc        = "SVI-707 Disk Controller";
    ls->romTypeSvi738Fdc        = "SVI-738 Disk Controller";
    ls->romTypeMappedRam        = "Mapped RAM";
    ls->romTypeMirroredRam1k    = "1kB Mirrored RAM";
    ls->romTypeMirroredRam2k    = "2kB Mirrored RAM";
    ls->romTypeNormalRam        = "Normal RAM";
    ls->romTypeTurborPause      = "Turbo-R Pause";
    ls->romTypeF4deviceNormal   = "F4 Device Normal";
    ls->romTypeF4deviceInvert   = "F4 Device Inverted";
    ls->romTypeTurborTimer      = "Turbo-R Timer";
    ls->romTypeNormal4000       = "Normal 4000h";
    ls->romTypeNormalC000       = "Normal C000h";
    ls->romTypeExtRam           = "External RAM";
    ls->romTypeExtRam16         = "16kB External RAM";
    ls->romTypeExtRam32         = "32kB External RAM";
    ls->romTypeExtRam48         = "48kB External RAM";
    ls->romTypeExtRam64         = "64kB External RAM";
    ls->romTypeExtRam512        = "512kB External RAM";
    ls->romTypeExtRam1mb        = "1MB External RAM";
    ls->romTypeExtRam2mb        = "2MB External RAM";
    ls->romTypeExtRam4mb        = "4MB External RAM";
    ls->romTypeSvi328Cart       = "SVI-328 Cartridge";
    ls->romTypeSvi328Fdc        = "SVI-328 Disk Controller";
    ls->romTypeSvi328RsIde      = "SVI-328 RS IDE";
    ls->romTypeSvi328Prn        = "SVI-328 Printer";
    ls->romTypeSvi328Uart       = "SVI-328 Serial Port";
    ls->romTypeSvi328col80      = "SVI-328 80 Column Card";
    ls->romTypeSvi727col80      = "SVI-727 80 Column Card";
    ls->romTypeColecoCart       = "Coleco Cartridge";
    ls->romTypeSg1000Cart       = "SG-1000 Cartridge";
    ls->romTypeSc3000Cart       = "SC-3000 Cartridge";
    ls->romTypeMsxPrinter       = "MSX Printer";
    ls->romTypeTurborPcm        = "Turbo-R PCM Chip";
    ls->romTypeNms8280Digitiz   = "Philips NMS-8280 Digitizer";
    ls->romTypeHbiV1Digitiz     = "Sony HBI-V1 Digitizer";


    //----------------------
    // Debug type lines
    // Note: Only needs translation if debugger is translated
    //----------------------

    ls->dbgMemVisible           = "Zichtbaar geheugen";
    ls->dbgMemRamNormal         = "Normaal";
    ls->dbgMemRamMapped         = "Mapped";
    ls->dbgMemYmf278            = "YMF278 Sample RAM";
    ls->dbgMemAy8950            = "AY8950 Sample RAM";
    ls->dbgMemScc               = "Geheugen";

    ls->dbgCallstack            = "Callstack";

    ls->dbgRegs                 = "Registers";
    ls->dbgRegsCpu              = "CPU Registers";
    ls->dbgRegsYmf262           = "YMF262 Registers";
    ls->dbgRegsYmf278           = "YMF278 Registers";
    ls->dbgRegsAy8950           = "AY8950 Registers";
    ls->dbgRegsYm2413           = "YM2413 Registers";

    ls->dbgDevRamMapper         = "RAM Mapper";
    ls->dbgDevRam               = "RAM";
    ls->dbgDevF4Device          = "F4 Device";
    ls->dbgDevKorean80          = "Korean 80";
    ls->dbgDevKorean90          = "Korean 90";
    ls->dbgDevKorean128         = "Korean 128";
    ls->dbgDevFdcMicrosol       = "Microsol FDC";
    ls->dbgDevPrinter           = "Printer";
    ls->dbgDevSviFdc            = "SVI FDC";
    ls->dbgDevSviPrn            = "SVI Printer";
    ls->dbgDevSvi80Col          = "SVI 80 Column";
    ls->dbgDevRtc               = "RTC";
    ls->dbgDevTrPause           = "TR Pause";


    //----------------------
    // Debug type lines
    // Note: Can only be translated to european languages
    //----------------------
    ls->aboutScrollThanksTo     = "Speciale dank aan: ";
    ls->aboutScrollAndYou       = "en U !!!!";
};

#endif
