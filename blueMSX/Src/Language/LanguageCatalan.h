/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Language/LanguageCatalan.h,v $
**
** $Revision: 1.8 $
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
#ifndef LANGUAGE_CATALAN_H
#define LANGUAGE_CATALAN_H

#include "LanguageStrings.h"
 
void langInitCatalan(LanguageStrings* ls) 
{
    //----------------------
    // Language lines
    //----------------------

    ls->langCatalan             = "Català";
    ls->langChineseSimplified   = "Xinès simplificat";
    ls->langChineseTraditional  = "Xinès tradicional";
    ls->langDutch               = "Neerlandès";
    ls->langEnglish             = "Anglès";
    ls->langFinnish             = "Finlandès";
    ls->langFrench              = "Francès";
    ls->langGerman              = "Alemany";
    ls->langItalian             = "Italià";
    ls->langJapanese            = "Japonès";
    ls->langKorean              = "Koreà";
    ls->langPolish              = "Polonès";
    ls->langPortuguese          = "Portuguès";
    ls->langRussian             = "Rus";            // v2.8
    ls->langSpanish             = "Espanyol";
    ls->langSwedish             = "Suec";


    //----------------------
    // Generic lines
    //----------------------

    ls->textDevice              = "Dispositiu:";
    ls->textFilename            = "Nom del fitxer:";
    ls->textFile                = "Fitxer";
    ls->textNone                = "Cap";
    ls->textUnknown             = "Desconegut";


    //----------------------
    // Warning and Error lines
    //----------------------

    ls->warningTitle            = "blueMSX+ - Avís";
    ls->warningDiscardChanges   = "Voleu descartar els canvis?";
    ls->warningOverwriteFile    = "Voleu sobreescriure el fitxer?:";
    ls->warningStateOldFormat   = "Aquest és un estat desat en format antic. Pot no reprendre correctament. Voleu carregar-lo igualment?";
    ls->errorTitle              = "blueMSX+ - Error";
    ls->errorEnterFullscreen    = "No s'ha pogut entrar en el mode pantalla completa.           \n";
    ls->errorDirectXFailed      = "No s'ha pogut crear els objectes DirectX.           \nFent servir GDI.\nComprobeu les propietat del vídeo.";
    ls->errorNoRomInZip         = "No s'ha pogut trobar un fitxer .rom dins de l'arxiu zip.";
    ls->errorNoDskInZip         = "No s'ha pogut trobar un fitxer .dsk dins de l'arxiu zip.";
    ls->errorCreateDiskImage    = "No s'ha pogut crear el fitxer d'imatge de disc.";
    ls->errorCreateTapeImage    = "No s'ha pogut crear el fitxer d'imatge de cinta.";
    ls->errorNoCasInZip         = "No s'ha pogut trobar un fitxer .cas dins de l'arxiu zip.";
    ls->errorUnknownFileType    = "No es pot obrir el fitxer: el tipus de fitxer és desconegut.";
    ls->errorCartV9968WithV9990 = "El cartutx V9968 no es pot inserir alhora que un GFX9000 o un Video9000, ja que tots dos prenen el control de la pantalla. Traieu primer l'altre cartutx.";
    ls->errorCartTwice          = "El cartutx %s no es pot inserir a les dues ranures alhora, ja que tots dos farien servir els mateixos ports d'E/S. Traieu primer l'altre cartutx.";
    ls->errorCartTwiceEthernet  = "El cartutx %s no es pot inserir a les dues ranures alhora, ja que tots dos farien servir la mateixa interfície Ethernet. Traieu primer l'altre cartutx.";
    ls->errorCartTwiceSaveFile  = "El cartutx %s no es pot inserir a les dues ranures alhora, ja que tots dos farien servir el mateix fitxer de dades desades. Traieu primer l'altre cartutx.";
    ls->errorCartBuiltIn        = "Aquesta màquina té %s integrat; no es pot inserir com a cartutx.";
    ls->errorCartBuiltInRemoved = "Aquesta màquina té %s integrat; s'ha tret el cartutx.";
    ls->errorDirDiskTooLarge    = "%d fitxer(s) no han cabut al disc i s'han omès.";
    ls->errorDirDiskOnline      = "S'han omès %d fitxer(s) disponibles només en línia. Feu-los disponibles en aquest dispositiu per incloure'ls.";
    ls->errorDirDiskSubdirs     = "S'han omès %d directoris perquè el format triat no els admet.";
    ls->errorDirDiskUnreadable  = "No s'ha pogut inserir el directori perquè no s'ha pogut llegir:\n%s";
    ls->dlgDirWriteSummary      = "L'MSX ha modificat el contingut d'aquest directori:\n%s\n\nFitxers nous: %d\nFitxers modificats: %d\nFitxers esborrats (moguts a .blueMSX-trash): %d\nOmesos: %d\n\nVoleu escriure els canvis al directori?";
    ls->dlgDirWriteMass         = "S'han esborrat la majoria dels fitxers. Pot ser que l'MSX hagi formatat el volum.";
    ls->dlgDirWriteApply        = "Escriu";
    ls->dlgDirWriteDiscard      = "Descarta";
    ls->dlgDirWriteDiscardSure  = "Segur que voleu descartar els canvis que ha fet l'MSX? No es podran recuperar.";
    ls->errorDirWriteInvalid    = "Els canvis que l'MSX ha fet en aquest directori no es poden escriure, perquè el sistema de fitxers del disc (la FAT i els directoris) està escrit a mitges o malmès:\n%s\n\nSi és possible que l'MSX encara estigués escrivint al disc, trieu No, espereu que acabi (l'indicador de l'MSX-DOS o l'Ok del BASIC) i torneu-ho a provar. Si l'MSX ha formatat o ha tornat a particionar el disc, els canvis no es poden escriure.\n\nVoleu descartar els canvis?";
    ls->errorDirWriteFailed     = "%d element(s) no s'han pogut escriure. El fitxer log.txt d'aquest directori els enumera:\n%s";
    ls->errorDirWriteHost       = "Els canvis fets per l'MSX no s'han pogut escriure en aquest directori:\n%s\n\nPot ser que el directori sigui només de lectura o que el disc sigui ple.\n\nVoleu descartar els canvis?";
    ls->infoDirWriteState       = "L'MSX funciona a partir d'un estat desat. Els canvis d'aquest directori no s'hi escriuran fins que l'MSX s'hagi apagat i tornat a engegar.";
    ls->infoDirMemory           = "La memòria necessària per conservar els canvis al directori ja supera els %d MB.";
    ls->errorNoHelp             = "No s'ha pogut obrir el manual de blueMSX+.";
    ls->errorStartEmu           = "No s'ha pogut iniciar l'emulador MSX.";
    ls->errorStartEmuNoMachine           = "No hi ha cap màquina MSX configurada per a l'emulació. Trieu-ne una a Opcions -> Emulació -> Màquina MSX.";
    ls->errorStartEmuMachinesDirMissing  = "No s'ha trobat la carpeta Machines.";
    ls->errorStartEmuUseOwnMachinesDir   = "Voleu utilitzar a partir d'ara la carpeta Machines següent?";
    ls->errorStartEmuMachineNotFound     = "No s'ha pogut trobar la configuració de màquina seleccionada '%s'.";
    ls->errorStartEmuConfigInvalid       = "No s'ha pogut llegir config.ini de la configuració de màquina '%s'. El fitxer pot estar malmès o provenir d'una versió incompatible.";
    ls->errorMissingFiles       = "No s'han pogut carregar els següents fitxers:";
    ls->errorSharedRomsFailed   = "No s'ha pogut carregar des de Shared Roms:";
    ls->errorFileUnusable       = " (contingut no coincident)";
    ls->errorFlashInvalid       = "Les dades desades de %s estan malmeses i no s'han pogut carregar.";
    ls->errorFlashSramSize      = "Les dades desades de %s no tenen la mida correcta i no s'han pogut carregar.";
    ls->errorFlashUnreadable    = "No s'han pogut obrir les dades desades de %s. Potser un altre programa les fa servir.";
    ls->errorFlashNotKept       = "Es pot iniciar igualment, però el que deseu no es conservarà.";
    ls->errorFlashFixFile       = "Per solucionar-ho, elimineu o moveu el fitxer següent i torneu a iniciar.";
    ls->errorFlashFixInUse      = "Per solucionar-ho, tanqueu el programa que fa servir el fitxer següent i torneu a iniciar.";
    ls->errorFlashUnwritable    = "No s'han pogut escriure les dades desades de %s.";
    ls->errorFlashFixWritable   = "Per solucionar-ho, assegureu-vos que es pot escriure al fitxer següent i torneu a iniciar.";
    ls->errorPortableReadonly   = "El dispositiu portàtil és de només lectura";
    ls->errorMidiOpenFailed     = "No s'ha pogut obrir el dispositiu MIDI '%s'. Potser l'usa una altra aplicació.";
    ls->infoTitle               = "blueMSX+ Informació";
    ls->infoGameReaderNoDll     = "Cal MSXGr.dll per utilitzar el MSX Game Reader.\nLa DLL original d'ASCII no funciona al Windows actual, així que instal·leu MSXGr-WinUSB (per Sebbeug) o feu servir el MSX Game Reader - Web Dumper (per Kunihiko Ohnaka).";
    ls->infoGameReaderNoDevice  = "No s'ha trobat cap MSX Game Reader per a la ranura de cartutx %d. Comproveu que estigui ben connectat.";
    ls->dlgGameReaderGetDll     = "Obre la baixada de MSXGr-WinUSB";
    ls->dlgGameReaderWebDumper  = "Obre el Web Dumper";
    ls->infoColorDepth          = "blueMSX+ funciona millor amb 16 o 32 bits de profunditat de color.";
    ls->errorKeyboardThemeMissing = "No s'ha pogut trobar el tema de l'editor de teclat.";
    ls->errorMixerThemeMissing    = "No s'ha pogut trobar el tema del mesclador.";
    ls->errorRecorderTitle      = "blueMSX+ - Enregistrador";
    ls->errorRecorderSaveReplay = "No s'ha pogut desar el fitxer de repetició:\n  %s\n\nComproveu que la carpeta de destinació existeix i és modificable.";
    ls->errorRecorderReplayMissing = "No s'ha trobat el fitxer de repetició:\n  %s\n\nEnregistreu una repetició abans, o utilitzeu Carrega per seleccionar un .cap existent.";
    ls->errorRecorderRequiresDX12   = "Voleu canviar el controlador de vídeo a Direct3D 12 i començar la gravació?";
    ls->errorRecorderRequiresDX12Title = "blueMSX+ - Canvi de controlador de vídeo";
    ls->infoRecorderComplete    = "Fitxer de vídeo desat:\n  %s";
    ls->infoToastSaved          = "Desat: %s";
    ls->infoToastAlreadyRecording   = "Ja s'està gravant";
    ls->errorRecorderStopped        = "La gravació de vídeo s'ha aturat per un error";
    ls->infoRecorderNothingSaved    = "No s'ha gravat res, així que no s'ha desat cap fitxer.";
    ls->errorRecorderStillSaving    = "La gravació de vídeo encara s'està desant, així que no s'ha pogut renderitzar la repetició a vídeo.";
    ls->infoToastMouseConnected    = "Ratolí PC connectat a l'MSX";
    ls->infoToastMouseDisconnected = "Ratolí PC desconnectat de l'MSX";
    ls->propControlsMouseSens      = "Sensibilitat:";
    ls->dlgRecorderPickTitle        = "blueMSX+ - Renderitza la repetició a vídeo";
    ls->dlgRecorderPickSourceCap    = "Fitxer de repetició a renderitzar (.cap):";
    ls->dlgRecorderPickOutputMp4    = "Fitxer de vídeo de sortida (.mp4):";
    ls->menuFileRecordVideo         = "Grava vídeo";
    ls->menuFileStopRecordVideo     = "Atura la gravació de vídeo";
    ls->shortcutRecordVideoStart    = "Gravar vídeo: Inicia";
    ls->shortcutRecordVideoStartAs  = "Gravar vídeo: Inicia com a";
    ls->shortcutRecordVideoStop     = "Gravar vídeo: Atura";
    ls->shortcutRecordVideoToggle   = "Gravar vídeo: Commuta";
    ls->shortcutAudioCaptureAs      = "Gravar àudio: Inicia com a";
    ls->shortcutVideoRecordAs       = "Repetició: Enregistra com a";
    ls->shortcutScreenshotAs        = "Captura: Desa com a";

    ls->propCapture                 = "Captura";
    ls->propCaptureAudioGB          = " Gravació d'àudio ";
    ls->propCaptureVideoGB          = " Gravació de vídeo ";
    ls->propCaptureScreenshotGB     = " Captura de pantalla ";
    ls->propCaptureReplayGB         = " Gravació de repetició ";
    ls->propCaptureSaveDir          = "Carpeta:";
    ls->propCaptureFormat           = "Format:";
    ls->propCaptureCodec            = "Còdec:";
    ls->propCaptureAutoName         = "Nom fitxer automàtic";
    ls->propCapturePromptName       = "Demana el nom del fitxer";
    ls->propCaptureShowToast        = "Mostra un avís en finalitzar la captura";
    ls->propCaptureSpeed            = "Velocitat d'emulació canviada:";
    ls->propCaptureSpeedShown       = "Enregistra a la velocitat vista";
    ls->propCaptureSpeedNormal      = "Enregistra a velocitat normal";


    //----------------------
    // File related lines
    //----------------------

    ls->fileRom                 = "Imatge ROM";
    ls->fileAll                 = "Tots els fitxers";
    ls->fileCpuState            = "Estat de la CPU";
    ls->fileVideoCapture        = "Captura de vídeo"; 
    ls->fileDisk                = "Imatge de disc";
    ls->fileCas                 = "Imatge de cinta";
    ls->fileAvi                 = "Videoclip";    


    //----------------------
    // Menu related lines
    //----------------------

    ls->menuNoRecentFiles       = "- no hi ha fitxers recents -";
    ls->menuInsert              = "Insereix";
    ls->menuEject               = "Expulsa";

    ls->menuCartGameReader      = "Game Reader";
    ls->menuCartIde             = "IDE";
    ls->menuCartBeerIde         = "Beer";
    ls->menuCartGIde            = "GIDE";
    ls->menuCartSunriseIde      = "Sunrise";  
    ls->menuCartScsi            = "SCSI";                // New in 2.7
    ls->menuCartMegaSCSI        = "MEGA-SCSI";           // New in 2.7
    ls->menuCartWaveSCSI        = "WAVE-SCSI";           // New in 2.7
    ls->menuCartGoudaSCSI       = "Gouda SCSI";          // New in 2.7
    ls->menuJoyrexPsg           = "Cartutx Joyrex PSG"; // New in 2.9
    ls->menuCartSCC             = "Cartutx SCC";
    ls->menuCartSCCPlus         = "Cartutx SCC-I";
    ls->menuCartFMPac           = "Cartutx FM-PAC";
    ls->menuCartPac             = "Cartutx PAC";
    ls->menuCartHBI55           = "Cartutx Sony HBI-55";
    ls->menuCartInsertSpecial   = "Insereix Especial";
    ls->menuCartMegaRam         = "MegaRAM";
    ls->menuCartExternalRam     = "RAM externa";
    ls->menuCartEseRam          = "Ese-RAM";             // New in 2.7
    ls->menuCartEseSCC          = "Ese-SCC";             // New in 2.7
    ls->menuCartMegaFlashRom    = "MegaFlashROM";      // New in 2.7
    ls->menuCartFlashCart       = "Cartutxos Flash";
    ls->menuCartSound           = "Cartutxos de so";
    ls->menuCartVdp             = "Cartutxos VDP";

    ls->menuDiskInsertNew       = "Insereix una nova imatge de disc";
    ls->menuDiskInsertPhysical  = "Insereix una unitat física";
    ls->menuDiskInsertCdrom     = "Insereix un CD-Rom";       // New in 2.7
    ls->menuDiskDirInsert       = "Insereix directori";
    ls->menuDiskAutoStart       = "Reinicia després de la inserció";
    ls->menuCartAutoReset       = "Reinicia després de la inserció/expulsió";

    ls->menuCasInsertNew        = "Insereix una nova imatge de cinta";
    ls->menuCasRewindAfterInsert= "Rebobina després de la inserció";
    ls->menuCasSaveMonitor      = "So de monitoratge en desar";
    ls->menuCasUseReadOnly      = "Utilitza una imatge de casset només lectura";
    ls->lmenuCasSaveAs          = "Anomena i desa la imatge de casset...";
    ls->menuCasSetPosition      = "Estableix la posició";
    ls->menuCasRewind           = "Rebobina";

    ls->menuVideoLoad           = "Carrega...";             
    ls->menuVideoPlay           = "Reprodueix la darrera captura";   
    ls->menuVideoRecord         = "Enregistra";              
    ls->menuVideoRecording      = "Enregistrant";           
    ls->menuVideoRecAppend      = "Enregistra (afig)";     
    ls->menuVideoStop           = "Atura";                
    ls->menuVideoRender         = "Renderitza el fitxer de vídeo";   

    ls->menuPrnFormfeed         = "Pàgina següent";

    ls->menuZoom1x              = "Finestra 1x";
    ls->menuZoom2x              = "Finestra 2x";
    ls->menuZoom3x              = "Finestra 3x";
    ls->menuZoom4x              = "Finestra 4x";
    ls->menuZoom5x              = "Finestra 5x";
    ls->menuZoom6x              = "Finestra 6x";
    ls->menuZoom7x              = "Finestra 7x";
    ls->menuZoom8x              = "Finestra 8x";
    ls->menuZoomFullscreen      = "Pantalla completa";
    
    ls->menuPropsEmulation      = "Emulació";
    ls->menuPropsVideo          = "Vídeo";
    ls->menuPropsSound          = "So";
    ls->menuPropsMidi           = "MIDI";
    ls->menuPropsControls       = "Controls";
    ls->menuPropsEffects        = "Efectes";               // New in 2.9
    ls->menuPropsSettings       = "Paràmetres";
    ls->menuPropsFile           = "Fitxers";
    ls->menuPropsDisk           = "Discs";               // New in 2.7
    ls->menuPropsLanguage       = "Idioma";
    ls->menuPropsPorts          = "Ports";
    ls->menuPropsCapture        = "Captura";
    
    ls->menuVideoSource         = "Font de la sortida de vídeo";
    ls->menuVideoSourceDefault  = "No hi ha conectada cap font de sortida de vídeo";
    ls->menuVideoChipAutodetect = "Detecció automàtica del xip de vídeo";
    ls->menuVideoInSource       = "Font de la entrada de vídeo";
    ls->menuVideoInBitmap       = "Fitxer de mapa de bits";
    
    ls->menuEthInterface        = "Interfície Ethernet"; 
    ls->menuEthAcceptOthers     = "Accepta connexions d'altres dispositius";

    ls->menuHelpHelp            = "Manual en línia";
    ls->menuHelpAbout           = "Al voltant de blueMSX+";

    ls->menuFileCart            = "Ranura de cartutx";
    ls->menuFileDisk            = "Unitat de disc";
    ls->menuFileCas             = "Casset";
    ls->menuFilePrn             = "Impressora";
    ls->menuFileLoadState       = "Carrega l'estat de la CPU";
    ls->menuFileSaveState       = "Desa l'estat de la CPU";
    ls->menuFileQLoadState      = "Carrega ràpid l'estat";
    ls->menuFileQSaveState      = "Desa ràpid l'estat";
    ls->menuFileCaptureAudio    = "Captura d'àudio";
    ls->menuFileStopAudio       = "Atura l'àudio";
    ls->menuFileCaptureVideo    = "Captura de vídeo"; 
    ls->menuFileScreenShot      = "Desa la captura de pantalla";
    ls->menuFileExit            = "Surt";

    ls->menuFileHarddisk        = "Disc dur / Targeta SD";
    ls->menuFileHarddiskNoPesent= "No hi ha controladors";
    ls->menuFileHarddiskRemoveAll= "Expulsa tots els discs durs";    // New in 2.7

    ls->menuRunRun              = "Executa";
    ls->menuRunPause            = "Posa en pausa";
    ls->menuRunStop             = "Atura";
    ls->menuRunSoftReset        = "Reinicialització suau";
    ls->menuRunHardReset        = "Reinicialització dura";
    ls->menuRunCleanReset       = "Reinicialització completa";

    ls->menuToolsMachine        = "Editor màquina";
    ls->menuToolsShortcuts      = "Editor de drecera";
    ls->menuToolsCtrlEditor     = "Controladors / editor de teclat"; 
    ls->menuToolsMixer          = "Mesclador";
    ls->menuToolsMixerDetailed  = "Mesclador detallat";
    ls->menuToolsAudioViewer    = "Visor d'àudio";
    ls->menuToolsVdpViewer      = "Visor VDP";
    ls->menuToolsControlDeck    = "Controls d'emulació";
    ls->menuToolsLoadMemory     = "Carrega de memòria";
    ls->menuToolsAgentControl   = "Control per agent";
    ls->menuToolsAgentActivity  = "Activitat de l'agent...";
    ls->menuAgentOff            = "Desactivat";
    ls->menuAgentReadOnly       = "Només lectura";
    ls->menuAgentFull           = "Complet";
    ls->activityTitle        = "blueMSX+ activitat de l'agent";
    ls->activityListening    = "Escoltant a 127.0.0.1:%d     accés: %s";
    ls->activityNotListening = "No s'escolta. Eines, Control per agent, Només lectura o Complet.";
    ls->activityStillClosing = "Encara no s'escolta: una petició d'abans de desactivar el Control per agent encara està acabant. Torneu a triar Només lectura o Complet d'aquí a un moment.";
    ls->activityNoTool       = "No hi ha cap eina connectada.";
    ls->activityRevokedTag   = "tallat";
    ls->activityConnected    = "Connectat: %s";
    ls->activityColTime      = "Hora";
    ls->activityColClient    = "Client";
    ls->activityColOperation = "Operació";
    ls->activityColTarget    = "Destinació";
    ls->activityColResult    = "Resultat";
    ls->activityFailed       = "error";
    ls->activityFailedWhy    = "error (%s)";
    ls->activityWhyNoMachine = "emulador aturat";
    ls->activityWhyNotPaused = "no està en pausa";
    ls->activityWhyBusy      = "emulador ocupat";
    ls->activityWhyBadAddress = "adreça no vàlida";
    ls->activityWhyOutOfRange = "fora de rang";
    ls->activityNotKeptSame  = "no s'ha mantingut (encara %s)";
    ls->activityNotKeptRom   = "no s'ha mantingut: ROM (encara %s)";
    ls->activityNotKeptChange = "no s'ha mantingut (%s)";
    ls->activityWhyReadOnly  = "l'accés és Només lectura";
    ls->activityWhyCutOff    = "connexió tallada";
    ls->activityWasNow       = "era %s ara %s";
    ls->activityNow          = "ara %s";
    ls->activityWas          = "era %s";
    ls->activityRefused      = "rebutjat (%s)";
    ls->activityTimedOut     = "temps d'espera esgotat";
    ls->activityInstructions = "%u instruccions";
    ls->activityCandidates   = "%u candidats";
    ls->activityLeft         = "en queden %u";
    ls->activityDropped      = "Files antigues descartades: %u";
    ls->activityVerbRead       = "llegeix";
    ls->activityVerbWrite      = "escriu";
    ls->activityVerbRun        = "reprèn";
    ls->activityVerbPause      = "posa en pausa";
    ls->activityVerbStep       = "pas";
    ls->activityVerbReset      = "reinicialització dura";
    ls->activityVerbBreakSet   = "posa punt d'interrupció";
    ls->activityVerbBreakClear = "treu punt d'interrupció";
    ls->activityVerbWatchSet   = "posa vigilància";
    ls->activityVerbWatchClear = "treu vigilància";
    ls->activityVerbHuntStart  = "inicia la cerca";
    ls->activityVerbHuntRefine = "refina la cerca";
    ls->activityVerbHuntList   = "llista coincidències";
    ls->activityVerbHuntEnd    = "acaba la cerca";
    ls->activityVerbConnect    = "connectat";
    ls->activityVerbDisconnect = "desconnectat";
    ls->activityVerbRevoked    = "tallat";
    ls->activityVerbKeyTap     = "toca tecla";
    ls->activityVerbLoadSymbols = "carrega símbols";
    ls->activityVerbUndo       = "desfés escriptura";
    ls->activityVerbSnapshot   = "desa instantània";
    ls->activityVerbRegWrite   = "canvia registre";
    ls->activityVerbBankSwitch = "canvia banc";
    ls->activityVerbScreenSave = "desa captura de pantalla";
    ls->activityVerbType       = "escriu text";
    ls->activityVerbResetSoft  = "reinicialització suau";
    ls->activityVerbKeyPress   = "prem tecla";
    ls->activityVerbKeyRelease = "deixa anar tecla";
    ls->activityVerbSnapshotRestore = "restaura instantània";
    ls->activityVerbStepOver   = "pas per sobre";
    ls->activityVerbStepOut    = "pas fora";
    ls->activityVerbRunUntilStop = "executa fins aturar-se";
    ls->activityVerbBreakClearAll = "treu tots els punts d'interrupció";
    ls->activityVerbScreenText = "llegeix text de pantalla";
    ls->activityVerbSnapshotDelete = "esborra instantània";
    ls->activityVerbMemorySave = "desa memòria";
    ls->menuToolsDebugger       = "Debugger";               
    ls->menuToolsTrainer        = "Trainer";                
    ls->menuToolsTraceLogger    = "Trace Logger";           

    ls->menuFile                = "Fitxer";
    ls->menuRun                 = "Emulació";
    ls->menuWindow              = "Finestra";
    ls->menuOptions             = "Opcions";
    ls->menuTools               = "Eines";
    ls->menuHelp                = "Ajuda";
    

    //----------------------
    // Dialog related lines
    //----------------------

    ls->dlgOK                   = "D'acord";
    ls->dlgOpen                 = "Obri";
    ls->dlgCancel               = "Cancel·la";
    ls->dlgYes                  = "Sí";
    ls->dlgNo                   = "No";
    ls->dlgSave                 = "Desa";
    ls->dlgSaveAs               = "Desa com a...";
    ls->dlgRun                  = "Executa";
    ls->dlgClose                = "Tanca";

    ls->dlgLoadRom              = "blueMSX+ - Selecciona i carrega una imatge rom";
    ls->dlgLoadDsk              = "blueMSX+ - Selecciona i carrega una imatge dsk";
    ls->dlgLoadCas              = "blueMSX+ - Selecciona i carrega una imatge cas";
    ls->dlgLoadRomDskCas        = "blueMSX+ - Selecciona i carrega una imatge rom, dsk, o cas";
    ls->dlgLoadRomDesc          = "Tria i carrega una imatge rom:";
    ls->dlgLoadDskDesc          = "Tria i carrega una imatge de disc:";
    ls->dlgLoadCasDesc          = "Tria i carrega una imatge de cinta:";
    ls->dlgLoadRomDskCasDesc    = "Tria i carrega una imatge rom, de disc o de cinta:";
    ls->dlgLoadState            = "Carrega l'estat";
    ls->dlgLoadVideoCapture     = "Load video capture";      
    ls->dlgSaveState            = "Anomena i desa l'estat...";
    ls->dlgSaveCassette         = "blueMSX+ - Desa la imatge de cinta";
    ls->dlgSaveVideoClipAs      = "Desa i anomena el videoclip...";      
    ls->dlgSaveCaptureAudio     = "Anomena i desa la gravació d'àudio";
    ls->dlgSaveCaptureVideo     = "Anomena i desa la gravació de vídeo";
    ls->dlgSaveCaptureReplay    = "Anomena i desa la repetició";
    ls->dlgSaveCaptureScreenshot = "Anomena i desa la captura";
    ls->dlgAmountCompleted      = "Quantitat completada:";          
    ls->dlgInsertRom1           = "Insereix el cartutx ROM en la ranura 1";
    ls->dlgInsertRom2           = "Insereix el cartutx ROM en la ranura 2";
    ls->dlgInsertDiskA          = "Insereix la imatge de disc en la unitat A";
    ls->dlgInsertDiskB          = "Insereix la imatge de disc en la unitat B";
    ls->dlgInsertHarddisk       = "Insereix el disc dur";
    ls->dlgInsertCas            = "Insereix una cinta de casset";
    ls->dlgCreateCas            = "Crea una nova imatge de cinta";
    ls->dlgRomType              = "Tipus Rom:";
    ls->dlgDiskSize             = "Mida del disc:";             

    ls->dlgTapeTitle            = "blueMSX+ - Posició de la cinta";
    ls->dlgTapeFrameText        = "Posició de la cinta";
    ls->dlgTapeCurrentPos       = "Posció actual";
    ls->dlgTapeTotalTime        = "Temps total";
    ls->dlgTapeSetPosText       = "Posició de la cinta:";
    ls->dlgTapeCustom           = "Mostra els fitxers personalitzats";
    ls->dlgTabPosition          = "Posició";	
    ls->dlgTabType              = "Tipus";
    ls->dlgTabFilename          = "Nom del fitxer:";
    ls->dlgZipReset             = "Reinicia en inserir-lo";

    ls->dlgPhysDriveTitle       = "blueMSX+ - Unitat física";
    ls->dlgPhysDriveChoose      = "Trieu la unitat extraïble que voleu inserir:";
    ls->dlgPhysDriveNone        = "No s'ha trobat cap unitat extraïble.";
    ls->dlgPhysDriveWarning     = "Calen drets d'administrador per accedir directament a una unitat física.\n\n"
                                  "Windows no pot accedir a la unitat mentre està inserida a blueMSX+. Les operacions des de l'MSX, així com un error de l'emulador o un tancament inesperat durant l'escriptura, poden malmetre o esborrar el sistema de fitxers i les dades de la unitat. Feu abans una còpia de seguretat de les dades importants.\n\n"
                                  "No desconnecteu la unitat abans d'expulsar-la.";
    ls->dlgPhysDriveNoWarning   = "No tornis a mostrar aquest avís";
    ls->dlgPhysDriveContinue    = "Continua";
    ls->dlgPhysDriveInUse       = "Windows o un altre programa està fent servir la unitat. Tanqueu els fitxers i les finestres que la fan servir i torneu-ho a provar.";
    ls->dlgPhysDriveFailed      = "No s'ha pogut obrir la unitat.";
    ls->infoRewindNoMedium      = "No es pot rebobinar mentre hi ha inserida una unitat física o mentre els canvis que l'MSX ha fet en un directori encara no s'hi han escrit.";
    ls->infoRewindNoNetwork     = "No es pot rebobinar mentre s'utilitza la xarxa o just després d'haver-la utilitzat.";

    ls->dlgAboutTitle           = "blueMSX+ - Al voltant de";

    ls->dlgLangLangText         = "Trieu el idioma que blueMSX+ emprarà";
    ls->dlgLangLangTitle        = "blueMSX+ - Idioma";

    ls->dlgAboutAbout           = "AL VOLTANT DE\r\n====";
    ls->dlgAboutVersion         = "Versió:";
    ls->dlgAboutBuildNumber     = "Muntatge:";
    ls->dlgAboutBuildDate       = "Data:";
    ls->dlgAboutCreat           = "Creat per Daniel Vik";
    ls->dlgAboutDevel           = "DESENVOLUPADORS\r\n========";
    ls->dlgAboutThanks          = "COL·LABORADORS\r\n==========";       // New in 2.7 (retranslate, see english)
    ls->dlgAboutLisence         = "LLICÈNSIA\r\n"
                                  "======\r\n\r\n"
                                  "This software is provided 'as-is', without any express or implied "
                                  "warranty. In no event will the author(s) be held liable for any damages "
                                  "arising from the use of this software.\r\n\r\n"
                                  "Visit www.bluemsx.com for more details.";

    ls->dlgSavePreview          = "Mostra previsualització";
    ls->dlgSaveDate             = "Temps desat:";

    ls->dlgRenderVideoCapture   = "blueMSX+ - Rendering Video Capture...";  


    //----------------------
    // Properties related lines
    //----------------------

    ls->propTitle               = "blueMSX+ - Propietats";
    ls->propEmulation           = "Emulació";
    ls->propD3D                 = "Direct3D";
    ls->propVideo               = "Vídeo";
    ls->propSound               = "So";
    ls->propMidi                = "MIDI";
    ls->propControls            = "Controls";
    ls->propPerformance         = "Rendiment";
    ls->propEffects             = "Efectes";             // New in 2.9
    ls->propSettings            = "Paràmetres";
    ls->propFile                = "Fitxers";
    ls->propDisk                = "Discs";              // New in 2.7
    ls->propPorts               = "Ports";
    
    ls->propEmuGeneralGB        = "General ";
    ls->propEmuFamilyText       = "Màquina MSX:";
    ls->propEmuMemoryGB         = "Memòria ";
    ls->propEmuRamSizeText      = "Mida de la RAM:";
    ls->propEmuVramSizeText     = "Mida de la VRAM:";
    ls->propEmuSpeedGB          = "Velocitat d'emulació ";
    ls->propEmuSpeedText        = "Nucli emulador:";
    ls->propEmuVdpCmdSpeedText  = "Espera comandes VDP:";
    ls->propEmuFrontSwitchGB    = "Commutadors Panasonic ";
    ls->propEmuFrontSwitch      = " Commutador frontal";
    ls->propEmuNoSpriteLimits   = " Desactiva la limitació d'sprites";  // New in 2.9
    ls->propEnableMsxKeyboardQuirk = " Emula la particularitat del teclat MSX";  // New in 2.9
    ls->propEmuBoostText        = "Accelera durant l'accés als dispositius:";
    ls->propEmuFdcTiming        = " FDD";
    ls->propEmuCasBoost         = " Cinta";
    ls->propEmuHddSdBoost       = " Targeta HDD/SD";
    ls->propEmuReversePlay      = " Activa la reproducció inversa"; // New in 2.8.3
    ls->propEmuPauseSwitch      = " Commutador de pausa";
    ls->propEmuAudioSwitch      = " Commutador del cartutx MSX-AUDIO";
    ls->propVideoFreqText       = "Freqüència de vídeo:";
    ls->propVideoFreqAuto       = "Auto";
    ls->propSndOversampleText   = "Sobremostra:";
    ls->propSndYkInGB           = "YK-01/YK-10/YK-20 In ";
    ls->propSndMidiInGB         = "MIDI In ";
    ls->propSndMidiOutGB        = "MIDI Out ";
    ls->propSndMidiChannel      = "Canal MIDI:";
    ls->propSndMidiAll          = "Tot";

    ls->propMonMonGB            = "Monitor ";
    ls->propMonTypeText         = "Tipus de monitor:";
    ls->propMonEmuText          = "Emulació del monitor:";
    ls->propVideoTypeText       = "Tipus de vídeo:";
    ls->propMonHorizStretch     = " Ampliació horitzontal";
    ls->propMonVertStretch      = " Ampliació vertical";
    ls->propMonDeInterlace      = " Desentrellaçat";
    ls->propBlendFrames         = " Barreja marcs consecutius";
    ls->propMonBrightness       = "Lluminositat:";
    ls->propMonContrast         = "Contrast:";
    ls->propMonSaturation       = "Saturació:";
    ls->propMonGamma            = "Gamma:";
    ls->propMonScanlines        = " Escombrat:";
    ls->propMonScanlinesBright  = "Brillantor:";
    ls->propMonScanlinesBrightAuto = " Auto";
    ls->propMonScanlinesShape   = "Predef.:";
    ls->propMonScanlinesDepth   = "Profunditat:";
    ls->propMonScanlinesSharpness = "Nitidesa:";
    ls->enumScanShapeGentle     = "Suau";
    ls->enumScanShapeStandard   = "Estàndard";
    ls->enumScanShapeSharp      = "Nítid";
    ls->enumScanShapeTrinitron  = "Trinitron";
    ls->enumScanShapeCustom     = "Personalitzat";
    ls->propMonHdrEnable        = "HDR";
    ls->propMonHdrPaperWhite    = "Brillantor blanc:";
    ls->propMonHdrSystemMode    = "Mode HDR sistema:";
    ls->propMonHdrRestartHint   = "Reinicia blueMSX per aplicar el canvi de mode HDR.";
    ls->propMonHdrRecord        = " Grava en HDR";
    ls->propMonColorGhosting    = " Modulador RF:";
    ls->propMonEffectsGB        = "Efectes ";

    ls->propPerfVideoDrvGB      = "Controlador de vídeo ";
    ls->propPerfVideoDispDrvText= "Controlador de visualització:";
    ls->propPerfFrameSkipText   = "Omissió de marcs:";
    ls->propPerfAudioDrvGB      = "Controlador d'àudio ";
    ls->propPerfAudioDrvText    = "Controlador de so:";
    ls->propPerfAudioBufSzText  = "Mida del buffer de so:";
    ls->propPerfAudioBufSzActualFmt = "(buffer real: %u ms)";
    ls->propPerfEmuGB           = "Emulació ";
    ls->propPerfSyncModeText    = "Mode SYNC:";
    ls->propFullscreenResText   = "Resolució a pantalla completa:";

    ls->propSndChipEmuGB        = "Emulació del xip de so ";
    ls->propSoundChipsActive    = "Backend actiu:";
    ls->propSoundChipsHint      = "Diversos backends actius permeten comparació A/B en temps real.";
    ls->propSoundChipsYm2413GB  = " Backend MSX-MUSIC ";
    ls->propSoundChipsY8950GB   = " Backend MSX-AUDIO ";
    ls->propSndOpllAnalogText   = "Filtre analògic:";
    ls->propSndOpllAnalogLpfText = "Tall LPF:";
    ls->enumOpllFilterOff       = "Desactivat";
    ls->enumOpllFilterBright    = "Brillant (LPF 12 kHz)";
    ls->enumOpllFilterClear     = "Clar (LPF 8 kHz)";
    ls->enumOpllFilterStandard  = "Estàndard (LPF 5 kHz)";
    ls->enumOpllFilterSoft      = "Suau (LPF 3.5 kHz)";
    ls->enumOpllFilterMellow    = "Càlid (LPF 2.3 kHz)";
    ls->enumOpllFilterCustom    = "Personalitzat";
    ls->propSndMsxMusic         = " MSX-MUSIC";
    ls->propSndMsxAudio         = " MSX-AUDIO";
    ls->propSndMoonsound        = " MoonSound";
    ls->propSndMt32ToGm         = " Mapeja MT-32 instruments a General MIDI";

    ls->propPortsLptGB          = "Port paral·lel ";
    ls->propPortsComGB          = "Ports sèrie ";
    ls->propPortsLptText        = "Port:";
    ls->propPortsCom1Text       = "Port 1:";
    ls->propPortsNone           = "Cap";
    ls->propPortsSimplCovox     = "SiMPL / Covox DAC";
    ls->propPortsFile           = "Imprimeix a un fitxer";
    ls->propPortsComFile        = "Envia a un fitxer";
    ls->propPortsOpenLogFile    = "Obri el fitxer de registre";
    ls->propPortsEmulateMsxPrn  = "Emulació";

    ls->propSetFileHistoryGB    = "Historial del fitxer ";
    ls->propSetFileHistorySize  = "Elements a l'historial del fitxer:";
    ls->propSetFileHistoryClear = "Neteja l'historial";
    ls->propFileTypes           = " Registra .rom/.dsk/.cas/.sta al menú \"Obri amb\"";
    ls->propOpenDefaultApps     = "Obri la config. d'apps predeterminades de Windows";
    ls->propWindowsEnvGB        = "Entorn Windows "; 
    ls->propSetScreenSaver      = " Evita apagat, repòs i estalvi de pantalla durant l'emulació";
    ls->propPriorityBoost       = " Usa el planificador de jocs Windows (MMCSS) per a l'emulació";
    ls->propScreenshotPng       = " Empra captures de pantalla Portable Network Graphics (.png)";
    ls->propEjectMediaOnExit    = " Eject media when blueMSX+ exits";        // New in 2.8
    ls->propClearHistory        = "Esteu segur que voleu buidar l'historial del fitxer?";
    ls->propOpenRomGB           = "Obri el diàlog Rom ";
    ls->propDefaultRomType      = "Tipus Rom per defecte:";
    ls->propGuessRomType        = "Endevina el tipus de Rrom";

    ls->propSettDefSlotGB       = "Arrossega i deixa anar ";
    ls->propSettDefSlots        = "Insereix el Rom en:";
    ls->propSettDefSlot         = " Ranura";
    ls->propSettDefDrives       = "Insereix el disquet en:";
    ls->propSettDefDrive        = " Unitat";

    ls->propThemeGB             = "Tema ";
    ls->propTheme               = "Tema:";
    ls->propThemeNone           = "Cap (només la finestra)";
    ls->propMenuBar             = "Barra de menús:";
    ls->propMenuBarAlways       = "Sempre visible";
    ls->propMenuBarHover        = "Visible amb el punter a la vora superior";
    ls->propMenuBarHidden       = "Amagada";
    ls->sysMenuShowMenuBar      = "Mostra la barra de menús";

    ls->propCdromGB             = "CD-ROM ";         // New in 2.7
    ls->propCdromMethod         = "Mètode d'accés:";  // New in 2.7
    ls->propCdromMethodNone     = "Cap";            // New in 2.7
    ls->propCdromMethodIoctl    = "IOCTL";           // New in 2.7
    ls->propCdromMethodAspi     = "ASPI";            // New in 2.7
    ls->propCdromDrive          = "Unitat:";          // New in 2.7

    ls->propD3DParametersGB         = "Paràmetres ";                // New in 2.9
    ls->propD3DAspectRatioText      = "Relació d'aspecte";               // New in 2.9
    ls->propD3DScalingFilterText     = "Filtre d'escala";
    ls->propD3DExtendBorderColorText    = " Estén el color del marc";   // New in 2.9

    ls->propD3DCroppingGB               = "Retall ";              // New in 2.9
    ls->propD3DCroppingTypeText         = "Tipus de retall:";         // New in 2.9
    ls->propD3DCroppingLeftText         = "Esquerra:";                  // New in 2.9
    ls->propD3DCroppingRightText        = "Dreta:";                 // New in 2.9
    ls->propD3DCroppingTopText          = "Superior:";                   // New in 2.9
    ls->propD3DCroppingBottomText       = "Inferior:";                // New in 2.9


    //----------------------
    // Dropdown related lines
    //----------------------

    ls->enumVideoMonColor       = "Color";
    ls->enumVideoMonGrey        = "Blanc i negre";
    ls->enumVideoMonGreen       = "Verd";
    ls->enumVideoMonAmber       = "Ambre";

    ls->enumVideoTypePAL        = "PAL";
    ls->enumVideoTypeNTSC       = "NTSC";

    ls->enumVideoEmuNone        = "Cap";
    ls->enumVideoEmuYc          = "Cable Y/C (nítid)";
    ls->enumVideoEmuMonitor     = "Monitor";
    ls->enumVideoEmuYcBlur      = "Cable Y/C sorollós (nítid)";
    ls->enumVideoEmuComp        = "Compost (borrós)";
    ls->enumVideoEmuCompBlur    = "Compost sorollós (borrós)";
    ls->enumVideoEmuScale2x     = "Escala 2x";
    ls->enumVideoEmuHq2x        = "Hq2x";


    ls->enumVideoDrvDirectDrawHW= "Acceleració DirectDraw HW";  
    ls->enumVideoDrvDirectDraw  = "DirectDraw";
    ls->enumVideoDrvGDI         = "GDI";
    ls->enumVideoDrvD3D         = "Direct3D";

    ls->enumVideoFrameskip0     = "Cap";
    ls->enumVideoFrameskip1     = "1 marc";
    ls->enumVideoFrameskip2     = "2 marcs";
    ls->enumVideoFrameskip3     = "3 marcs";
    ls->enumVideoFrameskip4     = "4 marcs";
    ls->enumVideoFrameskip5     = "5 marcs";

    ls->enumD3DARAuto           = "Automàtic";           // New in 2.9
    ls->enumD3DARStretch        = "Estirar";        // New in 2.9
    ls->enumD3DARPAL            = "PAL";            // New in 2.9
    ls->enumD3DARNTSC           = "NTSC";           // New in 2.9
    ls->enumD3DAR11             = "1:1";            // New in 2.9
    ls->enumD3DScaleNearest          = "Més proper";
    ls->enumD3DScaleBilinear         = "Bilineal";
    ls->enumD3DScaleSharp            = "Bilineal nítid";
    ls->enumD3DScalePrescaled     = "Bilineal (2x prescale)";

    ls->enumD3DCropNone         = "Cap";           // New in 2.9
    ls->enumD3DCropMSX1         = "MSX1";           // New in 2.9
    ls->enumD3DCropMSX1Plus8    = "MSX1+8";         // New in 2.9
    ls->enumD3DCropMSX2         = "MSX2";           // New in 2.9
    ls->enumD3DCropMSX2Plus8    = "MSX2+8";         // New in 2.9
    ls->enumD3DCropCustom       = "Personalitzat";         // New in 2.9

    ls->enumSoundDrvNone        = "Sense so";
    ls->enumSoundDrvWMM         = "Controlador WMM";
    ls->enumSoundDrvDirectX     = "Controlador DirectX";
    ls->enumSoundDrvWasapi      = "Controlador WASAPI";

    ls->enumEmuSync1ms          = "Sincronitza al refresc de MSX";
    ls->enumEmuSyncAuto         = "Auto (ràpid)";
    ls->enumEmuSyncNone         = "Cap";
    ls->enumEmuSyncVblank       = "Sincronitza al Vblank del PC";
    ls->enumEmuAsyncVblank      = "Desincronització PC Vblank";             

    ls->enumControlsJoyNone     = "Cap";
    ls->enumControlsJoyMouse    = "Ratolí";
    ls->enumControlsJoyTetris2Dongle = "Tetris 2 Dongle";
    ls->enumControlsJoyTMagicKeyDongle = "MagicKey Dongle";
    ls->enumControlsJoy2Button = "Palanca de control de 2 botons";                   
    ls->enumControlsJoyGunstick  = "Gun Stick";                         
    ls->enumControlsJoyAsciiLaser="ASCII Plus-X Terminator Laser";      
    ls->enumControlsArkanoidPad  ="Palanca de control de Arkanoid Pad";                   // New in 2.7.1
    ls->enumControlsJoyColeco = "Palanca de control de ColecoVision";                

    ls->enumDiskMsx35Dbl9Sect    = "MSX 3.5\" Dues cares, 9 Sectors";     
    ls->enumDiskMsx35Dbl8Sect    = "MSX 3.5\" Dues cares, 8 Sectors";     
    ls->enumDiskMsx35Sgl9Sect    = "MSX 3.5\" Una cara, 9 Sectors";     
    ls->enumDiskMsx35Sgl8Sect    = "MSX 3.5\" Una cara, 8 Sectors";     
    ls->enumDiskSvi525Dbl        = "SVI-328 5.25\" Dues cares";           
    ls->enumDiskSvi525Sgl        = "SVI-328 5.25\" Una cara"; 
    ls->enumDiskSf3Sgl           = "Sega SF-7000 3\" Una cara";            
    ls->enumDiskSize             = "Mida del disc";
    ls->enumDiskFormat           = "Format:";
    ls->enumDiskFormatUnformatted= "Sense format";


    //----------------------
    // Configuration related lines
    //----------------------

    ls->confTitle               = "blueMSX+ - Editor de configuració de la màquina";
    ls->confConfigText          = "Nom del perfil";
    ls->confSlotLayout          = "Format de la ranura";
    ls->confMemory              = "Memòria";
    ls->confChipEmulation       = "Emulació del xip";
    ls->confChipExtras          = "Extras";

    ls->confOpenRom             = "Obri la imatge ROM";
    ls->confSaveTitle           = "blueMSX+ - Desa la configuració";
    ls->confSaveText            = "Voleu sobreescriure la configuració de la màquina? :";
    ls->confSaveAsTitle         = "Anomena i desa la configuració...";
    ls->confSaveAsMachineName   = "Nom de la màquina:";
    ls->confDiscardTitle        = "blueMSX+ - Configuració";
    ls->confExitSaveTitle       = "blueMSX+ - Surt de l'editor de configuració";
    ls->confExitSaveText        = "Voleu descartar els canvis de la configuració actual?";

    ls->confSlotLayoutGB        = "Format de la ranura ";
    ls->confSlotExtSlotGB       = "Ranures externes ";
    ls->confBoardGB             = "Placa ";
    ls->confBoardText           = "Tipus de placa:";
    ls->confSlotPrimary         = "Primària";
    ls->confSlotExpanded        = "Expandida (4 subranures)";

    ls->confSlotCart            = "Cartutx";
    ls->confSlot                = "Ranura";
    ls->confSubslot             = "Subranura";

    ls->confMemAdd              = "Afegeix...";
    ls->confMemEdit             = "Edita...";
    ls->confMemRemove           = "Elimina";
    ls->confMemSlot             = "Ranura";
    ls->confMemAddresss         = "Adreça";
    ls->confMemType             = "Tipus";
    ls->confMemRomImage         = "Imatge rom";

    ls->confChipVideoGB          = "Vídeo ";
    ls->confChipVideoChip        = "Xip de vídeo:";
    ls->confChipVideoRam         = "RAM de vídeo:";
    ls->confChipSoundGB          = "So ";
    ls->confChipPsgStereoText    = " PSG estèreo";

    ls->confCmosGB               = "CMOS ";
    ls->confCmosEnable           = " Activa la CMOS";
    ls->confCmosBattery          = " Utilitza la bateria carregada";

    ls->confCpuFreqGB            = "Freqüència de la CPU ";
    ls->confZ80FreqText          = "Freqüència del Z80:";
    ls->confR800FreqText         = "Freqüència del R800:";
    ls->confFdcGB                = "Controlador del disquet ";
    ls->confCFdcNumDrivesText    = "Nombre d'unitats:";

    ls->confEditMemTitle         = "blueMSX+ - Edita el mapejador";
    ls->confEditMemGB            = "Detalls del mapejador ";
    ls->confEditMemType          = "Tipus:";
    ls->confEditMemFile          = "Fitxer:";
    ls->confEditMemAddress       = "Adreça";
    ls->confEditMemSize          = "Mida";
    ls->confEditMemSlot          = "Ranura";


    //----------------------
    // Shortcut lines
    //----------------------

    ls->shortcutKey             = "Acció";
    ls->shortcutDescription     = "Drecera";

    ls->shortcutSaveConfig      = "blueMSX+ - Desa la configuració";
    ls->shortcutOverwriteConfig = "Voleu sobreescriure la configuració de drecera? :";
    ls->shortcutCreateConfig    = "Voleu desar la nova configuració de drecera? :";
    ls->shortcutExitConfig      = "blueMSX+ - Surt de l'editor de drecera";
    ls->shortcutDiscardConfig   = "Voleu descartar els canvis de la configuració actual?";
    ls->shortcutSaveConfigAs    = "blueMSX+ - Anomena i desa la configuració de drecera...";
    ls->shortcutConfigName      = "Nom de la configuració:";
    ls->shortcutNewProfile      = "< Nou perfil >";
    ls->shortcutConfigTitle     = "blueMSX+ - Editor de mapatge de drecera";
    ls->shortcutAssign          = "Assigna";
    ls->shortcutPressText       = "Prem la tecla(es) de drecera:";
    ls->shortcutHotkeyHint      = "(fins a 3 tecles)";
    ls->keyboardMappedHint      = "(fins a 3 tecles)";
    ls->shortcutTooltipAlsoBound = "També assignat a: ";
    ls->keyboardKeyFormat       = "tecla %s";
    ls->keyconfigResetTab       = "Restaura les tecles d'aquesta pestanya";
    ls->shortcutScheme          = "Mapatge:";
    ls->shortcutCartInsert1     = "Inserta el cartutx 1";
    ls->shortcutCartRemove1     = "Trau el cartutx 1";
    ls->shortcutCartInsert2     = "Inserta el cartutx 2";
    ls->shortcutCartRemove2     = "Trau el cartutx 2";
    ls->shortcutSpecialMenu1    = "Mostra el menú especial per al cartutx 1";
    ls->shortcutSpecialMenu2    = "Mostra el menú especial per al cartutx 2";
    ls->shortcutCartAutoReset   = "Reinicia l'emulador quan s'inserisca el cartutx";
    ls->shortcutDiskInsertA     = "Inserta el disquet A";
    ls->shortcutDiskDirInsertA  = "Inserta el directori com a disquet A";
    ls->shortcutDiskRemoveA     = "Expulsa el disquet A";
    ls->shortcutDiskChangeA     = "Expulsa ràpid el disquet A";
    ls->shortcutDiskAutoResetA  = "Reinicia l'emulador quan s'inserisca el disquet";
    ls->shortcutDiskInsertB     = "Inserta el disquet B";
    ls->shortcutDiskDirInsertB  = "Inserta el directori com a disquet B";
    ls->shortcutDiskRemoveB     = "Expulsa el disquet B";
    ls->shortcutCasInsert       = "Inserta el casset";
    ls->shortcutCasEject        = "Expulsa el casset";
    ls->shortcutCasAutorewind   = "Commuta el rebobinat automàtic en el casset";
    ls->shortcutCasReadOnly     = "Commuta el casset només de lectura";
    ls->shortcutCasSetPosition  = "Estableix la posició de la cinta";
    ls->shortcutCasRewind       = "Rebobina el casset";
    ls->shortcutCasSave         = "Desa la imatge del casset";
    ls->shortcutPrnFormFeed     = "Pas a la pàgina següent";
    ls->shortcutCpuStateLoad    = "Carrega l'estat de la CPU";
    ls->shortcutCpuStateSave    = "Desa l'estat de la CPU";
    ls->shortcutCpuStateQload   = "Carrega ràpid l'estat de la CPU";
    ls->shortcutCpuStateQsave   = "Desa ràpid l'estat de la CPU";
    ls->shortcutAudioCapture    = "Inicia/atura la captura d'àudio";
    ls->shortcutScreenshotOrig  = "Fes una captura de pantalla";
    ls->shortcutScreenshotSmall = "Captura de pantalla petita no filtrada";
    ls->shortcutScreenshotLarge = "Captura de pantalla gran no filtrada";
    ls->shortcutQuit            = "Surt de blueMSX+";
    ls->shortcutRunPause        = "Executa/posa en pausa l'emulació";
    ls->shortcutStop            = "Atura l'emulació";
    ls->shortcutResetHard       = "Reinicialització dura";
    ls->shortcutResetSoft       = "Reinicialització suau";
    ls->shortcutResetClean      = "Reinicialització completa";
    ls->shortcutSize1x          = "Estableix mida finestra 1x";
    ls->shortcutSize2x          = "Estableix mida finestra 2x";
    ls->shortcutSize3x          = "Estableix mida finestra 3x";
    ls->shortcutSize4x          = "Estableix mida finestra 4x";
    ls->shortcutSize5x          = "Estableix mida finestra 5x";
    ls->shortcutSize6x          = "Estableix mida finestra 6x";
    ls->shortcutSize7x          = "Estableix mida finestra 7x";
    ls->shortcutSize8x          = "Estableix mida finestra 8x";
    ls->shortcutSizeFullscreen  = "Fixa la pantalla completa";
    ls->shortcutYm2413BackendCycle = "Canvia el backend MSX-MUSIC";
    ls->shortcutY8950BackendCycle  = "Canvia el backend MSX-AUDIO";
    ls->shortcutSizeMinimized   = "Minimitza la finestra";
    ls->shortcutToggleFullscren = "Commuta la pantalla completa";
    ls->shortcutMenuBarToggle   = "Mostra/amaga la barra de menús";
    ls->shortcutVolumeIncrease  = "Augmenta el volum";
    ls->shortcutVolumeDecrease  = "Redueix el volum";
    ls->shortcutVolumeMute      = "Silencia el so";
    ls->shortcutVolumeStereo    = "Commuta mono/estèreo";
    ls->shortcutSwitchMsxAudio  = "Commuta el commutador MSX-AUDIO";
    ls->shortcutSwitchFront     = "Commuta el commutador frontal Panasonic";
    ls->shortcutSwitchPause     = "Commuta el commutador de pausa";
    ls->shortcutToggleMouseLock = "Connecta/desconnecta ratolí PC a l'MSX";
    ls->shortcutEmuSpeedMax     = "Velocitat d'emulació màxima";
    ls->shortcutEmuPlayReverse  = "Rebobina l'emulació";                     // New in 2.8.3
    ls->shortcutEmuFrameAdvance = "Avança un fotograma";
    ls->shortcutEmuAdvanceToChange = "Avança fins a la següent actualització de pantalla";
    ls->shortcutEmuBackFrame    = "Retrocedeix un fotograma";
    ls->shortcutEmuBackToChange = "Retrocedeix fins a l'anterior actualització de pantalla";
    ls->shortcutEmuSpeedToggle  = "Commuta la velocitat d'emulació màxima";
    ls->shortcutEmuSpeedNormal  = "Velocitat d'emulació normal";
    ls->shortcutEmuSpeedInc     = "Augmenta la velocitat d'emulació";
    ls->shortcutEmuSpeedDec     = "Redueix la velocitat d'emulació";
    ls->shortcutThemeSwitch     = "Commuta el tema";
    ls->shortcutShowEmuProp     = "Mostra les propietats d'emulació";
    ls->shortcutShowVideoProp   = "Mostra les propietats de vídeo";
    ls->shortcutShowAudioProp   = "Mostra les propietats d'àudio";
    ls->shortcutShowCtrlProp    = "Mostra les propietats dels controls";
    ls->shortcutShowEffectsProp = "Mostra les propietats d'efectes";     // New in 2.9
    ls->shortcutShowSettProp    = "Mostra les propietats dels paràmetres";
    ls->shortcutShowPorts       = "Mostra les propietats dels ports";
    ls->shortcutShowLanguage    = "Mostra el diàlog de l'idioma";
    ls->shortcutShowMachines    = "Mostra l'editor de la màquina";
    ls->shortcutShowShortcuts   = "Mostra l'editor de drecera";
    ls->shortcutShowKeyboard    = "Mostra l'editor de controladors / teclat";
    ls->shortcutShowMixer       = "Mostra el mesclador";
    ls->shortcutShowDebugger    = "Mostra el depurador";
    ls->shortcutShowTrainer     = "Mostrar Trainer";
    ls->shortcutShowHelp        = "Mostra el diàlog d'ajuda";
    ls->shortcutShowAbout       = "Mostra el diàlog 'Quant a'";    
    ls->shortcutShowFiles       = "Mostra les propietats dels fitxers";
    ls->shortcutToggleSpriteEnable = "Mostra/Amaga els Sprites";
    ls->shortcutToggleFdcTiming = "Commuta acceleració accés FDD";
    ls->shortcutToggleHddSdBoost = "Commuta acceleració accés HDD/SD";
    ls->shortcutToggleNoSpriteLimits = "Alterna la limitació d'sprites";                 // New in 2.9
    ls->shortcutEnableMsxKeyboardQuirk = "Emula la particularitat del teclat MSX";              // New in 2.9
    ls->shortcutToggleCpuTrace  = "Activa/Desactiva el rastre de la CPU";
    ls->shortcutVideoLoad       = "Repetició: Carrega des d'arxiu";             
    ls->shortcutVideoPlay       = "Repetició: Reprodueix la darrera gravació";   
    ls->shortcutVideoRecord     = "Repetició: Enregistra";              
    ls->shortcutVideoStop       = "Repetició: Atura";                
    ls->shortcutVideoRender     = "Repetició: Exporta a vídeo";   


    //----------------------
    // Keyboard config lines
    //----------------------    
 
    ls->keyconfigSelectedKey    = "Tecla seleccionada:";
    ls->keyconfigMappedTo       = "Mapejat a:";
    ls->keyconfigMappingScheme  = "Esquema de mapatge:";

    
    //----------------------
    // Rom type lines
    //----------------------

    ls->romTypeStandard         = "Estàndard";
    ls->romTypeZenima80         = "Zemina 80 in 1";
    ls->romTypeZenima90         = "Zemina 90 in 1";
    ls->romTypeZenima126        = "Zemina 126 in 1";
    ls->romTypeSccMirrored      = "SCC replicat";
    ls->romTypeSccExtended      = "SCC estès";
    ls->romTypeKonamiGeneric    = "Konami Generic";
    ls->romTypeMirrored         = "ROM replicat";
    ls->romTypeNormal           = "ROM normal";
    ls->romTypeDiskPatch        = "Normal + pedaç de disc";
    ls->romTypeCasPatch         = "Normal + pedaç de casset";
    ls->romTypeTc8566afFdc      = "Controladora de disc TC8566AF";
    ls->romTypeTc8566afTrFdc    = "TC8566AF Turbo-R Disk Controller";
    ls->romTypeMicrosolFdc      = "Controladora de disc Microsol";
    ls->romTypeNationalFdc      = "Controladora de disc National";
    ls->romTypePhilipsFdc       = "Controladora de disc Philips";
    ls->romTypeSvi707Fdc        = "Controladora de disc SVI-707";
    ls->romTypeSvi738Fdc        = "Controladora de disc SVI-738";
    ls->romTypeMappedRam        = "RAM mapejada";
    ls->romTypeMirroredRam1k    = "1kB de RAM replicada";
    ls->romTypeMirroredRam2k    = "2kB Mirrored RAM";
    ls->romTypeNormalRam        = "RAM normal";
    ls->romTypeTurborPause      = "Pausa del Turbo-R";
    ls->romTypeF4deviceNormal   = "Dispositiu F4 normal";
    ls->romTypeF4deviceInvert   = "Dispositiu F4 invertit";
    ls->romTypeTurborTimer      = "Temporitzador del Turbo-R";
    ls->romTypeNormal4000       = "Normal 4000h";
    ls->romTypeNormalC000       = "Normal C000h";
    ls->romTypeExtRam           = "RAM externa";
    ls->romTypeExtRam16         = "16kB externa de RAM";
    ls->romTypeExtRam32         = "32kB externa de RAM";
    ls->romTypeExtRam48         = "48kB externa de RAM";
    ls->romTypeExtRam64         = "64kB externa de RAM";
    ls->romTypeExtRam512        = "RAM externa de 512kB";
    ls->romTypeExtRam1mb        = "RAM externa de 1MB";
    ls->romTypeExtRam2mb        = "RAM externa de 2MB";
    ls->romTypeExtRam4mb        = "RAM externa de 4MB";
    ls->romTypeSvi328Cart       = "Cartutx del SVI-328";
    ls->romTypeSvi328Fdc        = "Controladora de disc del SVI-328";
    ls->romTypeSvi328RsIde      = "SVI-328 RS IDE";
    ls->romTypeSvi328Prn        = "Impressora del SVI-328";
    ls->romTypeSvi328Uart       = "Port sèrie del SVI-328";
    ls->romTypeSvi328col80      = "Tarja de 80 columnes del SVI-328 80";
    ls->romTypeSvi727col80      = "Tarja de 80 columnes del SVI-727";
    ls->romTypeColecoCart       = "Cartutx Coleco";
    ls->romTypeSg1000Cart       = "Cartutx SG-1000";
    ls->romTypeSc3000Cart       = "Cartutx SC-3000";
    ls->romTypeMsxPrinter       = "Impressora MSX";
    ls->romTypeTurborPcm        = "Xip PCM del Turbo-R";
    ls->romTypeNms8280Digitiz   = "Digitalitzador del Philips NMS-8280";
    ls->romTypeHbiV1Digitiz     = "Digitalitzador del Sony HBI-V1";
    
    
    //----------------------
    // Debug type lines
    // Note: Only needs translation if debugger is translated
    //----------------------

    ls->dbgMemVisible           = "Memòria visible";
    ls->dbgMemRamNormal         = "Normal";
    ls->dbgMemRamMapped         = "Mapejat";
    ls->dbgMemYmf278            = "RAM de mostra del YMF278";
    ls->dbgMemAy8950            = "RAM de mosstra del AY8950";
    ls->dbgMemScc               = "Memòria";

    ls->dbgCallstack            = "Callstack";

    ls->dbgRegs                 = "Registres";
    ls->dbgRegsCpu              = "Registres de la CPU";
    ls->dbgRegsYmf262           = "Registres del YMF262";
    ls->dbgRegsYmf278           = "Registres del YMF278";
    ls->dbgRegsAy8950           = "Registres del AY8950";
    ls->dbgRegsYm2413           = "Registres del YM2413";

    ls->dbgDevRamMapper         = "Mapejador de RAM";
    ls->dbgDevRam               = "RAM";
    ls->dbgDevF4Device          = "Dispositiu F4";
    ls->dbgDevKorean80          = "80 coreà";
    ls->dbgDevKorean90          = "90 coreà";
    ls->dbgDevKorean128         = "128 coreà";
    ls->dbgDevFdcMicrosol       = "Microsol FDC";
    ls->dbgDevPrinter           = "Impressora";
    ls->dbgDevSviFdc            = "SVI FDC";
    ls->dbgDevSviPrn            = "Impressora del SVI";
    ls->dbgDevSvi80Col          = "80 columnes del SVI";
    ls->dbgDevRtc               = "RTC";
    ls->dbgDevTrPause           = "Pausa del TR";


    //----------------------
    // Debug type lines
    // Note: Can only be translated to european languages
    //----------------------

    ls->aboutScrollThanksTo     = "Agraïments especials a: ";
    ls->aboutScrollAndYou       = "i a TU !!!!";
};

#endif
