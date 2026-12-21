/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Language/LanguageGerman.h,v $
**
** $Revision: 1.53 $ 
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
#ifndef LANGUAGE_GERMAN_H
#define LANGUAGE_GERMAN_H

#include "LanguageStrings.h"
 
void langInitGerman(LanguageStrings* ls) 
{
    //----------------------
    // Language lines
    //----------------------

    ls->langCatalan             = "Catalan";
    ls->langChineseSimplified    = "Chinese Simplified";
    ls->langChineseTraditional   = "Chinese Traditional";
    ls->langDutch                = "Dutch";
    ls->langEnglish              = "English";
    ls->langFinnish              = "Finnish";
    ls->langFrench               = "French";
    ls->langGerman               = "German";
    ls->langItalian              = "Italian";
    ls->langJapanese             = "Japanese";
    ls->langKorean               = "Korean";
    ls->langPolish               = "Polish";
    ls->langPortuguese           = "Portuguese";
    ls->langRussian             = "Russian";            // v2.8
    ls->langSpanish              = "Spanish";
    ls->langSwedish              = "Swedish";


    //----------------------
    // Generic lines
    //----------------------

    ls->textDevice               = "Typ:";
    ls->textFilename             = "Filename:";
    ls->textFile                 = "File";
    ls->textNone                 = "Nichts";    
    ls->textUnknown              = "Unbekannt";                            


    //----------------------
    // Warning and Error lines
    //----------------------

    ls->warningTitle             = "blueMSX+ - Warnung";
    ls->warningDiscardChanges    = "Möchten Sie die Änderungen verwerfen?";
    ls->warningOverwriteFile     = "Möchten Sie das File überschreiben:"; 
    ls->warningStateOldFormat    = "Speicherstand im alten Format. Fortsetzung möglicherweise fehlerhaft. Trotzdem laden?";
    ls->errorTitle               = "blueMSX+ - Fehler";
    ls->errorEnterFullscreen     = "Konnte nicht in den Fullscreen-Modus gehen.           \n";
    ls->errorDirectXFailed       = "DirectX objects konnten nicht erzeugt werden.\nBenutze stattdessen GDI.\nÜberprüfe die Video-Eigenschaften.";
    ls->errorNoRomInZip          = "Konnte kein .rom-File im Zip-Archiv finden.";
    ls->errorNoDskInZip          = "Konnte kein .dsk-File im Zip-Archiv finden.";
    ls->errorCreateDiskImage     = "Die Disk-Image-Datei konnte nicht erstellt werden.";
    ls->errorCreateTapeImage     = "Die Cassetten-Image-Datei konnte nicht erstellt werden.";
    ls->errorNoCasInZip          = "Konnte kein .cas-File im Zip-Archiv finden.";
    ls->errorUnknownFileType     = "Die Datei kann nicht geöffnet werden: unbekannter Dateityp.";
    ls->errorCartV9968WithV9990 = "Die V9968-Cartridge kann nicht zusammen mit einer GFX9000 oder Video9000 eingesteckt werden, da beide die Bildausgabe übernehmen. Entfernen Sie zuerst die andere Cartridge.";
    ls->errorCartTwice          = "Die %s-Cartridge kann nicht in beide Steckplätze gleichzeitig eingesteckt werden, da beide dieselben I/O-Ports belegen würden. Entfernen Sie zuerst die andere Cartridge.";
    ls->errorCartTwiceEthernet  = "Die %s-Cartridge kann nicht in beide Steckplätze gleichzeitig eingesteckt werden, da beide dieselbe Ethernet-Schnittstelle belegen würden. Entfernen Sie zuerst die andere Cartridge.";
    ls->errorCartTwiceSaveFile  = "Die %s-Cartridge kann nicht in beide Steckplätze gleichzeitig eingesteckt werden, da beide dieselbe Speicherdatei verwenden würden. Entfernen Sie zuerst die andere Cartridge.";
    ls->errorCartBuiltIn        = "Dieses Gerät hat %s eingebaut; es kann nicht als Cartridge eingesteckt werden.";
    ls->errorCartBuiltInRemoved = "Dieses Gerät hat %s eingebaut; die Cartridge wurde entfernt.";
    ls->errorDirDiskTooLarge    = "%d Datei(en) passten nicht auf die Disk und wurden ausgelassen.";
    ls->errorDirDiskOnline      = "%d nur online verfügbare Datei(en) wurden ausgelassen. Machen Sie sie auf diesem Gerät verfügbar, um sie einzubeziehen.";
    ls->errorDirDiskSubdirs     = "%d Directorys wurden ausgelassen, weil das gewählte Format sie nicht aufnehmen kann.";
    ls->errorDirDiskUnreadable  = "Das Einfügen des Directorys ist fehlgeschlagen, da es nicht gelesen werden konnte:\n%s";
    ls->dlgDirWriteSummary      = "Der MSX hat den Inhalt dieses Directorys geändert:\n%s\n\nNeue Dateien: %d\nGeänderte Dateien: %d\nGelöschte Dateien (nach .blueMSX-trash verschoben): %d\nÜbersprungen: %d\n\nÄnderungen in das Directory schreiben?";
    ls->dlgDirWriteMass         = "Die meisten Dateien wurden gelöscht. Möglicherweise hat der MSX das Volume formatiert.";
    ls->dlgDirWriteApply        = "Schreiben";
    ls->dlgDirWriteDiscard      = "Verwerfen";
    ls->dlgDirWriteDiscardSure  = "Die Änderungen des MSX wirklich verwerfen? Sie können nicht wiederhergestellt werden.";
    ls->errorDirWriteInvalid    = "Die Änderungen des MSX an diesem Directory können nicht geschrieben werden, weil das Dateisystem auf dem Datenträger (FAT und Directorys) unvollständig geschrieben oder beschädigt ist:\n%s\n\nFalls der MSX möglicherweise noch auf den Datenträger schrieb, wählen Sie Nein, warten Sie, bis er fertig ist (MSX-DOS-Eingabeaufforderung bzw. Ok in BASIC), und versuchen Sie es erneut. Wenn der MSX den Datenträger formatiert oder neu partitioniert hat, können die Änderungen nicht geschrieben werden.\n\nÄnderungen verwerfen?";
    ls->errorDirWriteFailed     = "%d Element(e) konnten nicht zurückgeschrieben werden. log.txt in diesem Directory führt sie auf:\n%s";
    ls->errorDirWriteHost       = "Die Änderungen des MSX konnten nicht in dieses Directory geschrieben werden:\n%s\n\nDas Directory ist möglicherweise schreibgeschützt oder der Datenträger ist voll.\n\nÄnderungen verwerfen?";
    ls->infoDirWriteState       = "Der MSX läuft mit einem geladenen Speicherstand. Änderungen an diesem Directory werden erst zurückgeschrieben, nachdem der MSX aus- und wieder eingeschaltet wurde.";
    ls->infoDirMemory           = "Der Speicher für die Änderungen am Directory übersteigt jetzt %d MB.";
    ls->errorNoHelp              = "Das blueMSX+-Handbuch konnte nicht geöffnet werden.";
    ls->errorStartEmu            = "Der MSX-Emulator konnte nicht gestartet werden.";
    ls->errorStartEmuNoMachine           = "Es ist keine MSX-Maschine für die Emulation eingestellt. Wählen Sie eine unter Options -> Emulation -> MSX-Maschine.";
    ls->errorStartEmuMachinesDirMissing  = "Der Ordner Machines wurde nicht gefunden.";
    ls->errorStartEmuUseOwnMachinesDir   = "Möchten Sie ab jetzt den folgenden Ordner Machines verwenden?";
    ls->errorStartEmuMachineNotFound     = "Die ausgewählte Maschinenkonfiguration '%s' wurde nicht gefunden.";
    ls->errorStartEmuConfigInvalid       = "Die config.ini der Maschinenkonfiguration '%s' konnte nicht gelesen werden. Die Datei ist möglicherweise beschädigt oder stammt aus einer inkompatiblen Version.";
    ls->errorMissingFiles        = "Folgende Dateien konnten nicht geladen werden:";
    ls->errorSharedRomsFailed    = "Konnte nicht aus Shared Roms geladen werden:";
    ls->errorFileUnusable        = " (Inhaltsabweichung)";
    ls->errorFlashInvalid        = "Die Speicherdaten von %s sind beschädigt und konnten nicht geladen werden.";
    ls->errorFlashSramSize       = "Die Speicherdaten von %s haben die falsche Größe und konnten nicht geladen werden.";
    ls->errorFlashUnreadable     = "Die Speicherdaten von %s konnten nicht geöffnet werden. Vielleicht verwendet sie ein anderes Programm.";
    ls->errorFlashNotKept        = "Der Start ist trotzdem möglich, aber Gespeichertes bleibt nicht erhalten.";
    ls->errorFlashFixFile        = "Löschen oder verschieben Sie die unten genannte Datei und starten Sie dann neu.";
    ls->errorFlashFixInUse       = "Schließen Sie das Programm, das die unten genannte Datei verwendet, und starten Sie dann neu.";
    ls->errorFlashUnwritable     = "Die Speicherdaten von %s konnten nicht geschrieben werden.";
    ls->errorFlashFixWritable    = "Stellen Sie sicher, dass die unten genannte Datei beschreibbar ist, und starten Sie dann neu.";
    ls->errorPortableReadonly    = "Austauschbarer Datenträger ist nur lesbar"; // "Portable device is readonly";        
    ls->errorMidiOpenFailed      = "MIDI-Gerät '%s' konnte nicht geöffnet werden. Wird evtl. von anderer Anwendung genutzt.";
    ls->infoTitle                = "blueMSX+ Info";
    ls->infoGameReaderNoDll      = "MSXGr.dll wird für den MSX Game Reader benötigt.\nDie Original-DLL von ASCII funktioniert unter aktuellem Windows nicht mehr, daher MSXGr-WinUSB (von Sebbeug) installieren oder den MSX Game Reader - Web Dumper (von Kunihiko Ohnaka) verwenden.";
    ls->infoGameReaderNoDevice   = "Kein MSX Game Reader für Modulsteckplatz %d gefunden. Bitte den Anschluss prüfen.";
    ls->dlgGameReaderGetDll      = "MSXGr-WinUSB-Downloadseite öffnen";
    ls->dlgGameReaderWebDumper   = "Web Dumper öffnen";
    ls->infoColorDepth           = "blueMSX+ funktioniert am besten mit 16 oder 32 Bit Farbtiefe.";
    ls->errorKeyboardThemeMissing = "Das Tastatur-Editor-Theme konnte nicht gefunden werden.";
    ls->errorMixerThemeMissing    = "Das Mixer-Theme konnte nicht gefunden werden.";
    ls->errorRecorderTitle       = "blueMSX+ - Aufnahme";
    ls->errorRecorderSaveReplay  = "Replay-Datei konnte nicht gespeichert werden:\n  %s\n\nPrüfen Sie, ob das Zielverzeichnis vorhanden und beschreibbar ist.";
    ls->errorRecorderReplayMissing = "Replay-Datei nicht gefunden:\n  %s\n\nNehmen Sie zuerst ein Replay auf, oder wählen Sie über Laden eine vorhandene .cap-Datei.";
    ls->errorRecorderRequiresDX12   = "Auf Direct3D 12 als Videotreiber wechseln und Aufnahme starten?";
    ls->errorRecorderRequiresDX12Title = "blueMSX+ - Videotreiberwechsel";
    ls->infoRecorderComplete     = "Videodatei gespeichert:\n  %s";
    ls->infoToastSaved           = "Gespeichert: %s";
    ls->infoToastAlreadyRecording   = "Aufnahme läuft bereits";
    ls->errorRecorderStopped        = "Videoaufnahme wegen eines Fehlers beendet";
    ls->infoRecorderNothingSaved    = "Es wurde nichts aufgenommen, daher wurde keine Datei gespeichert.";
    ls->errorRecorderStillSaving    = "Die Videoaufnahme wird noch gespeichert, daher konnte das Replay nicht als Video gerendert werden.";
    ls->infoToastMouseConnected    = "PC-Maus mit MSX verbunden";
    ls->infoToastMouseDisconnected = "PC-Maus vom MSX getrennt";
    ls->propControlsMouseSens      = "Empfindlichkeit:";
    ls->dlgRecorderPickTitle        = "blueMSX+ - Replay als Video rendern";
    ls->dlgRecorderPickSourceCap    = "Replay-Datei zum Rendern (.cap):";
    ls->dlgRecorderPickOutputMp4    = "Ausgabe-Videodatei (.mp4):";
    ls->menuFileRecordVideo         = "Video aufnehmen";
    ls->menuFileStopRecordVideo     = "Videoaufnahme stoppen";
    ls->shortcutRecordVideoStart    = "Videoaufnahme: Start";
    ls->shortcutRecordVideoStartAs  = "Videoaufnahme: Starten als";
    ls->shortcutRecordVideoStop     = "Videoaufnahme: Stopp";
    ls->shortcutRecordVideoToggle   = "Videoaufnahme: Umschalten";
    ls->shortcutAudioCaptureAs      = "Audioaufnahme: Starten als";
    ls->shortcutVideoRecordAs       = "Replay: Aufnehmen als";
    ls->shortcutScreenshotAs        = "Bildschirmfoto: Speichern unter";

    ls->propCapture                 = "Aufnahme";
    ls->propCaptureAudioGB          = " Audio-Aufnahme ";
    ls->propCaptureVideoGB          = " Video-Aufnahme ";
    ls->propCaptureScreenshotGB     = " Bildschirmfoto ";
    ls->propCaptureReplayGB         = " Replay-Aufnahme ";
    ls->propCaptureSaveDir          = "Speicherort:";
    ls->propCaptureFormat           = "Format:";
    ls->propCaptureCodec            = "Codec:";
    ls->propCaptureAutoName         = "Dateiname automatisch";
    ls->propCapturePromptName       = "Nach Dateinamen fragen";
    ls->propCaptureShowToast        = "Hinweis nach Aufnahme anzeigen";
    ls->propCaptureSpeed            = "Bei geändertem Tempo:";
    ls->propCaptureSpeedShown       = "Wie gezeigt aufnehmen";
    ls->propCaptureSpeedNormal      = "In Normaltempo aufnehmen";


    //----------------------
    // File related lines
    //----------------------

    ls->fileRom                  = "ROM-Image";
    ls->fileAll                  = "Alle Files";
    ls->fileCpuState             = "CPU-Status";
    ls->fileVideoCapture         = "Video-Capture";     // New in 2.6
    ls->fileDisk                 = "Disketten-Image";
    ls->fileCas                  = "Cassetten-Image";
    ls->fileAvi                  = "Videoclip";         // New in 2.6


    //----------------------
    // Menu related lines
    //----------------------
    
    ls->menuNoRecentFiles        = "- keine neuen Files -";
    ls->menuInsert               = "Einfügen";
    ls->menuEject                = "Auswurf";

    ls->menuCartGameReader       = "Game Reader";                        
    ls->menuCartIde              = "IDE";                                
    ls->menuCartBeerIde          = "Beer";                               
    ls->menuCartGIde             = "GIDE";                               
    ls->menuCartSunriseIde       = "Sunrise";                              
    ls->menuCartScsi             = "SCSI";                // New in 2.7
    ls->menuCartMegaSCSI         = "MEGA-SCSI";           // New in 2.7
    ls->menuCartWaveSCSI         = "WAVE-SCSI";           // New in 2.7
    ls->menuCartGoudaSCSI        = "Gouda-SCSI";          // New in 2.7
    ls->menuJoyrexPsg            = "Joyrex PSG Cartridge"; // New in 2.9
    ls->menuCartSCC              = "SCC Cartridge";
    ls->menuCartSCCPlus          = "SCC-I Cartridge";
    ls->menuCartFMPac            = "FM-PAC-Cartridge";
    ls->menuCartPac              = "PAC-Cartridge";
    ls->menuCartHBI55            = "Sony HBI-55 Cartridge";
    ls->menuCartInsertSpecial    = "Insert Special";                     
    ls->menuCartMegaRam          = "MegaRAM";                            
    ls->menuCartExternalRam      = "Externes RAM";
    ls->menuCartEseRam           = "Ese-RAM";             // New in 2.7
    ls->menuCartEseSCC           = "Ese-SCC";             // New in 2.7
    ls->menuCartMegaFlashRom     = "Mega Flash-ROM";      // New in 2.7
    ls->menuCartFlashCart        = "Flash-Module";
    ls->menuCartSound            = "Sound-Module";
    ls->menuCartVdp              = "VDP-Module";

    ls->menuCasInsertNew         = "Neues Cassetten-Image einfügen";
    ls->menuCasRewindAfterInsert = "Zurück nach Einfügen";
    ls->menuCasSaveMonitor       = "Beim Speichern mithören";
    ls->menuCasUseReadOnly       = "Cassetten-Image nur lesend benutzen";
    ls->lmenuCasSaveAs           = "Speichere Cassetten-Image als ...";
    ls->menuCasSetPosition       = "Positionieren";
    ls->menuCasRewind            = "Zurück";

    ls->menuVideoLoad            = "Laden ...";                  // New in 2.6
    ls->menuVideoPlay            = "Letzte Aufnahme abspielen";  // New in 2.6 -- "Play Last Capture";
    ls->menuVideoRecord          = "Aufnehmen";                  // New in 2.6
    ls->menuVideoRecording       = "Nimmt auf ...";              // New in 2.6 -- "Recording";
    ls->menuVideoRecAppend       = "Aufnehmen (anfügen)";        // New in 2.6
    ls->menuVideoStop            = "Stopp";                      // New in 2.6
    ls->menuVideoRender          = "Videofile wiedergeben";      // New in 2.6 -- "Render Video File";

    ls->menuDiskInsertNew        = "Neues Disk-Image einfügen";              
    ls->menuDiskInsertPhysical  = "Physisches Laufwerk einfügen";
    ls->menuDiskInsertCdrom      = "CDROM einfügen";             // New in 2.7 -- "Insert CD-Rom";
    ls->menuDiskDirInsert        = "Directory einfügen";
    ls->menuDiskAutoStart        = "Reset nach Einfügen";
    ls->menuCartAutoReset        = "Reset nach Einfügen/Entfernen";

    ls->menuPrnFormfeed          = "Seitenvorschub";

    ls->menuZoom1x               = "1x-Fenster";
    ls->menuZoom2x               = "2x-Fenster";
    ls->menuZoom3x               = "3x-Fenster";
    ls->menuZoom4x               = "4x-Fenster";
    ls->menuZoom5x               = "5x-Fenster";
    ls->menuZoom6x               = "6x-Fenster";
    ls->menuZoom7x               = "7x-Fenster";
    ls->menuZoom8x               = "8x-Fenster";
    ls->menuZoomFullscreen       = "Ganzer Bildschirm";
    
    ls->menuPropsEmulation       = "Emulation";
    ls->menuPropsVideo           = "Video";
    ls->menuPropsSound           = "Sound";
    ls->menuPropsMidi            = "MIDI";
    ls->menuPropsControls        = "Controls";
    ls->menuPropsEffects        = "Effekte";               // New in 2.9
    ls->menuPropsSettings        = "Einstellungen";
    ls->menuPropsFile            = "Files";
    ls->menuPropsDisk            = "Disks";               // New in 2.7
    ls->menuPropsLanguage        = "Sprache";
    ls->menuPropsPorts           = "Ports";
    ls->menuPropsCapture         = "Aufnahme";
    
    ls->menuVideoSource          = "Video-Out Source";                      // "Video Out Source";                  
    ls->menuVideoSourceDefault   = "Keine Video-Out Source angeschlossen";  // "No Video Out Source Connected";      
    ls->menuVideoChipAutodetect  = "Selbständige Videochip-Erkennung";      // "Autodetect Video-Chip";   
    ls->menuVideoInSource        = "Video-In Source";                       // "Video In Source";                    
    ls->menuVideoInBitmap        = "Bitmap-File";                        
    
    ls->menuEthInterface         = "Ethernet"; // New in 2.6
    ls->menuEthAcceptOthers      = "Verbindungen von anderen Geräten annehmen";

    ls->menuHelpHelp             = "Online-Handbuch";
    ls->menuHelpAbout            = "Über blueMSX+";

    ls->menuFileCart             = "Cartridge-Slot";
    ls->menuFileDisk             = "Diskettenlaufwerk";    // "Disk-Drive";
    ls->menuFileCas              = "Cassette";
    ls->menuFilePrn              = "Drucker";
    ls->menuFileLoadState        = "Lade CPU-Status";
    ls->menuFileSaveState        = "Speichere CPU-Status";
    ls->menuFileQLoadState       = "QuickLoad-Status";     // "Quick Load State";
    ls->menuFileQSaveState       = "QuickSave-Status";     // "Quick Save State";
    ls->menuFileCaptureAudio     = "Audio-Aufnahme";       // "Capture Audio";
    ls->menuFileStopAudio        = "Audio stoppen";
    ls->menuFileCaptureVideo     = "Video-Aufnahme";       // "Video Capture"; -- New in 2.6
    ls->menuFileScreenShot       = "Speichere Screenshot";
    ls->menuFileExit             = "Exit";

    ls->menuFileHarddisk         = "Festplatte / SD-Karte";                 // "Hard Disk";                          
    ls->menuFileHarddiskNoPesent = "Keine Controller verfügbar"; // "No Controllers Present";             
    ls->menuFileHarddiskRemoveAll= "Alle Festplatten auswerfen"; // "Eject All Harddisk"; -- New in 2.7 

    ls->menuRunRun               = "Start";
    ls->menuRunPause             = "Pause";
    ls->menuRunStop              = "Stopp";
    ls->menuRunSoftReset         = "Soft-Reset";
    ls->menuRunHardReset         = "Hard-Reset";
    ls->menuRunCleanReset        = "Allgemeiner Reset";

    ls->menuToolsMachine         = "Maschineneditor";
    ls->menuToolsShortcuts       = "Shortcuts-Editor";
    ls->menuToolsCtrlEditor      = "Controllers / Keyboard-Editor"; // New in 2.6
    ls->menuToolsMixer           = "Audio-Mixer";
    ls->menuToolsMixerDetailed   = "Detaillierter Mixer";
    ls->menuToolsAudioViewer     = "Audio-Viewer";
    ls->menuToolsVdpViewer       = "VDP-Viewer";
    ls->menuToolsControlDeck     = "Emulationssteuerung";
    ls->menuToolsLoadMemory      = "Laden Speicher";
    ls->menuToolsAgentControl   = "Agentensteuerung";
    ls->menuToolsAgentActivity  = "Agentenaktivität...";
    ls->menuAgentOff            = "Aus";
    ls->menuAgentReadOnly       = "Nur lesen";
    ls->menuAgentFull           = "Vollzugriff";
    ls->activityTitle        = "blueMSX+ Agentenaktivität";
    ls->activityListening    = "Wartet auf 127.0.0.1:%d     Zugriff: %s";
    ls->activityNotListening = "Wartet nicht. Tools, Agentensteuerung, Nur lesen oder Vollzugriff.";
    ls->activityStillClosing = "Wartet noch nicht: Eine Anfrage von vor dem Ausschalten der Agentensteuerung wird noch beendet. Wählen Sie gleich erneut Nur lesen oder Vollzugriff.";
    ls->activityNoTool       = "Kein Tool verbunden.";
    ls->activityRevokedTag   = "getrennt";
    ls->activityConnected    = "Verbunden: %s";
    ls->activityColTime      = "Zeit";
    ls->activityColClient    = "Client";
    ls->activityColOperation = "Vorgang";
    ls->activityColTarget    = "Ziel";
    ls->activityColResult    = "Ergebnis";
    ls->activityFailed       = "fehlgeschlagen";
    ls->activityFailedWhy    = "fehlgeschlagen (%s)";
    ls->activityWhyNoMachine = "Emulator gestoppt";
    ls->activityWhyNotPaused = "nicht pausiert";
    ls->activityWhyBusy      = "Emulator beschäftigt";
    ls->activityWhyBadAddress = "ungültige Adresse";
    ls->activityWhyOutOfRange = "außerhalb des Bereichs";
    ls->activityNotKeptSame  = "nicht übernommen (weiterhin %s)";
    ls->activityNotKeptRom   = "nicht übernommen: ROM (weiterhin %s)";
    ls->activityNotKeptChange = "nicht übernommen (%s)";
    ls->activityWhyReadOnly  = "Zugriff ist Nur lesen";
    ls->activityWhyCutOff    = "Verbindung getrennt";
    ls->activityWasNow       = "vorher %s jetzt %s";
    ls->activityNow          = "jetzt %s";
    ls->activityWas          = "vorher %s";
    ls->activityRefused      = "abgelehnt (%s)";
    ls->activityTimedOut     = "Wartezeit überschritten";
    ls->activityInstructions = "%u Befehle";
    ls->activityCandidates   = "%u Kandidaten";
    ls->activityLeft         = "%u übrig";
    ls->activityDropped      = "Ältere Zeilen verworfen: %u";
    ls->activityVerbRead       = "lesen";
    ls->activityVerbWrite      = "schreiben";
    ls->activityVerbRun        = "fortsetzen";
    ls->activityVerbPause      = "pausieren";
    ls->activityVerbStep       = "Einzelschritt";
    ls->activityVerbReset      = "Hard-Reset";
    ls->activityVerbBreakSet   = "Breakpoint setzen";
    ls->activityVerbBreakClear = "Breakpoint entfernen";
    ls->activityVerbWatchSet   = "Watch setzen";
    ls->activityVerbWatchClear = "Watch entfernen";
    ls->activityVerbHuntStart  = "Suche starten";
    ls->activityVerbHuntRefine = "Suche eingrenzen";
    ls->activityVerbHuntList   = "Treffer auflisten";
    ls->activityVerbHuntEnd    = "Suche beenden";
    ls->activityVerbConnect    = "verbunden";
    ls->activityVerbDisconnect = "getrennt";
    ls->activityVerbRevoked    = "abgeschnitten";
    ls->activityVerbKeyTap     = "Taste tippen";
    ls->activityVerbLoadSymbols = "Symbole laden";
    ls->activityVerbUndo       = "Schreiben rückgängig";
    ls->activityVerbSnapshot   = "Snapshot erstellen";
    ls->activityVerbRegWrite   = "Register setzen";
    ls->activityVerbBankSwitch = "Bank umschalten";
    ls->activityVerbScreenSave = "Screenshot speichern";
    ls->activityVerbType       = "Text eingeben";
    ls->activityVerbResetSoft  = "Soft-Reset";
    ls->activityVerbKeyPress   = "Taste drücken";
    ls->activityVerbKeyRelease = "Taste loslassen";
    ls->activityVerbSnapshotRestore = "Snapshot wiederherstellen";
    ls->activityVerbStepOver   = "Step Over";
    ls->activityVerbStepOut    = "Step Out";
    ls->activityVerbRunUntilStop = "bis Stopp ausführen";
    ls->activityVerbBreakClearAll = "alle Breakpoints entfernen";
    ls->activityVerbScreenText = "Bildschirmtext lesen";
    ls->activityVerbSnapshotDelete = "Snapshot löschen";
    ls->activityVerbMemorySave = "Speicher sichern";
    ls->menuToolsDebugger        = "Debugger";               
    ls->menuToolsTrainer         = "Trainer";                
    ls->menuToolsTraceLogger     = "Trace Logger";           

    ls->menuFile                 = "File";
    ls->menuRun                  = "Run";
    ls->menuWindow               = "Window";
    ls->menuOptions              = "Options";
    ls->menuTools                = "Tools";
    ls->menuHelp                 = "Help";


    //----------------------
    // Dialog related lines
    //----------------------

    ls->dlgOK                    = "OK";
    ls->dlgOpen                  = "Öffnen";
    ls->dlgCancel                = "Abbrechen";
    ls->dlgYes                   = "Ja";
    ls->dlgNo                    = "Nein";
    ls->dlgSave                  = "Speichern";
    ls->dlgSaveAs                = "Speichern als ...";
    ls->dlgRun                   = "Start";
    ls->dlgClose                 = "Schließen";

    ls->dlgLoadRom               = "blueMSX+ - Wähle ein ROM-Image aus";
    ls->dlgLoadDsk               = "blueMSX+ - Wähle ein DSK-Image aus";
    ls->dlgLoadCas               = "blueMSX+ - Wähle ein CAS-Image aus";
    ls->dlgLoadRomDskCas         = "blueMSX+ - Wähle ein ROM-, DSK- oder CAS-File zum Laden aus";
    ls->dlgLoadRomDesc           = "Wähle ein ROM-Image aus:";
    ls->dlgLoadDskDesc           = "Wähle ein DISK-Image aus:";
    ls->dlgLoadCasDesc           = "Wähle ein CASSETTEN-Image aus:";
    ls->dlgLoadRomDskCasDesc     = "Wähle ein ROM-, DSK- oder CAS-File zum Laden aus:";
    ls->dlgLoadState             = "Lade CPU-Status";
    ls->dlgLoadVideoCapture      = "Lade Video-Aufnahme";              // New in 2.6
    ls->dlgSaveState             = "Speichere CPU-Status";
    ls->dlgSaveCassette          = "blueMSX+ - Speichere Tape-Image";
    ls->dlgSaveVideoClipAs       = "Speichere Videoclip als ...";      // New in 2.6 -- "Save video clip as ...";
    ls->dlgSaveCaptureAudio      = "Audio-Aufnahme speichern unter";
    ls->dlgSaveCaptureVideo      = "Video-Aufnahme speichern unter";
    ls->dlgSaveCaptureReplay     = "Replay speichern unter";
    ls->dlgSaveCaptureScreenshot = "Bildschirmfoto speichern unter";
    ls->dlgAmountCompleted       = "Amount completed:";                // New in 2.6 -- "Amount completed:";
    ls->dlgInsertRom1            = "ROM-Cartridge in Slot 1 einfügen";
    ls->dlgInsertRom2            = "ROM-Cartridge in Slot 2 einfügen";
    ls->dlgInsertDiskA           = "Disketten-Image in Laufwerk A einfügen";
    ls->dlgInsertDiskB           = "Disketten-Image in Laufwerk B einfügen";
    ls->dlgInsertCas             = "Cassette einfügen";
    ls->dlgCreateCas             = "Neues Cassetten-Image erstellen";
    ls->dlgInsertHarddisk        = "Festplatte einfügen"; // "Harddisk einfügen";                   
    ls->dlgRomType               = "ROM-Typ:";
    ls->dlgDiskSize              = "Diskettengröße:";                  // New in 2.6 -- "Disk Size:";

    ls->dlgTapeTitle             = "blueMSX+ - Bandposition";
    ls->dlgTapeFrameText         = "Bandposition";
    ls->dlgTapeCurrentPos        = "Aktuelle Position";
    ls->dlgTapeTotalTime         = "Gesamtzeit";
    ls->dlgTapeSetPosText        = "Bandposition:";
    ls->dlgTapeCustom            = "Zeige anwenderspezifische Files";
    ls->dlgTabPosition           = "Position";
    ls->dlgTabType               = "Typ";
    ls->dlgTabFilename           = "Filename";
    ls->dlgZipReset              = "Reset nach Einfügen";

    ls->dlgPhysDriveTitle       = "blueMSX+ - Physisches Laufwerk";
    ls->dlgPhysDriveChoose      = "Wählen Sie das Wechsellaufwerk, das eingefügt werden soll:";
    ls->dlgPhysDriveNone        = "Es wurde kein Wechsellaufwerk gefunden.";
    ls->dlgPhysDriveWarning     = "Für den direkten Zugriff auf ein physisches Laufwerk sind Administratorrechte erforderlich.\n\n"
                                  "Solange das Laufwerk in blueMSX+ eingefügt ist, kann Windows nicht darauf zugreifen. Vorgänge auf der MSX-Seite, aber auch ein Fehler im Emulator oder ein Absturz während des Schreibens können das Dateisystem und die Daten auf dem Laufwerk beschädigen oder löschen. Sichern Sie wichtige Daten vorher.\n\n"
                                  "Ziehen Sie das Laufwerk nicht ab, bevor Sie es ausgeworfen haben.";
    ls->dlgPhysDriveNoWarning   = "Diese Warnung nicht mehr anzeigen";
    ls->dlgPhysDriveContinue    = "Fortfahren";
    ls->dlgPhysDriveInUse       = "Das Laufwerk wird von Windows oder einem anderen Programm verwendet. Schließen Sie die Dateien und Fenster, die es verwenden, und versuchen Sie es erneut.";
    ls->dlgPhysDriveFailed      = "Das Laufwerk konnte nicht geöffnet werden.";
    ls->infoRewindNoMedium      = "Zurückspulen ist nicht verfügbar, solange ein physisches Laufwerk eingefügt ist oder Änderungen des MSX an einem Directory noch nicht in das Directory geschrieben sind.";
    ls->infoRewindNoNetwork     = "Zurückspulen ist nicht verfügbar, während das Netzwerk verwendet wird oder kurz danach.";

    ls->dlgAboutTitle            = "Über blueMSX+";

    ls->dlgLangLangText          = "blueMSX+ - Sprachauswahl"; // "Wähle die Sprache aus, die blueMSX+ benutzen soll.";
    ls->dlgLangLangTitle         = "blueMSX+ - Sprache";

    ls->dlgAboutAbout            = "ÜBER\r\n====";
    ls->dlgAboutVersion          = "Version:";
    ls->dlgAboutBuildNumber      = "Hergestellt:";
    ls->dlgAboutBuildDate        = "Datum:";
    ls->dlgAboutCreat            = "von Daniel Vik";
    ls->dlgAboutDevel            = "ENTWICKLER\r\n========";
    ls->dlgAboutThanks           = "BESONDEREN DANK AN\r\n============";       // New in 2.7 (retranslate, see english)
    ls->dlgAboutLisence          = "LIZENZ\r\n"
                                   "======\r\n\r\n"
                                   "Diese Software wird ''wie sie ist'' zur Verfügung gestellt, ohne jegliche Garantie. "
                                   "In keinem Fall wird der Autor/werden die Autoren haftpflichtig für irgendwelche Schäden,"
                                   "die aus dem Gebrauch dieser Software entstehen könnten.\r\n\r\n"
                                   "Besuchen Sie www.bluemsx.com, um nähere Details zu erfahren.";

    ls->dlgSavePreview           = "Zeige Vorschau";
    ls->dlgSaveDate              = "Eingesparte Zeit:";

    ls->dlgRenderVideoCapture    = "blueMSX+ - Videowiedergabe ...";  // New in 2.6 -- "blueMSX+ - Rendering Video Capture ...";


    //----------------------
    // Properties related lines
    //----------------------

    ls->propTitle                = "blueMSX+ - Eigenschaften";
    ls->propEmulation            = "Emulation";
    ls->propD3D                  = "Direct3D";
    ls->propVideo                = "Video";
    ls->propSound                = "Sound";
    ls->propMidi                 = "MIDI";
    ls->propControls             = "Controls";
    ls->propPerformance          = "Performance";
    ls->propEffects              = "Effekte";             // New in 2.9
    ls->propSettings             = "Einstellungen";
    ls->propFile                 = "Files";
    ls->propDisk                 = "Disks";              // New in 2.7
    ls->propPorts                = "Ports";
    
    ls->propEmuGeneralGB         = "Allgemeines ";
    ls->propEmuFamilyText        = "MSX-Maschine:";
    ls->propEmuMemoryGB          = "Memory ";
    ls->propEmuRamSizeText       = "RAM-Größe:";                      // "RAM size:";
    ls->propEmuVramSizeText      = "VRAM-Größe:";                     // "VRAM size:";
    ls->propEmuSpeedGB           = "Emulationsgeschwindigkeit ";
    ls->propEmuSpeedText         = "Emulator-Kern:";
    ls->propEmuVdpCmdSpeedText  = "VDP-Befehl-Wartezeit:";
    ls->propEmuFrontSwitchGB     = "Panasonic-Schalter";              // "Panasonic Switches ";
    ls->propEmuFrontSwitch       = " Frontschalter";                  // " Front Switch";
    ls->propEmuNoSpriteLimits   = " Sprite-Beschränkung deaktivieren";  // New in 2.9
    ls->propEnableMsxKeyboardQuirk = " MSX-Tastatureigenart emulieren";  // New in 2.9
    ls->propEmuBoostText         = "Gerätezugriff beschleunigen:";
    ls->propEmuFdcTiming         = " FDD";
    ls->propEmuCasBoost          = " Kassette";
    ls->propEmuHddSdBoost       = " HDD/SD-Karte";
    ls->propEmuReversePlay      = " Rückwärtswiedergabe aktivieren"; // New in 2.8.3
    ls->propEmuPauseSwitch       = " Unterbrechungstaste";
    ls->propEmuAudioSwitch       = " MSX-AUDIO-Cartridge-Schalter";
    ls->propVideoFreqText        = "Videofrequenz:";
    ls->propVideoFreqAuto        = "Auto";
    ls->propSndOversampleText    = "Oversample:";
    ls->propSndYkInGB            = "YK-01/YK-10/YK-20 In ";                
    ls->propSndMidiInGB          = "MIDI-In ";
    ls->propSndMidiOutGB         = "MIDI-Out ";
    ls->propSndMidiChannel       = "MIDI-Channel:";                      
    ls->propSndMidiAll           = "All";                                

    ls->propMonMonGB             = "Monitor ";
    ls->propMonTypeText          = "Typ des Monitors:";
    ls->propMonEmuText           = "Monitoremulation:";
    ls->propVideoTypeText        = "Videotyp:";
    ls->propMonHorizStretch      = " Horizontale Ausdehnung";
    ls->propMonVertStretch       = " Vertikale Ausdehnung";
    ls->propMonDeInterlace       = " De-interlace";
    ls->propBlendFrames          = " Folge-Frames mischen";
    ls->propMonBrightness        = "Helligkeit:";
    ls->propMonContrast          = "Kontrast:";
    ls->propMonSaturation        = "Sättigung:";
    ls->propMonGamma             = "Gamma:";
    ls->propMonScanlines         = " Scanlines:";
    ls->propMonScanlinesBright   = "Hellig.-komp.:";
    ls->propMonScanlinesBrightAuto  = " Auto";
    ls->propMonScanlinesShape    = "Voreinst.:";
    ls->propMonScanlinesDepth    = "Tiefe:";
    ls->propMonScanlinesSharpness  = "Schärfe:";
    ls->enumScanShapeGentle      = "Sanft";
    ls->enumScanShapeStandard    = "Standard";
    ls->enumScanShapeSharp       = "Scharf";
    ls->enumScanShapeTrinitron   = "Trinitron";
    ls->enumScanShapeCustom      = "Benutzerd.";
    ls->propMonHdrEnable         = "HDR";
    ls->propMonHdrPaperWhite     = "Weiß-Helligkeit:";
    ls->propMonHdrSystemMode     = "System-HDR-Modus:";
    ls->propMonHdrRestartHint    = "blueMSX neu starten, um die HDR-Moduseinstellung zu übernehmen.";
    ls->propMonHdrRecord         = " In HDR aufnehmen";
    ls->propMonColorGhosting     = " RF-Modulator:";
    ls->propMonEffectsGB         = "Effekte ";

    ls->propPerfVideoDrvGB       = "Video-Treiber ";
    ls->propPerfVideoDispDrvText = "Display-Treiber:";
    ls->propPerfFrameSkipText    = "Frame skipping:";
    ls->propPerfAudioDrvGB       = "Audio-Treiber ";
    ls->propPerfAudioDrvText     = "Sound-Treiber:";
    ls->propPerfAudioBufSzText   = "Größe des Sound-Buffers:";
    ls->propPerfAudioBufSzActualFmt = "(tatsächlicher Puffer: %u ms)";
    ls->propPerfEmuGB            = "Emulation ";
    ls->propPerfSyncModeText     = "SYNC-Mode:";
    ls->propFullscreenResText    = "Bildschirmauflösung:";

    ls->propSndChipEmuGB         = "Emulation des Soundchips ";
    ls->propSoundChipsActive     = "Aktives Backend:";
    ls->propSoundChipsHint       = "Mehrere aktive Backends erlauben A/B-Vergleich zur Laufzeit.";
    ls->propSoundChipsYm2413GB   = " MSX-MUSIC Backend ";
    ls->propSoundChipsY8950GB    = " MSX-AUDIO Backend ";
    ls->propSndOpllAnalogText    = "Analogfilter:";
    ls->propSndOpllAnalogLpfText = "LPF-Grenzfrequenz:";
    ls->enumOpllFilterOff        = "Aus";
    ls->enumOpllFilterBright     = "Hell (LPF 12 kHz)";
    ls->enumOpllFilterClear      = "Klar (LPF 8 kHz)";
    ls->enumOpllFilterStandard   = "Standard (LPF 5 kHz)";
    ls->enumOpllFilterSoft       = "Weich (LPF 3.5 kHz)";
    ls->enumOpllFilterMellow     = "Warm (LPF 2.3 kHz)";
    ls->enumOpllFilterCustom     = "Benutzerd.";
    ls->propSndMsxMusic          = " MSX-MUSIC";
    ls->propSndMsxAudio          = " MSX-AUDIO";
    ls->propSndMoonsound         = " MoonSound";
    ls->propSndMt32ToGm          = " Bilde MT-32 Instrumente auf General MIDI ab"; // " Map MT-32 instruments to General MIDI";

    ls->propPortsLptGB           = "Paralleler Port ";
    ls->propPortsComGB           = "Serielle Ports ";
    ls->propPortsLptText         = "Port:";
    ls->propPortsCom1Text        = "Port 1:";
    ls->propPortsNone            = "Nichts";
    ls->propPortsSimplCovox      = "SiMPL / Covox DAC";
    ls->propPortsFile            = "In Datei schreiben";
    ls->propPortsComFile         = "Zu Datei senden";
    ls->propPortsOpenLogFile     = "Öffne Log-Datei";
    ls->propPortsEmulateMsxPrn   = "Emulation:";

    ls->propSetFileHistoryGB     = "File History ";
    ls->propSetFileHistorySize   = "Anzahl der Elemente in der File-History:";
    ls->propSetFileHistoryClear  = "Lösche History";
    ls->propFileTypes            = " .rom/.dsk/.cas/.sta im \"Öffnen mit\"-Menü registrieren";
    ls->propOpenDefaultApps      = "Windows-Standard-Apps öffnen";
    ls->propWindowsEnvGB         = "Windows-Environment "; 
    ls->propSetScreenSaver       = " Bildschirm an, wenn blueMSX+ läuft (kein Aus/Ruhe/Schoner)";
    ls->propPriorityBoost        = " Windows-Spielplaner (MMCSS) für die Emulation verwenden";
    ls->propScreenshotPng        = " Benutze Portable Network Graphics (.png) Screenshots";  
    ls->propEjectMediaOnExit    = " Eject media when blueMSX+ exits";        // New in 2.8
    ls->propClearHistory         = "Wollen Sie die File-History wirklich löschen?"; // "Sind Sie sicher, daß Sie die File-History löschen wollen?";
    ls->propOpenRomGB            = "Öffne ROM-Dialog ";
    ls->propDefaultRomType       = "Voreingestellter ROM-Typ:";
    ls->propGuessRomType         = "ROM-Typ erraten";

    ls->propSettDefSlotGB        = "Ziehen und Ablegen "; // "Drag and Drop ";
    ls->propSettDefSlots         = "ROM einfügen in:";
    ls->propSettDefSlot          = " Slot";
    ls->propSettDefDrives        = "Disketten einfügen in:";
    ls->propSettDefDrive         = " Drive";

    ls->propThemeGB              = "Theme ";
    ls->propTheme                = "Theme:";
    ls->propThemeNone            = "Kein Theme (nur Fenster)";
    ls->propMenuBar              = "Menüleiste:";
    ls->propMenuBarAlways        = "Immer sichtbar";
    ls->propMenuBarHover         = "Bei Zeiger am oberen Rand sichtbar";
    ls->propMenuBarHidden        = "Ausgeblendet";
    ls->sysMenuShowMenuBar       = "Menüleiste anzeigen";

    ls->propCdromGB              = "CDROM ";            // New in 2.7
    ls->propCdromMethod          = "Zugriffsmethode:";  // New in 2.7 -- "Access Method:";
    ls->propCdromMethodNone      = "Keine";             // New in 2.7 -- "None";
    ls->propCdromMethodIoctl     = "IOCTL";             // New in 2.7
    ls->propCdromMethodAspi      = "ASPI";              // New in 2.7
    ls->propCdromDrive           = "Laufwerk:";         // New in 2.7 -- "Drive:";

    ls->propD3DParametersGB         = "Parameter ";                // New in 2.9
    ls->propD3DAspectRatioText      = "Seitenverhältnis";               // New in 2.9
    ls->propD3DScalingFilterText     = "Skalierungsfilter";
    ls->propD3DExtendBorderColorText    = " Randfarbe erweitern";   // New in 2.9

    ls->propD3DCroppingGB               = "Zuschnitt ";              // New in 2.9
    ls->propD3DCroppingTypeText         = "Zuschnitttyp:";         // New in 2.9
    ls->propD3DCroppingLeftText         = "Links:";                  // New in 2.9
    ls->propD3DCroppingRightText        = "Rechts:";                 // New in 2.9
    ls->propD3DCroppingTopText          = "Oben:";                   // New in 2.9
    ls->propD3DCroppingBottomText       = "Unten:";                // New in 2.9


    //----------------------
    // Dropdown related lines
    //----------------------

    ls->enumVideoMonColor        = "Farbe";
    ls->enumVideoMonGrey         = "Schwarzweiß";
    ls->enumVideoMonGreen        = "Grün";
    ls->enumVideoMonAmber        = "Amber";

    ls->enumVideoTypePAL         = "PAL";
    ls->enumVideoTypeNTSC        = "NTSC";

    ls->enumVideoEmuNone         = "Nichts";
    ls->enumVideoEmuYc           = "Y/C-Kabel (scharf)";
    ls->enumVideoEmuMonitor      = "Monitor";
    ls->enumVideoEmuYcBlur       = "Verrauschtes Y/C-Kabel (scharf)";
    ls->enumVideoEmuComp         = "Composit-Signal (verwaschen)";
    ls->enumVideoEmuCompBlur     = "Verrauschtes Composit-Signal";
    ls->enumVideoEmuScale2x      = "Scale 2x";
    ls->enumVideoEmuHq2x         = "Hq2x";


    ls->enumVideoDrvDirectDrawHW = "DirectDraw HW accel."; 
    ls->enumVideoDrvDirectDraw   = "DirectDraw";
    ls->enumVideoDrvGDI          = "GDI";
    ls->enumVideoDrvD3D         = "Direct3D";

    ls->enumVideoFrameskip0      = "Nichts";
    ls->enumVideoFrameskip1      = "1 Frame";
    ls->enumVideoFrameskip2      = "2 Frames";
    ls->enumVideoFrameskip3      = "3 Frames";
    ls->enumVideoFrameskip4      = "4 Frames";
    ls->enumVideoFrameskip5      = "5 Frames";

    ls->enumD3DARAuto           = "Auto";           // New in 2.9
    ls->enumD3DARStretch        = "Strecken";        // New in 2.9
    ls->enumD3DARPAL            = "PAL";            // New in 2.9
    ls->enumD3DARNTSC           = "NTSC";           // New in 2.9
    ls->enumD3DAR11             = "1:1";            // New in 2.9
    ls->enumD3DScaleNearest          = "Nächster";
    ls->enumD3DScaleBilinear         = "Bilinear";
    ls->enumD3DScaleSharp            = "Scharf bilinear";
    ls->enumD3DScalePrescaled     = "Bilinear (2x prescale)";

    ls->enumD3DCropNone         = "Keine";           // New in 2.9
    ls->enumD3DCropMSX1         = "MSX1";           // New in 2.9
    ls->enumD3DCropMSX1Plus8    = "MSX1+8";         // New in 2.9
    ls->enumD3DCropMSX2         = "MSX2";           // New in 2.9
    ls->enumD3DCropMSX2Plus8    = "MSX2+8";         // New in 2.9
    ls->enumD3DCropCustom       = "Benutzerdefiniert";         // New in 2.9

    ls->enumSoundDrvNone         = "Kein Sound";
    ls->enumSoundDrvWMM          = "WMM-Treiber";
    ls->enumSoundDrvDirectX      = "DirectX-Treiber";
    ls->enumSoundDrvWasapi       = "WASAPI-Treiber";

    ls->enumEmuSync1ms           = "Sync am MSX refresh";
    ls->enumEmuSyncAuto          = "Automatisch (schnell)";
    ls->enumEmuSyncNone          = "Nichts";
    ls->enumEmuSyncVblank        = "Sync am PC Vertical Blank";
    ls->enumEmuAsyncVblank       = "Asynchronous PC Vblank";             

    ls->enumControlsJoyNone            = "Nichts";
    ls->enumControlsJoyMouse           = "Maus";
    ls->enumControlsJoyTetris2Dongle   = "Tetris 2-Dongle";
    ls->enumControlsJoyTMagicKeyDongle = "MagicKey-Dongle";             
    ls->enumControlsJoy2Button         = "2-Button-Joystick";                   
    ls->enumControlsJoyGunstick        = "Gun-Stick";                         
    ls->enumControlsJoyAsciiLaser      = "ASCII Plus-X Terminator Laser";      
    ls->enumControlsArkanoidPad  ="Arkanoid Pad";                   // New in 2.7.1
    ls->enumControlsJoyColeco          = "ColecoVision-Joystick";                

    ls->enumDiskMsx35Dbl9Sect    = "MSX 3.5\" Double Sided, 9 Sectors";     
    ls->enumDiskMsx35Dbl8Sect    = "MSX 3.5\" Double Sided, 8 Sectors";     
    ls->enumDiskMsx35Sgl9Sect    = "MSX 3.5\" Single Sided, 9 Sectors";     
    ls->enumDiskMsx35Sgl8Sect    = "MSX 3.5\" Single Sided, 8 Sectors";     
    ls->enumDiskSvi525Dbl        = "SVI-328 5.25\" Double Sided";           
    ls->enumDiskSvi525Sgl        = "SVI-328 5.25\" Single Sided";           
    ls->enumDiskSf3Sgl           = "Sega SF-7000 3\" Single Sided";  // New in 2.6
    ls->enumDiskSize             = "Datenträgergröße";
    ls->enumDiskFormat           = "Format:";
    ls->enumDiskFormatUnformatted= "Nicht formatiert";


    //----------------------
    // Configuration related lines
    //----------------------

    ls->confTitle                = "blueMSX+ - Editor für die Maschinenkonfiguration";
    ls->confConfigText           = "Konfiguration";
    ls->confSlotLayout           = "Slot-Layout";
    ls->confMemory               = "Memory";
    ls->confChipEmulation        = "Chip-Emulation";
    ls->confChipExtras           = "Extras";

    ls->confOpenRom              = "Öffne ROM-Image";
    ls->confSaveTitle            = "blueMSX+ - Speichere Konfiguration";
    ls->confSaveText             = "Möchten Sie die Maschinenkonfiguration überschreiben?";
    ls->confSaveAsTitle          = "Speichere Konfiguration als ...";
    ls->confSaveAsMachineName    = "Maschinenname:";
    ls->confDiscardTitle         = "blueMSX+ - Konfiguration";
    ls->confExitSaveTitle        = "blueMSX+ - Konfigurationseditor verlassen";
    ls->confExitSaveText         = "Möchten Sie die aktuellen Änderungen der Konfiguration verwerfen?";

    ls->confSlotLayoutGB         = "Slot-Layout ";
    ls->confSlotExtSlotGB        = "Externe Slots ";
    ls->confBoardGB              = "Board ";
    ls->confBoardText            = "Board-Typ:";
    ls->confSlotPrimary          = "Primary";
    ls->confSlotExpanded         = "Expanded (vier Subslots)";

    ls->confSlotCart             = "Cartridge";
    ls->confSlot                 = "Slot";
    ls->confSubslot              = "Subslot";

    ls->confMemAdd               = "Hinzufügen ...";
    ls->confMemEdit              = "Editieren ...";
    ls->confMemRemove            = "Entfernen";
    ls->confMemSlot              = "Slot";
    ls->confMemAddresss          = "Addresse";
    ls->confMemType              = "Typ";
    ls->confMemRomImage          = "ROM-Image";
    
    ls->confChipVideoGB          = "Video ";
    ls->confChipVideoChip        = "Videochip:";
    ls->confChipVideoRam         = "Video-RAM:";
    ls->confChipSoundGB          = "Sound ";
    ls->confChipPsgStereoText    = " PSG Stereo";

    ls->confCmosGB               = "CMOS ";
    ls->confCmosEnable           = " CMOS einschalten";
    ls->confCmosBattery          = " Verwende geladene Batterie";

    ls->confCpuFreqGB            = "CPU-Frequenz ";
    ls->confZ80FreqText          = "Z80-Frequenz:";
    ls->confR800FreqText         = "R800-Frequenz:";
    ls->confFdcGB                = "Floppy-Disk-Controller ";
    ls->confCFdcNumDrivesText    = "Anzahl der Laufwerke:";

    ls->confEditMemTitle         = "blueMSX+ - Edit Mapper";
    ls->confEditMemGB            = "Mapper Details ";
    ls->confEditMemType          = "Typ:";
    ls->confEditMemFile          = "File:";
    ls->confEditMemAddress       = "Addresse";
    ls->confEditMemSize          = "Größe";
    ls->confEditMemSlot          = "Slot";


    //----------------------
    // Shortcut lines
    //----------------------

    ls->shortcutKey                = "Kontrollsequenz";
    ls->shortcutDescription        = "Shortcut";

    ls->shortcutSaveConfig         = "blueMSX+ - Speichere Konfiguration";
    ls->shortcutOverwriteConfig    = "Shortcut-Konfiguration überschreiben:"; // "Möchten Sie die Shortcut-Konfiguration überschreiben:";
    ls->shortcutCreateConfig       = "Neue Shortcut-Konfiguration speichern:";
    ls->shortcutExitConfig         = "blueMSX+ - Exit Shortcut-Editor";
    ls->shortcutDiscardConfig      = "Änderungen der aktuellen Konfiguration verwerfen?"; // "Möchten Sie die Änderungen an der aktuellen Konfiguration verwerfen?";
    ls->shortcutSaveConfigAs       = "blueMSX+ - Speichere Shortcut-Konfiguration als ...";
    ls->shortcutConfigName         = "Konfigurationsname:";
    ls->shortcutNewProfile         = "< Neues Profil >";
    ls->shortcutConfigTitle        = "blueMSX+ - Shortcut Mapping-Editor";
    ls->shortcutAssign             = "Zuweisen";
    ls->shortcutPressText          = "Drücke Shortcut-Taste(n):";
    ls->shortcutHotkeyHint         = "(bis zu 3 Tasten)";
    ls->keyboardMappedHint         = "(bis zu 3 Tasten)";
    ls->shortcutTooltipAlsoBound   = "Auch zugewiesen an: ";
    ls->keyboardKeyFormat          = "Taste %s";
    ls->keyconfigResetTab          = "Tasten dieser Seite zurücksetzen";
    ls->shortcutScheme             = "Mapping Scheme:";
    ls->shortcutCartInsert1        = "Cartridge 1 einfügen";
    ls->shortcutCartRemove1        = "Cartridge 1 entfernen";
    ls->shortcutCartInsert2        = "Cartridge 2 einfügen";
    ls->shortcutCartRemove2        = "Cartridge 2 entfernen";
    ls->shortcutSpecialMenu1       = "Zeige spezielles ROM-Menü für Cartridge 1";
    ls->shortcutSpecialMenu2       = "Zeige spezielles ROM-Menü für Cartridge 2";
    ls->shortcutCartAutoReset      = "Emulator zurücksetzen, wenn Cartridge eingefügt wird";
    ls->shortcutDiskInsertA        = "Diskette A einfügen";
    ls->shortcutDiskDirInsertA     = "Directory als Diskette A einfügen";
    ls->shortcutDiskRemoveA        = "Diskette A auswerfen";
    ls->shortcutDiskChangeA        = "Schneller Austausch von Diskette A";
    ls->shortcutDiskAutoResetA     = "Emulator zurücksetzen, wenn Diskette A eingefügt wird";
    ls->shortcutDiskInsertB        = "Diskette B einfügen";
    ls->shortcutDiskDirInsertB     = "Directory als Diskette B einfügen";
    ls->shortcutDiskRemoveB        = "Diskette B auswerfen";
    ls->shortcutCasInsert          = "Cassette einfügen";
    ls->shortcutCasEject           = "Cassette auswerfen";
    ls->shortcutCasAutorewind      = "Automatischen Bandrücklauf umschalten";     // "Toggle Auto-rewind on Cassette";
    ls->shortcutCasReadOnly        = "Read-only-Status der Cassette umschalten";  // "Toggle Read-only Cassette";
    ls->shortcutCasSetPosition     = "Bandposition festlegen";
    ls->shortcutCasRewind          = "Cassette zurückspulen";
    ls->shortcutCasSave            = "Cassetten-Image speichern";
    ls->shortcutPrnFormFeed        = "Seitenvorschub des Druckers";
    ls->shortcutCpuStateLoad       = "CPU-Status laden";
    ls->shortcutCpuStateSave       = "CPU-Status speichern";
    ls->shortcutCpuStateQload      = "Schnelladen des CPU-Status";
    ls->shortcutCpuStateQsave      = "Schnellspeichern des CPU-Status";
    ls->shortcutAudioCapture       = "Start/stop Audio-Aufnahme";         // "Start/stop audio capture"; // capture = Erfassung, to capture = erfassen ...
    ls->shortcutScreenshotOrig     = "Screenshot-Aufnahme";               // "Screenshot capture";
    ls->shortcutScreenshotSmall    = "Kleiner, ungefilterter Screenshot"; // "Small unfiltered screenshot capture";
    ls->shortcutScreenshotLarge    = "Großer, ungefilterter Screenshot";  // "Large unfiltered screenshot capture";
    ls->shortcutQuit               = "blueMSX+ verlassen";
    ls->shortcutRunPause           = "Start/Unterbrechung der Emulation";
    ls->shortcutStop               = "Emulation stoppen";
    ls->shortcutResetHard          = "Hard-Reset";
    ls->shortcutResetSoft          = "Soft-Reset";
    ls->shortcutResetClean         = "Allgemeiner Reset";
    ls->shortcutSize1x             = "1x-Fenstergröße setzen";
    ls->shortcutSize2x             = "2x-Fenstergröße setzen";
    ls->shortcutSize3x             = "3x-Fenstergröße setzen";
    ls->shortcutSize4x             = "4x-Fenstergröße setzen";
    ls->shortcutSize5x             = "5x-Fenstergröße setzen";
    ls->shortcutSize6x             = "6x-Fenstergröße setzen";
    ls->shortcutSize7x             = "7x-Fenstergröße setzen";
    ls->shortcutSize8x             = "8x-Fenstergröße setzen";
    ls->shortcutSizeFullscreen     = "Volle Bildschirmgröße einstellen";
    ls->shortcutYm2413BackendCycle = "MSX-MUSIC Audio-Backend wechseln";
    ls->shortcutY8950BackendCycle  = "MSX-AUDIO Audio-Backend wechseln";
    ls->shortcutToggleFullscren    = "Bildschirmgröße umschalten";
    ls->shortcutMenuBarToggle      = "Menüleiste anzeigen/ausblenden";
    ls->shortcutSizeMinimized      = "Fenster minimieren";
    ls->shortcutVolumeIncrease     = "Lautstärke erhöhen";
    ls->shortcutVolumeDecrease     = "Lautstärke vermindern";
    ls->shortcutVolumeMute         = "Ton abschalten";
    ls->shortcutVolumeStereo       = "Mono/Stereo umschalten";
    ls->shortcutSwitchMsxAudio     = "MSX-AUDIO umschalten";                 // "Toggle MSX-AUDIO switch";
    ls->shortcutSwitchFront        = "Panasonic-Frontschalter umschalten";   // "Toggle Panasonic front switch";
    ls->shortcutSwitchPause        = "Unterbrechungstaste umschalten";
    ls->shortcutToggleMouseLock    = "PC-Maus mit MSX verbinden/trennen";
    ls->shortcutEmuSpeedMax        = "Max. Emulationsgeschwindigkeit";
    ls->shortcutEmuPlayReverse  = "Emulation zurückspulen";                     // New in 2.8.3
    ls->shortcutEmuFrameAdvance = "Ein Bild vorwärts";
    ls->shortcutEmuAdvanceToChange = "Vorwärts bis zur nächsten Bildschirmänderung";
    ls->shortcutEmuBackFrame    = "Ein Bild zurück";
    ls->shortcutEmuBackToChange = "Zurück bis zur vorigen Bildschirmänderung";
    ls->shortcutEmuSpeedToggle     = "Max. Emulationsgeschwindigkeit umschalten";
    ls->shortcutEmuSpeedNormal     = "Normale Emulationsgeschwindigkeit";
    ls->shortcutEmuSpeedInc        = "Emulationsgeschwindigkeit erhöhen";
    ls->shortcutEmuSpeedDec        = "Emulationsgeschwindigkeit vermindern";
    ls->shortcutThemeSwitch        = "Anderes Theme";
    ls->shortcutShowEmuProp        = "Zeige Emulationseigenschaften";
    ls->shortcutShowVideoProp      = "Zeige Video-Eigenschaften";
    ls->shortcutShowAudioProp      = "Zeige Audio-Eigenschaften";
    ls->shortcutShowCtrlProp       = "Zeige Control-Eigenschaften";
    ls->shortcutShowEffectsProp = "Effekt-Eigenschaften anzeigen";     // New in 2.9
    ls->shortcutShowSettProp       = "Zeige Einstellungseigenschaften";
    ls->shortcutShowPorts          = "Zeige Ports-Eigenschaften";
    ls->shortcutShowLanguage       = "Zeige Sprachdialog";
    ls->shortcutShowMachines       = "Zeige Maschineneditor";
    ls->shortcutShowShortcuts      = "Zeige Shortcuts-Editor";
    ls->shortcutShowKeyboard       = "Zeige Keyboard-Editor";
    ls->shortcutShowMixer          = "Zeige Audio-Mixer";
    ls->shortcutShowDebugger       = "Zeige Debugger";
    ls->shortcutShowTrainer        = "Zeige Trainer";
    ls->shortcutShowHelp           = "Zeige Hilfe-Dialog";
    ls->shortcutShowAbout          = "Zeige ''About''-Dialog";
    ls->shortcutShowFiles          = "Zeige File-Eigenschaften";
    ls->shortcutToggleSpriteEnable = "Sprites zeigen/verdecken";
    ls->shortcutToggleFdcTiming    = "FDD-Beschleunigung umschalten";
    ls->shortcutToggleHddSdBoost = "HDD/SD-Beschleunigung umschalten";
    ls->shortcutToggleNoSpriteLimits = "Sprite-Beschränkung umschalten";                 // New in 2.9
    ls->shortcutEnableMsxKeyboardQuirk = "MSX-Tastatureigenart emulieren";              // New in 2.9
    ls->shortcutToggleCpuTrace     = "Freigabe/Sperren des CPU-Trace";   // "Enable/Disable CPU Trace";
    ls->shortcutVideoLoad          = "Replay: Aus Datei laden";             // New in 2.6 -- "Load Video Capture";
    ls->shortcutVideoPlay          = "Replay: Letzte Aufnahme abspielen";  // New in 2.6 -- "Play Last Video Capture";
    ls->shortcutVideoRecord        = "Replay: Aufnehmen";         // New in 2.6 -- "Record Video Capture";
    ls->shortcutVideoStop          = "Replay: Stoppen";           // New in 2.6 -- "Stop Video Capture";
    ls->shortcutVideoRender        = "Replay: Als Video exportieren";            // New in 2.6 -- "Render Video File";


    //----------------------
    // Keyboard config lines
    //----------------------

    ls->keyconfigSelectedKey     = "Ausgewählte Taste:";    // "Selected Key:";
    ls->keyconfigMappedTo        = "Abgebildet auf:";       // "Mapped To:";
    ls->keyconfigMappingScheme   = "Abbildungsschema:";     // "Mapping Scheme:";

    
    //----------------------
    // Rom type lines
    //----------------------

    ls->romTypeStandard          = "Standard";
    ls->romTypeZenima80          = "Zemina 80 in 1";
    ls->romTypeZenima90          = "Zemina 90 in 1";
    ls->romTypeZenima126         = "Zemina 126 in 1";
    ls->romTypeSccMirrored       = "SCC mirrored";
    ls->romTypeSccExtended       = "SCC extended";
    ls->romTypeKonamiGeneric     = "Konami Generic";
    ls->romTypeMirrored          = "Mirrored ROM";
    ls->romTypeNormal            = "Normal ROM";
    ls->romTypeDiskPatch         = "Normal + Disk Patch";
    ls->romTypeCasPatch          = "Normal + Cassette Patch";
    ls->romTypeTc8566afFdc       = "TC8566AF Disk Controller";
    ls->romTypeTc8566afTrFdc     = "TC8566AF Turbo-R Disk Controller";
    ls->romTypeMicrosolFdc       = "Microsol Disk Controller";
    ls->romTypeNationalFdc       = "National Disk Controller";
    ls->romTypePhilipsFdc        = "Philips Disk Controller";
    ls->romTypeSvi707Fdc         = "SVI-707 Disk Controller";
    ls->romTypeSvi738Fdc         = "SVI-738 Disk Controller";
    ls->romTypeMappedRam         = "Mapped RAM";
    ls->romTypeMirroredRam1k     = "1kB Mirrored RAM";
    ls->romTypeMirroredRam2k     = "2kB Mirrored RAM";
    ls->romTypeNormalRam         = "Normal RAM";
    ls->romTypeTurborPause       = "Turbo-R Pause";
    ls->romTypeF4deviceNormal    = "F4 Device Normal";
    ls->romTypeF4deviceInvert    = "F4 Device Inverted";
    ls->romTypeTurborTimer       = "Turbo-R Timer";
    ls->romTypeNormal4000        = "Normal 4000h";
    ls->romTypeNormalC000        = "Normal C000h";
    ls->romTypeExtRam            = "External RAM";
    ls->romTypeExtRam16         = "16kB External RAM";
    ls->romTypeExtRam32         = "32kB External RAM";
    ls->romTypeExtRam48         = "48kB External RAM";
    ls->romTypeExtRam64         = "64kB External RAM";
    ls->romTypeExtRam512         = "512kB External RAM";
    ls->romTypeExtRam1mb         = "1MB External RAM";
    ls->romTypeExtRam2mb         = "2MB External RAM";
    ls->romTypeExtRam4mb         = "4MB External RAM";
    ls->romTypeSvi328Cart        = "SVI-328 Cartridge";
    ls->romTypeSvi328Fdc         = "SVI-328 Disk Controller";
    ls->romTypeSvi328RsIde       = "SVI-328 RS IDE";
    ls->romTypeSvi328Prn         = "SVI-328 Printer";
    ls->romTypeSvi328Uart        = "SVI-328 Serial Port";
    ls->romTypeSvi328col80       = "SVI-328 80 Column Card";
    ls->romTypeSvi727col80       = "SVI-727 80 Column Card";
    ls->romTypeColecoCart        = "Coleco Cartridge";
    ls->romTypeSg1000Cart        = "SG-1000 Cartridge";
    ls->romTypeSc3000Cart        = "SC-3000 Cartridge";
    ls->romTypeMsxPrinter        = "MSX Printer";
    ls->romTypeTurborPcm         = "Turbo-R PCM Chip";
    ls->romTypeNms8280Digitiz    = "Philips NMS-8280 Digitizer";
    ls->romTypeHbiV1Digitiz      = "Sony HBI-V1 Digitizer";
    
    
    //----------------------
    // Debug type lines
    // Note: Only needs translation if debugger is translated
    //----------------------

    ls->dbgMemVisible            = "Visible Memory";
    ls->dbgMemRamNormal          = "Normal";
    ls->dbgMemRamMapped          = "Mapped";
    ls->dbgMemYmf278             = "YMF278 Sample RAM";
    ls->dbgMemAy8950             = "AY8950 Sample RAM";
    ls->dbgMemScc                = "Memory";

    ls->dbgCallstack             = "Callstack";

    ls->dbgRegs                  = "Registers";
    ls->dbgRegsCpu               = "CPU Registers";
    ls->dbgRegsYmf262            = "YMF262 Registers";
    ls->dbgRegsYmf278            = "YMF278 Registers";
    ls->dbgRegsAy8950            = "AY8950 Registers";
    ls->dbgRegsYm2413            = "YM2413 Registers";

    ls->dbgDevRamMapper          = "RAM Mapper";
    ls->dbgDevRam                = "RAM";
    ls->dbgDevF4Device           = "F4 Device";
    ls->dbgDevKorean80           = "Korean 80";
    ls->dbgDevKorean90           = "Korean 90";
    ls->dbgDevKorean128          = "Korean 128";
    ls->dbgDevFdcMicrosol        = "Microsol FDC";
    ls->dbgDevPrinter            = "Printer";
    ls->dbgDevSviFdc             = "SVI FDC";
    ls->dbgDevSviPrn             = "SVI Printer";
    ls->dbgDevSvi80Col           = "SVI 80 Column";
    ls->dbgDevRtc                = "RTC";
    ls->dbgDevTrPause            = "TR Pause";


    //----------------------
    // Debug type lines
    // Note: Can only be translated to european languages
    //----------------------
    ls->aboutScrollThanksTo      = "Vielen Dank an: ";
    ls->aboutScrollAndYou        = "und SIE !!!!";
};

#endif

