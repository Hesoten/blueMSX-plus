/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Language/LanguageFrench.h,v $
**
** $Revision: 1.60 $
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
#ifndef LANGUAGE_FRENCH_H
#define LANGUAGE_FRENCH_H

#include "LanguageStrings.h"

void langInitFrench(LanguageStrings* ls)
{
    //----------------------
    // Language lines
    //----------------------

    ls->langCatalan             = "Catalan";
    ls->langChineseSimplified   = "Chinois Simplifié";
    ls->langChineseTraditional  = "Chinois Traditionnel";
    ls->langDutch               = "Hollandais";
    ls->langEnglish             = "Anglais";
    ls->langFinnish             = "Finlandais";
    ls->langFrench              = "Français";
    ls->langGerman              = "Allemand";
    ls->langItalian             = "Italien";
    ls->langJapanese            = "Japonais";
    ls->langKorean              = "Coréen";
    ls->langPolish              = "Polonais";
    ls->langPortuguese          = "Portugais";
    ls->langRussian             = "Russian";            // v2.8
    ls->langSpanish             = "Espagnol";
    ls->langSwedish             = "Suédois";


    //----------------------
    // Generic lines
    //----------------------

    ls->textDevice              = "Type:";
    ls->textFilename            = "Fichier:";
    ls->textFile                = "Fichier";
    ls->textNone                = "Aucun(e)";
    ls->textUnknown             = "Inconnu";                            


    //----------------------
    // Warning and Error lines
    //----------------------

    ls->warningTitle             = "blueMSX+ - Avertissement";
    ls->warningDiscardChanges   = "Voulez-vous ignorer les changements apportés à cette configuration ?"; 
    ls->warningOverwriteFile    = "Voulez-vous remplacer ce fichier ?:"; 
    ls->warningStateOldFormat   = "État de sauvegarde en ancien format. Peut ne pas reprendre correctement. Charger quand même ?";
    ls->errorTitle              = "blueMSX+ - Erreur";
    ls->errorEnterFullscreen    = "Impossible de passer en mode plein écran.              \n";
    ls->errorDirectXFailed      = "Impossible de créer les objets DirectX.              \nUVeuillez sélectionner GDI à la place.\ndans le menu \"Video\".";
    ls->errorNoRomInZip         = "Il n'y a pas de fichier .rom dans votre archive zip.";
    ls->errorNoDskInZip         = "Il n'y a pas de fichier .dsk dans votre archive zip.";
    ls->errorCreateDiskImage    = "Impossible de créer le fichier image disque.";
    ls->errorCreateTapeImage    = "Impossible de créer le fichier image cassette.";
    ls->errorNoCasInZip         = "Il n'y a pas de fichier .cas dans votre archive zip";
    ls->errorUnknownFileType    = "Impossible d'ouvrir le fichier : type de fichier inconnu.";
    ls->errorCartV9968WithV9990 = "La cartouche V9968 ne peut pas être insérée en même temps qu'une GFX9000 ou une Video9000, car toutes deux prennent le contrôle de l'écran. Retirez d'abord l'autre cartouche.";
    ls->errorCartTwice          = "La cartouche %s ne peut pas être insérée dans les deux emplacements en même temps, car toutes deux utiliseraient les mêmes ports d'E/S. Retirez d'abord l'autre cartouche.";
    ls->errorCartTwiceEthernet  = "La cartouche %s ne peut pas être insérée dans les deux emplacements en même temps, car toutes deux utiliseraient la même interface Ethernet. Retirez d'abord l'autre cartouche.";
    ls->errorCartTwiceSaveFile  = "La cartouche %s ne peut pas être insérée dans les deux emplacements en même temps, car toutes deux utiliseraient le même fichier de sauvegarde. Retirez d'abord l'autre cartouche.";
    ls->errorCartBuiltIn        = "Cette machine intègre %s ; il ne peut pas être inséré comme cartouche.";
    ls->errorCartBuiltInRemoved = "Cette machine intègre %s ; la cartouche a été retirée.";
    ls->errorDirDiskTooLarge    = "%d fichier(s) ne tenaient pas sur le disque et ont été omis.";
    ls->errorDirDiskOnline      = "%d fichier(s) disponibles uniquement en ligne ont été omis. Rendez-les disponibles sur cet appareil pour les inclure.";
    ls->errorDirDiskSubdirs     = "%d répertoire(s) ont été omis car le format choisi ne peut pas les contenir.";
    ls->errorDirDiskUnreadable  = "Impossible d'insérer le répertoire, car il n'a pas pu être lu :\n%s";
    ls->dlgDirWriteSummary      = "Le MSX a modifié le contenu de ce répertoire :\n%s\n\nNouveaux fichiers : %d\nFichiers modifiés : %d\nFichiers supprimés (déplacés dans .blueMSX-trash) : %d\nIgnorés : %d\n\nÉcrire les modifications dans le répertoire ?";
    ls->dlgDirWriteMass         = "La plupart des fichiers ont été supprimés. Le MSX a peut-être formaté le volume.";
    ls->dlgDirWriteApply        = "Écrire";
    ls->dlgDirWriteDiscard      = "Abandonner";
    ls->dlgDirWriteDiscardSure  = "Voulez-vous vraiment abandonner les modifications faites par le MSX ? Elles ne pourront pas être restaurées.";
    ls->errorDirWriteInvalid    = "Les modifications apportées par le MSX à ce répertoire ne peuvent pas être écrites, car le système de fichiers du disque (sa FAT et ses répertoires) est à moitié écrit ou endommagé :\n%s\n\nS'il est possible que le MSX ait encore été en train d'écrire sur le disque, choisissez Non, attendez qu'il ait terminé (l'invite MSX-DOS ou le Ok du BASIC) et réessayez. Si le MSX a formaté ou repartitionné le disque, les modifications ne peuvent pas être écrites.\n\nAbandonner les modifications ?";
    ls->errorDirWriteFailed     = "%d élément(s) n'ont pas pu être écrits dans le répertoire. Le fichier log.txt du répertoire suivant en donne la liste :\n%s";
    ls->errorDirWriteHost       = "Les modifications faites par le MSX n'ont pas pu être écrites dans ce répertoire :\n%s\n\nLe répertoire est peut-être en lecture seule ou le disque est plein.\n\nAbandonner les modifications ?";
    ls->infoDirWriteState       = "Le MSX fonctionne à partir d'un état enregistré. Les modifications de ce répertoire ne seront pas écrites tant que le MSX n'aura pas été éteint puis rallumé.";
    ls->infoDirMemory           = "La mémoire nécessaire pour conserver les modifications du répertoire dépasse maintenant %d Mo.";
    ls->errorNoHelp             = "Impossible d'ouvrir le manuel de blueMSX+.";
    ls->errorStartEmu           = "Erreur lors du lancement de l'émulateur.";
    ls->errorStartEmuNoMachine           = "Aucune machine MSX n'est configurée pour l'émulation. Choisissez-en une dans Options -> Emulation -> Type de MSX.";
    ls->errorStartEmuMachinesDirMissing  = "Le dossier Machines est introuvable.";
    ls->errorStartEmuUseOwnMachinesDir   = "Voulez-vous utiliser désormais le dossier Machines suivant ?";
    ls->errorStartEmuMachineNotFound     = "La configuration de machine sélectionnée '%s' est introuvable.";
    ls->errorStartEmuConfigInvalid       = "Impossible de lire config.ini de la configuration de machine '%s'. Le fichier est peut-être corrompu ou provient d'une version incompatible.";
    ls->errorMissingFiles       = "Les fichiers suivants n'ont pas pu être chargés :";
    ls->errorSharedRomsFailed   = "Impossible de charger depuis Shared Roms :";
    ls->errorFileUnusable       = " (contenu non conforme)";
    ls->errorFlashInvalid       = "La sauvegarde de %s est endommagée et n'a pas pu être chargée.";
    ls->errorFlashSramSize      = "La sauvegarde de %s n'a pas la bonne taille et n'a pas pu être chargée.";
    ls->errorFlashUnreadable    = "La sauvegarde de %s n'a pas pu être ouverte. Un autre programme l'utilise peut-être.";
    ls->errorFlashNotKept       = "Le lancement reste possible, mais vos sauvegardes ne seront pas conservées.";
    ls->errorFlashFixFile       = "Pour corriger cela, supprimez ou déplacez le fichier ci-dessous, puis relancez.";
    ls->errorFlashFixInUse      = "Pour corriger cela, fermez le programme qui utilise le fichier ci-dessous, puis relancez.";
    ls->errorFlashUnwritable    = "La sauvegarde de %s n'a pas pu être écrite.";
    ls->errorFlashFixWritable   = "Pour corriger cela, vérifiez que le fichier ci-dessous est accessible en écriture, puis relancez.";
    ls->errorPortableReadonly   = "Ce dispositif portable est uniquement en mode écriture";        
    ls->errorMidiOpenFailed     = "Impossible d'ouvrir le périphérique MIDI '%s'. Une autre application l'utilise peut-être.";
    ls->infoTitle               = "Info blueMSX+";
    ls->infoGameReaderNoDll     = "MSXGr.dll est nécessaire pour utiliser le MSX Game Reader.\nLa DLL d'origine d'ASCII ne fonctionne plus sous Windows actuel : installez MSXGr-WinUSB (par Sebbeug) ou utilisez le MSX Game Reader - Web Dumper (par Kunihiko Ohnaka).";
    ls->infoGameReaderNoDevice  = "Aucun MSX Game Reader trouvé pour le port cartouche %d. Vérifiez qu'il est correctement connecté.";
    ls->dlgGameReaderGetDll     = "Page de téléchargement MSXGr-WinUSB";
    ls->dlgGameReaderWebDumper  = "Ouvrir le Web Dumper";
    ls->infoColorDepth          = "blueMSX+ fonctionne mieux avec une profondeur de couleur 16 ou 32 bits.";
    ls->errorKeyboardThemeMissing = "Impossible de trouver le thème de l'éditeur de clavier.";
    ls->errorMixerThemeMissing    = "Impossible de trouver le thème du mixeur.";
    ls->errorRecorderTitle      = "blueMSX+ - Enregistreur";
    ls->errorRecorderSaveReplay = "Échec de l'enregistrement du fichier de rediffusion :\n  %s\n\nVérifiez que le dossier de destination existe et est accessible en écriture.";
    ls->errorRecorderReplayMissing = "Fichier de rediffusion introuvable :\n  %s\n\nEnregistrez d'abord une rediffusion, ou utilisez Charger pour sélectionner un .cap existant.";
    ls->errorRecorderRequiresDX12   = "Basculer le pilote vidéo sur Direct3D 12 et démarrer l'enregistrement ?";
    ls->errorRecorderRequiresDX12Title = "blueMSX+ - Changement de pilote vidéo";
    ls->infoRecorderComplete    = "Fichier vidéo enregistré :\n  %s";
    ls->infoToastSaved          = "Enregistré : %s";
    ls->infoToastAlreadyRecording   = "Enregistrement déjà en cours";
    ls->errorRecorderStopped        = "Enregistrement vidéo arrêté suite à une erreur";
    ls->infoRecorderNothingSaved    = "Rien n'a été capturé, aucun fichier n'a donc été enregistré.";
    ls->errorRecorderStillSaving    = "L'enregistrement vidéo est encore en cours de sauvegarde, la rediffusion n'a donc pas pu être convertie en vidéo.";
    ls->infoToastMouseConnected    = "Souris PC connectée au MSX";
    ls->infoToastMouseDisconnected = "Souris PC déconnectée du MSX";
    ls->propControlsMouseSens      = "Sensibilité :";
    ls->dlgRecorderPickTitle        = "blueMSX+ - Convertir la rediffusion en vidéo";
    ls->dlgRecorderPickSourceCap    = "Fichier de rediffusion à convertir (.cap) :";
    ls->dlgRecorderPickOutputMp4    = "Fichier vidéo de sortie (.mp4) :";
    ls->menuFileRecordVideo         = "Enregistrer la vidéo";
    ls->menuFileStopRecordVideo     = "Arrêter l'enregistrement vidéo";
    ls->shortcutRecordVideoStart    = "Enregistrement vidéo : Démarrer";
    ls->shortcutRecordVideoStartAs  = "Enregistrement vidéo : Démarrer sous";
    ls->shortcutRecordVideoStop     = "Enregistrement vidéo : Arrêter";
    ls->shortcutRecordVideoToggle   = "Enregistrement vidéo : Basculer";
    ls->shortcutAudioCaptureAs      = "Enregistrement audio : Démarrer sous";
    ls->shortcutVideoRecordAs       = "Replay : Enregistrer sous";
    ls->shortcutScreenshotAs        = "Capture d'écran : Enregistrer sous";

    ls->propCapture                 = "Capture";
    ls->propCaptureAudioGB          = " Enregistrement audio ";
    ls->propCaptureVideoGB          = " Enregistrement vidéo ";
    ls->propCaptureScreenshotGB     = " Capture d'écran ";
    ls->propCaptureReplayGB         = " Enregistrement replay ";
    ls->propCaptureSaveDir          = "Dossier :";
    ls->propCaptureFormat           = "Format :";
    ls->propCaptureCodec            = "Codec :";
    ls->propCaptureAutoName         = "Nom de fichier auto";
    ls->propCapturePromptName       = "Demander le nom de fichier";
    ls->propCaptureShowToast        = "Notification à la fin de la capture";
    ls->propCaptureSpeed            = "Vitesse d'émulation modifiée :";
    ls->propCaptureSpeedShown       = "Enregistrer à la vitesse vue";
    ls->propCaptureSpeedNormal      = "Enregistrer à vitesse normale";


    //----------------------
    // File related lines
    //----------------------

    ls->fileRom                 = "Image-ROM";
    ls->fileAll                 = "Tous les fichiers";
    ls->fileCpuState            = "Image du CPU";
    ls->fileVideoCapture        = "Capture vidéo"; 
    ls->fileDisk                = "Image-disque";
    ls->fileCas                 = "Image-cassette";
    ls->fileAvi                 = "Clip vidéo";    


    //----------------------
    // Menu related lines
    //----------------------

    ls->menuNoRecentFiles       = "- pas de fichier récent -";
    ls->menuInsert              = "Insérer";
    ls->menuEject               = "Ejecter";

    ls->menuCartGameReader      = "Game Reader";                        
    ls->menuCartIde             = "IDE";                                
    ls->menuCartBeerIde         = "Beer";                               
    ls->menuCartGIde            = "GIDE";                               
    ls->menuCartSunriseIde      = "Sunrise";                              
    ls->menuCartScsi            = "SCSI";                // New in 2.7
    ls->menuCartMegaSCSI        = "MEGA-SCSI";           // New in 2.7
    ls->menuCartWaveSCSI        = "WAVE-SCSI";           // New in 2.7
    ls->menuCartGoudaSCSI       = "Gouda SCSI";          // New in 2.7
    ls->menuJoyrexPsg           = "Cartouche Joyrex PSG"; // New in 2.9
    ls->menuCartSCC             = "Cartouche SCC";
    ls->menuCartSCCPlus         = "Cartouche SCC-I";
    ls->menuCartFMPac           = "Cartouche FM-PAC";
    ls->menuCartPac             = "Cartouche PAC";
    ls->menuCartHBI55           = "Cartouche Sony HBI-55"; 
    ls->menuCartInsertSpecial   = "Insérer Spécial";                     
    ls->menuCartMegaRam         = "MegaRAM";                            
    ls->menuCartExternalRam     = "RAM externe";
    ls->menuCartEseRam          = "Ese-RAM";             // New in 2.7
    ls->menuCartEseSCC          = "Ese-SCC";             // New in 2.7
    ls->menuCartMegaFlashRom    = "MegaFlashROM";      // New in 2.7
    ls->menuCartFlashCart       = "Cartouches Flash";
    ls->menuCartSound           = "Cartouches son";
    ls->menuCartVdp             = "Cartouches VDP";

    ls->menuDiskInsertNew       = "Insérer un nouveau disque";              
    ls->menuDiskInsertPhysical  = "Insérer un lecteur physique";
    ls->menuDiskInsertCdrom     = "Insérer CD-Rom";       // New in 2.7
    ls->menuDiskDirInsert       = "Insérer répertoire"; 
    ls->menuDiskAutoStart       = "Reset après insertion";
    ls->menuCartAutoReset       = "Reset après insérer/éjecter";

    ls->menuCasInsertNew        = "Insérer une nouvelle cassette";
    ls->menuCasRewindAfterInsert= "Rembobiner après insertion";
    ls->menuCasSaveMonitor      = "Écouter pendant la sauvegarde";
    ls->menuCasUseReadOnly      = "Utiliser l'image de la cassette en mode lecture seule";
    ls->lmenuCasSaveAs          = "Sauver l'image de la cassette sous...";
    ls->menuCasSetPosition      = "Définir la position";
    ls->menuCasRewind           = "Rembobiner";

    ls->menuVideoLoad           = "Charger ...";             
    ls->menuVideoPlay           = "Voir la plus récente capture";   
    ls->menuVideoRecord         = "Enregistrer";              
    ls->menuVideoRecording      = "Enregistrement";           
    ls->menuVideoRecAppend      = "Enregistrer (accoler)";     
    ls->menuVideoStop           = "Arrêter";                
    ls->menuVideoRender         = "Créer un clip vidéo";   

    ls->menuPrnFormfeed         = "Page suivante"; 

    ls->menuZoom1x              = "Fenêtre 1x";
    ls->menuZoom2x              = "Fenêtre 2x";
    ls->menuZoom3x              = "Fenêtre 3x";
    ls->menuZoom4x              = "Fenêtre 4x";
    ls->menuZoom5x              = "Fenêtre 5x";
    ls->menuZoom6x              = "Fenêtre 6x";
    ls->menuZoom7x              = "Fenêtre 7x";
    ls->menuZoom8x              = "Fenêtre 8x";
    ls->menuZoomFullscreen      = "Plein écran";

    ls->menuPropsEmulation      = "Emulation";
    ls->menuPropsVideo          = "Vidéo";
    ls->menuPropsSound          = "Son";
    ls->menuPropsMidi           = "MIDI";
    ls->menuPropsControls       = "Contrôles";
    ls->menuPropsEffects        = "Effets";               // New in 2.9
    ls->menuPropsSettings       = "Réglages";
    ls->menuPropsFile           = "Fichiers";
    ls->menuPropsDisk           = "Disques";               // New in 2.7
    ls->menuPropsLanguage       = "Langue";
    ls->menuPropsPorts          = "Ports";
    ls->menuPropsCapture        = "Capture";
    
    ls->menuVideoChipAutodetect = "Détection automatique"; 
    ls->menuVideoSource         = "Sortie vidéo";                   
    ls->menuVideoSourceDefault  = "Sortie vidéo non connectée";      
    ls->menuVideoInSource       = "Entrée vidéo";                    
    ls->menuVideoInBitmap       = "Fichier Bitmap";                        
    
    ls->menuEthInterface        = "Interface D'Ethernet"; 
    ls->menuEthAcceptOthers     = "Accepter les connexions d'autres appareils";

    ls->menuHelpHelp            = "Manuel en ligne";
    ls->menuHelpAbout           = "A propos de blueMSX+";

    ls->menuFileCart            = "Port cartouche";
    ls->menuFileDisk            = "Lecteur de disquettes";
    ls->menuFileCas             = "Lecteur de cassettes";
    ls->menuFilePrn             = "Imprimante"; 
    ls->menuFileLoadState       = "Charger une image du CPU";
    ls->menuFileSaveState       = "Sauver une image du CPU";
    ls->menuFileQLoadState      = "Accès instantané à l'image du CPU";
    ls->menuFileQSaveState      = "Sauvegarde instantanée de l'image du CPU";
    ls->menuFileCaptureAudio    = "Capture du son";
    ls->menuFileStopAudio       = "Arrêter l'audio";
    ls->menuFileCaptureVideo    = "Capture vidéo"; 
    ls->menuFileScreenShot      = "Capture d'écran";
    ls->menuFileExit            = "Quitter";

    ls->menuFileHarddisk        = "Disque dur / Carte SD";                          
    ls->menuFileHarddiskNoPesent= "Aucun contrôleur";             
    ls->menuFileHarddiskRemoveAll= "Ejecter tous les disques durs";    // New in 2.7

    ls->menuRunRun              = "Lancer";
    ls->menuRunPause            = "Pause";
    ls->menuRunStop             = "Arrêt";
    ls->menuRunSoftReset        = "Reset logiciel";
    ls->menuRunHardReset        = "Reset matériel";
    ls->menuRunCleanReset       = "Reset complet";

    ls->menuToolsMachine         = "Editeur de machine";
    ls->menuToolsShortcuts      = "Editeur de raccourcis";
    ls->menuToolsCtrlEditor     = "Editeur de contrôleurs/clavier";  
    ls->menuToolsMixer          = "Mélangeur audio";
    ls->menuToolsMixerDetailed  = "Mélangeur audio détaillé";
    ls->menuToolsAudioViewer    = "Visualiseur audio";
    ls->menuToolsVdpViewer      = "Visualiseur VDP";
    ls->menuToolsControlDeck    = "Commandes d'émulation";
    ls->menuToolsLoadMemory     = "Charger en mémoire";
    ls->menuToolsAgentControl   = "Contrôle par agent";
    ls->menuToolsAgentActivity  = "Activité des agents...";
    ls->menuAgentOff            = "Désactivé";
    ls->menuAgentReadOnly       = "Lecture seule";
    ls->menuAgentFull           = "Complet";
    ls->activityTitle        = "blueMSX+ - Activité des agents";
    ls->activityListening    = "En écoute sur 127.0.0.1:%d     accès : %s";
    ls->activityNotListening = "Pas en écoute. Outils, Contrôle par agent, Lecture seule ou Complet.";
    ls->activityStillClosing = "Pas encore en écoute : une requête antérieure à la désactivation du contrôle par agent n'est pas terminée. Choisissez à nouveau Lecture seule ou Complet dans un instant.";
    ls->activityNoTool       = "Aucun outil connecté.";
    ls->activityRevokedTag   = "coupé";
    ls->activityConnected    = "Connecté : %s";
    ls->activityColTime      = "Heure";
    ls->activityColClient    = "Client";
    ls->activityColOperation = "Opération";
    ls->activityColTarget    = "Cible";
    ls->activityColResult    = "Résultat";
    ls->activityFailed       = "échec";
    ls->activityFailedWhy    = "échec (%s)";
    ls->activityWhyNoMachine = "émulateur arrêté";
    ls->activityWhyNotPaused = "pas en pause";
    ls->activityWhyBusy      = "émulateur occupé";
    ls->activityWhyBadAddress = "adresse invalide";
    ls->activityWhyOutOfRange = "hors limites";
    ls->activityNotKeptSame  = "non conservé (toujours %s)";
    ls->activityNotKeptRom   = "non conservé : ROM (toujours %s)";
    ls->activityNotKeptChange = "non conservé (%s)";
    ls->activityWhyReadOnly  = "accès en lecture seule";
    ls->activityWhyCutOff    = "connexion coupée";
    ls->activityWasNow       = "avant %s après %s";
    ls->activityNow          = "après %s";
    ls->activityWas          = "avant %s";
    ls->activityRefused      = "refusé (%s)";
    ls->activityTimedOut     = "délai d'attente dépassé";
    ls->activityInstructions = "%u instructions";
    ls->activityCandidates   = "%u candidats";
    ls->activityLeft         = "%u restants";
    ls->activityDropped      = "Anciennes lignes supprimées : %u";
    ls->activityVerbRead       = "lecture";
    ls->activityVerbWrite      = "écriture";
    ls->activityVerbRun        = "reprise";
    ls->activityVerbPause      = "pause";
    ls->activityVerbStep       = "pas à pas";
    ls->activityVerbReset      = "reset matériel";
    ls->activityVerbBreakSet   = "pose d'un point d'arrêt";
    ls->activityVerbBreakClear = "retrait d'un point d'arrêt";
    ls->activityVerbWatchSet   = "pose d'une surveillance";
    ls->activityVerbWatchClear = "retrait d'une surveillance";
    ls->activityVerbHuntStart  = "début de recherche";
    ls->activityVerbHuntRefine = "affinage de recherche";
    ls->activityVerbHuntList   = "liste des résultats";
    ls->activityVerbHuntEnd    = "fin de recherche";
    ls->activityVerbConnect    = "connexion";
    ls->activityVerbDisconnect = "déconnexion";
    ls->activityVerbRevoked    = "coupé";
    ls->activityVerbKeyTap     = "frappe de touche";
    ls->activityVerbLoadSymbols = "chargement des symboles";
    ls->activityVerbUndo       = "annulation d'écriture";
    ls->activityVerbSnapshot   = "prise d'instantané";
    ls->activityVerbRegWrite   = "modification de registre";
    ls->activityVerbBankSwitch = "changement de banque";
    ls->activityVerbScreenSave = "capture d'écran";
    ls->activityVerbType       = "saisie de texte";
    ls->activityVerbResetSoft  = "reset logiciel";
    ls->activityVerbKeyPress   = "appui sur touche";
    ls->activityVerbKeyRelease = "relâchement de touche";
    ls->activityVerbSnapshotRestore = "restauration d'instantané";
    ls->activityVerbStepOver   = "pas à pas principal";
    ls->activityVerbStepOut    = "sortie de routine";
    ls->activityVerbRunUntilStop = "exécution jusqu'à l'arrêt";
    ls->activityVerbBreakClearAll = "retrait de tous les points d'arrêt";
    ls->activityVerbScreenText = "lecture du texte à l'écran";
    ls->activityVerbSnapshotDelete = "suppression d'instantané";
    ls->activityVerbMemorySave = "enregistrement mémoire";
    ls->menuToolsDebugger       = "Débogueur";               
    ls->menuToolsTrainer        = "Trainer";                
    ls->menuToolsTraceLogger    = "Trace Logger";           

    ls->menuFile                = "Fichiers";
    ls->menuRun                 = "Emulation";
    ls->menuWindow              = "Fenêtre";
    ls->menuOptions             = "Options";
    ls->menuTools                = "Outils";
    ls->menuHelp                = "Aide";


    //----------------------
    // Dialog related lines
    //----------------------

    ls->dlgOK                   = "OK";
    ls->dlgOpen                 = "Ouvrir";
    ls->dlgCancel               = "Annuler";
    ls->dlgYes                  = "Oui";
    ls->dlgNo                   = "Non";
    ls->dlgSave                 = "Sauver";
    ls->dlgSaveAs               = "Sauver Sous...";
    ls->dlgRun                  = "Lancer";
    ls->dlgClose                = "Fermer";

    ls->dlgLoadRom              = "blueMSX+ - Choisissez une rom à charger";
    ls->dlgLoadDsk              = "blueMSX+ - Choisissez une disquette à charger";
    ls->dlgLoadCas              = "blueMSX+ - Choisissez une cassette à charger";
    ls->dlgLoadRomDskCas        = "blueMSX+ - Choisissez un fichier rom, dsk, ou cas à charger";
    ls->dlgLoadRomDesc          = "Choisissez une rom à charger:";
    ls->dlgLoadDskDesc          = "Choisissez une disquette à charger:";
    ls->dlgLoadCasDesc          = "Choisissez une cassette à charger:";
    ls->dlgLoadRomDskCasDesc    = "Choisissez un fichier rom, dsk, ou cas à charger:";
    ls->dlgLoadState            = "Charger une image du CPU";
    ls->dlgLoadVideoCapture     = "Charger une capture vidéo";      
    ls->dlgSaveState            = "Sauver une image du CPU";
    ls->dlgSaveCassette         = "blueMSX+ - Sauver une image de cassette";
    ls->dlgSaveVideoClipAs      = "Sauver le clip vidéo comme ...";      
    ls->dlgSaveCaptureAudio     = "Enregistrer l'audio sous";
    ls->dlgSaveCaptureVideo     = "Enregistrer la vidéo sous";
    ls->dlgSaveCaptureReplay    = "Enregistrer la rediffusion sous";
    ls->dlgSaveCaptureScreenshot = "Enregistrer la capture d'écran sous";
    ls->dlgAmountCompleted      = "Sauvegarde en cours:";          
    ls->dlgInsertRom1           = "Insérer une cartouche dans le port 1";
    ls->dlgInsertRom2           = "Insérer une cartouche dans le port 2";
    ls->dlgInsertDiskA          = "Insérer une disquette dans le lecteur A";
    ls->dlgInsertDiskB          = "Insérer une disquette dans le lecteur B";
    ls->dlgInsertHarddisk       = "Insérer un disque dur";                   
    ls->dlgInsertCas            = "Insérer une cassette dans le lecteur";
    ls->dlgCreateCas            = "Créer une nouvelle cassette";
    ls->dlgRomType              = "Type de Rom:"; 
    ls->dlgDiskSize             = "Taille du disque:";             

    ls->dlgTapeTitle            = "blueMSX+ - position de la bande";
    ls->dlgTapeFrameText        = "Position de la bande";
    ls->dlgTapeCurrentPos       = "Position actuelle";
    ls->dlgTapeTotalTime        = "Durée totale";
    ls->dlgTapeCustom           = "Visualiser les Fichiers Personnalisés";
    ls->dlgTapeSetPosText       = "Position de la cassette:";
    ls->dlgTabPosition          = "Position";
    ls->dlgTabType              = "Type";
    ls->dlgTabFilename          = "Nom du fichier";
    ls->dlgZipReset             = "Reset après l'insertion";

    ls->dlgPhysDriveTitle       = "blueMSX+ - Lecteur physique";
    ls->dlgPhysDriveChoose      = "Choisissez le lecteur amovible à insérer :";
    ls->dlgPhysDriveNone        = "Aucun lecteur amovible n'a été trouvé.";
    ls->dlgPhysDriveWarning     = "L'accès direct à un lecteur physique nécessite les droits d'administrateur.\n\n"
                                  "Windows ne peut pas accéder au lecteur tant qu'il est inséré dans blueMSX+. Les opérations effectuées depuis le MSX, mais aussi un bogue de l'émulateur ou un plantage pendant une écriture, peuvent endommager ou effacer le système de fichiers et les données du lecteur. Sauvegardez d'abord les données importantes.\n\n"
                                  "Ne débranchez pas le lecteur avant de l'avoir éjecté.";
    ls->dlgPhysDriveNoWarning   = "Ne plus afficher cet avertissement";
    ls->dlgPhysDriveContinue    = "Continuer";
    ls->dlgPhysDriveInUse       = "Le lecteur est utilisé par Windows ou par un autre programme. Fermez les fichiers et les fenêtres qui l'utilisent, puis réessayez.";
    ls->dlgPhysDriveFailed      = "Impossible d'ouvrir le lecteur.";
    ls->infoRewindNoMedium      = "Le rembobinage n'est pas disponible tant qu'un lecteur physique est inséré, ou tant que les modifications faites par le MSX dans un répertoire n'y sont pas encore écrites.";
    ls->infoRewindNoNetwork     = "Le rembobinage n'est pas disponible pendant l'utilisation du réseau ou juste après.";

    ls->dlgAboutTitle           = "blueMSX+ - A propos";

    ls->dlgLangLangText         = "Choisissez la langue utilisée par blueMSX+";
    ls->dlgLangLangTitle        = "blueMSX+ - Langue";

    ls->dlgAboutAbout           = "A PROPOS\r\n====";
    ls->dlgAboutVersion         = "Version:";
    ls->dlgAboutBuildNumber     = "Build:";
    ls->dlgAboutBuildDate       = "Date:";
    ls->dlgAboutCreat           = "Créé par Daniel Vik";
    ls->dlgAboutDevel           = "DEVELOPPEURS\r\n========";
    ls->dlgAboutThanks          = "CONTRIBUTEURS\r\n==========";       // New in 2.7 (retranslate, see english)
    ls->dlgAboutLisence         = "LICENCE\r\n"
                                  "======\r\n\r\n"
                                  "Ce logiciel est livré \"tel quel\" sans garantie. "
                                  "L'auteur décline toute responsabilité en cas de dommages "
                                  "liés à son utilisation.\r\n\r\n"
                                  "Pour plus d'informations, consultez www.bluemsx.com.";

    ls->dlgSavePreview          = "Prévisualiser"; 
    ls->dlgSaveDate             = "Date:";

    ls->dlgRenderVideoCapture   = "blueMSX+ - Création du clip vidéo ...";  


    //----------------------
    // Properties related lines
    //----------------------

    ls->propTitle               = "blueMSX+ - Configuration";
    ls->propEmulation           = "Emulation";
    ls->propD3D                 = "Direct3D";
    ls->propVideo               = "Video";
    ls->propSound               = "Son";
    ls->propMidi                = "MIDI";
    ls->propControls            = "Contrôles";
    ls->propPerformance         = "Performances";
    ls->propEffects             = "Effets";             // New in 2.9
    ls->propSettings             = "Réglages";
    ls->propFile                = "Fichiers"; 
    ls->propDisk                = "Disques";              // New in 2.7
    ls->propPorts               = "Ports";

    ls->propEmuGeneralGB        = "Général ";
    ls->propEmuFamilyText       = "Type de MSX:";
    ls->propEmuMemoryGB         = "Memoire ";
    ls->propEmuRamSizeText      = "Taille de la RAM:";
    ls->propEmuVramSizeText     = "Taille de la VRAM:";
    ls->propEmuSpeedGB          = "Vitesse de l'émulation ";
    ls->propEmuSpeedText        = "Cœur de l'émulateur:";
    ls->propEmuVdpCmdSpeedText  = "Délai commande VDP:";
    ls->propEmuFrontSwitchGB    = "Commutateurs Panasonic "; 
    ls->propEmuFrontSwitch      = " Commutateur frontal"; 
    ls->propEmuBoostText        = "Accélérer l'accès aux périphériques:";
    ls->propEmuFdcTiming        = " FDD";
    ls->propEmuCasBoost         = " Cassette";
    ls->propEmuHddSdBoost       = " Carte HDD/SD";
    ls->propEmuNoSpriteLimits   = " Pas de limite de sprites";  // New in 2.9
    ls->propEnableMsxKeyboardQuirk = " Émuler la particularité du clavier MSX";  // New in 2.9
    ls->propEmuReversePlay      = " Activer la lecture inversée"; // New in 2.8.3
    ls->propEmuPauseSwitch      = " Commutateur Pause";
    ls->propEmuAudioSwitch      = " Commutateur MSX-AUDIO"; 
    ls->propVideoFreqText       = "Fréquence Vidéo:";
    ls->propVideoFreqAuto       = "Auto";
    ls->propSndOversampleText   = "Suréchantillonner:";
    ls->propSndYkInGB           = "Entrée YK-01/YK-10/YK-20 ";
    ls->propSndMidiInGB         = "Entrée MIDI ";
    ls->propSndMidiOutGB        = "Sortie MIDI ";
    ls->propSndMidiChannel      = "Canal MIDI:";
    ls->propSndMidiAll          = "Tous";

    ls->propMonMonGB            = "Moniteur ";
    ls->propMonTypeText         = "Type de moniteur:";
    ls->propMonEmuText          = "Emulation du moniteur:";
    ls->propVideoTypeText       = "Mode:";
    ls->propMonHorizStretch     = " Etirement Horizontal";
    ls->propMonVertStretch      = " Etirement Vertical"; 
    ls->propMonDeInterlace      = " Dé-entrelacé";
    ls->propBlendFrames         = " Mixer images consécutives";
    ls->propMonBrightness       = "Brillance:";
    ls->propMonContrast         = "Contraste:";
    ls->propMonSaturation       = "Saturation:";
    ls->propMonGamma            = "Gamma:";
    ls->propMonScanlines        = " Scanlines:";
    ls->propMonScanlinesBright  = "Comp. lumin.:";
    ls->propMonScanlinesBrightAuto = " Auto";
    ls->propMonScanlinesShape   = "Forme:";
    ls->propMonScanlinesDepth   = "Profondeur:";
    ls->propMonScanlinesSharpness = "Netteté:";
    ls->enumScanShapeGentle     = "Doux";
    ls->enumScanShapeStandard   = "Standard";
    ls->enumScanShapeSharp      = "Net";
    ls->enumScanShapeTrinitron  = "Trinitron";
    ls->enumScanShapeCustom     = "Personnalisé";
    ls->propMonHdrEnable        = "HDR";
    ls->propMonHdrPaperWhite    = "Luminosité blanc:";
    ls->propMonHdrSystemMode    = "Mode HDR système:";
    ls->propMonHdrRestartHint   = "Redémarrez blueMSX pour appliquer le changement de mode HDR.";
    ls->propMonHdrRecord        = " Enregistrer en HDR";
    ls->propMonColorGhosting    = " Modulateur RF:"; 
    ls->propMonEffectsGB        = "Effets ";

    ls->propPerfVideoDrvGB      = "Vidéo ";
    ls->propPerfVideoDispDrvText= "Pilote d'affichage:";
    ls->propPerfFrameSkipText   = "Images ignorées:";
    ls->propPerfAudioDrvGB      = "Audio ";
    ls->propPerfAudioDrvText    = "Pilote audio:";
    ls->propPerfAudioBufSzText  = "Taille du buffer:";
    ls->propPerfAudioBufSzActualFmt = "(buffer réel: %u ms)";
    ls->propPerfEmuGB           = "Emulation ";
    ls->propPerfSyncModeText    = "Synchronisation:";
    ls->propFullscreenResText   = "Résolution plein écran:"; 

    ls->propSndChipEmuGB        = "Emulation du son ";
    ls->propSoundChipsActive    = "Backend actif:";
    ls->propSoundChipsHint      = "Plusieurs backends actifs permettent une comparaison A/B en direct.";
    ls->propSoundChipsYm2413GB  = " Backend MSX-MUSIC ";
    ls->propSoundChipsY8950GB   = " Backend MSX-AUDIO ";
    ls->propSndOpllAnalogText   = "Filtre analogique:";
    ls->propSndOpllAnalogLpfText = "Coupure LPF:";
    ls->enumOpllFilterOff       = "Désactivé";
    ls->enumOpllFilterBright    = "Brillant (LPF 12 kHz)";
    ls->enumOpllFilterClear     = "Clair (LPF 8 kHz)";
    ls->enumOpllFilterStandard  = "Standard (LPF 5 kHz)";
    ls->enumOpllFilterSoft      = "Doux (LPF 3.5 kHz)";
    ls->enumOpllFilterMellow    = "Moelleux (LPF 2.3 kHz)";
    ls->enumOpllFilterCustom    = "Personnalisé";
    ls->propSndMsxMusic         = " MSX-MUSIC";
    ls->propSndMsxAudio         = " MSX-AUDIO";
    ls->propSndMoonsound        = " MoonSound";
    ls->propSndMt32ToGm         = " Accorder les instruments MT-32 à General MIDI";

    ls->propPortsLptGB          = "Port parallèle ";
    ls->propPortsComGB          = "Ports série ";
    ls->propPortsLptText        = "Port:";
    ls->propPortsCom1Text       = "Port 1:";
    ls->propPortsNone           = "Aucun";
    ls->propPortsSimplCovox     = "SiMPL / Covox DAC"; 
    ls->propPortsFile           = "Imprimer dans fichier"; 
    ls->propPortsComFile        = "Envoyer vers fichier";
    ls->propPortsOpenLogFile    = "Ouvrir un fichier de données"; 
    ls->propPortsEmulateMsxPrn  = "Emulation:"; 

    ls->propSetFileHistoryGB     = "Historique des fichiers ";
    ls->propSetFileHistorySize   = "Nombre d'éléments dans l'historique";
    ls->propSetFileHistoryClear  = "Purger l'historique";
    ls->propFileTypes            = " Enregistrer .rom/.dsk/.cas/.sta dans le menu \"Ouvrir avec\""; 
    ls->propOpenDefaultApps      = "Ouvrir les paramètres d'applications par défaut de Windows";
    ls->propWindowsEnvGB         = "Environnement Windows "; 
    ls->propSetScreenSaver       = " Empêcher veille/écran off/économiseur pendant blueMSX+";
    ls->propPriorityBoost       = " Utiliser l'ordonnanceur MMCSS pour l'émulation";
    ls->propScreenshotPng       = " Utiliser le format PNG pour les captures d'écran";  
    ls->propEjectMediaOnExit    = " Eject media when blueMSX+ exits";        // New in 2.8
    ls->propClearHistory         = "Désirez-vous vraiment purger l'historique ?";
    ls->propOpenRomGB           = "Ouvrir un fichier Rom ";
    ls->propDefaultRomType      = "Type par défaut:"; 
    ls->propGuessRomType        = "Deviner le type"; 

    ls->propSettDefSlotGB       = "Glisser et déposer "; 
    ls->propSettDefSlots        = "Insérer la cartouche dans:"; 
    ls->propSettDefSlot         = " Port"; 
    ls->propSettDefDrives       = "Insérer la disquette dans:"; 
    ls->propSettDefDrive        = " Lecteur"; 
    
    ls->propThemeGB             = "Thème ";
    ls->propTheme               = "Thème";
    ls->propThemeNone           = "Aucun (fenêtre seule)";
    ls->propMenuBar             = "Barre de menus";
    ls->propMenuBarAlways       = "Toujours affichée";
    ls->propMenuBarHover        = "Affichée si le pointeur est en haut";
    ls->propMenuBarHidden       = "Cachée";
    ls->sysMenuShowMenuBar      = "Afficher la barre de menus";

    ls->propCdromGB             = "CD-ROM ";         // New in 2.7
    ls->propCdromMethod         = "Méthode d'accès:";  // New in 2.7
    ls->propCdromMethodNone     = "Aucune";            // New in 2.7
    ls->propCdromMethodIoctl    = "IOCTL";           // New in 2.7
    ls->propCdromMethodAspi     = "ASPI";            // New in 2.7
    ls->propCdromDrive          = "Lecteur:";          // New in 2.7

    ls->propD3DParametersGB         = "Paramètres ";
    ls->propD3DAspectRatioText      = "Format d'image";
    ls->propD3DScalingFilterText     = "Filtre d'échelle";
    ls->propD3DExtendBorderColorText    = " Étendre la couleur du bord";

    ls->propD3DCroppingGB               = "Rognage ";
    ls->propD3DCroppingTypeText         = "Type de rognage:";
    ls->propD3DCroppingLeftText         = "Gauche:";
    ls->propD3DCroppingRightText        = "Droite:";
    ls->propD3DCroppingTopText          = "Haut:";
    ls->propD3DCroppingBottomText       = "Bas:";

    //----------------------
    // Dropdown related lines
    //----------------------

    ls->enumVideoMonColor       = "Couleur";
    ls->enumVideoMonGrey        = "Noir et blanc";
    ls->enumVideoMonGreen       = "Monochrome vert";
    ls->enumVideoMonAmber       = "Ambre";

    ls->enumVideoTypePAL        = "PAL";
    ls->enumVideoTypeNTSC       = "NTSC";

    ls->enumVideoEmuNone        = "Aucune";
    ls->enumVideoEmuYc          = "Cable Y/C (précis)";
    ls->enumVideoEmuMonitor     = "Moniteur";
    ls->enumVideoEmuYcBlur      = "Cable Y/C avec bruit (précis)";
    ls->enumVideoEmuComp        = "Composite (flou)";
    ls->enumVideoEmuCompBlur    = "Composite avec bruit (flou)";
    ls->enumVideoEmuScale2x     = "Echelle 2x";
    ls->enumVideoEmuHq2x        = "Hq2x"; 


    ls->enumVideoDrvDirectDrawHW = "DirectDraw HW accél.";
    ls->enumVideoDrvDirectDraw  = "DirectDraw";
    ls->enumVideoDrvGDI         = "GDI";
    ls->enumVideoDrvD3D         = "Direct3D";

    ls->enumVideoFrameskip0     = "Aucune";
    ls->enumVideoFrameskip1     = "1 image";
    ls->enumVideoFrameskip2     = "2 images";
    ls->enumVideoFrameskip3     = "3 images";
    ls->enumVideoFrameskip4     = "4 images";
    ls->enumVideoFrameskip5     = "5 images";

	ls->enumD3DARAuto           = "Automatique";
	ls->enumD3DARStretch        = "Étirer";
	ls->enumD3DARPAL            = "PAL";
	ls->enumD3DARNTSC           = "NTSC";
	ls->enumD3DAR11             = "1:1";
    ls->enumD3DScaleNearest          = "Plus proche";
    ls->enumD3DScaleBilinear         = "Bilinéaire";
    ls->enumD3DScaleSharp            = "Bilinéaire net";
    ls->enumD3DScalePrescaled     = "Bilinéaire (2x prescale)";

	ls->enumD3DCropNone         = "Aucun";
	ls->enumD3DCropMSX1         = "MSX1";
	ls->enumD3DCropMSX1Plus8    = "MSX1+8";
	ls->enumD3DCropMSX2         = "MSX2";
	ls->enumD3DCropMSX2Plus8    = "MSX2+8";
	ls->enumD3DCropCustom       = "Personnalisé";

    ls->enumSoundDrvNone        = "Pas de son";
    ls->enumSoundDrvWMM         = "Pilote WMM";
    ls->enumSoundDrvDirectX     = "Pilote DirectX";
    ls->enumSoundDrvWasapi      = "Pilote WASAPI";

    ls->enumEmuSync1ms          = "Sync sur MSX refresh";
    ls->enumEmuSyncAuto         = "Auto (rapide)";
    ls->enumEmuSyncNone         = "Aucune";
    ls->enumEmuSyncVblank       = "Sync sur PC Vertical Blank";
    ls->enumEmuAsyncVblank      = "PC Vblank asynchrone";             

    ls->enumControlsJoyNone     = "Aucune";
    ls->enumControlsJoyMouse    = "Souris";
    ls->enumControlsJoyTetris2Dongle = "Dongle Tetris 2"; 
    ls->enumControlsJoyTMagicKeyDongle = "Dongle MagicKey";             
    ls->enumControlsJoy2Button = "Joystick 2 boutons";                   
    ls->enumControlsJoyGunstick  = "Gun Stick";                         
    ls->enumControlsJoyAsciiLaser="ASCII Plus-X Terminator Laser";      
    ls->enumControlsArkanoidPad  ="Arkanoid Pad";                   // New in 2.7.1
    ls->enumControlsJoyColeco = "Joystick ColecoVision";                

    ls->enumDiskMsx35Dbl9Sect    = "MSX 3.5\" double face, 9 secteurs";     
    ls->enumDiskMsx35Dbl8Sect    = "MSX 3.5\" double face, 8 secteurs";     
    ls->enumDiskMsx35Sgl9Sect    = "MSX 3.5\" simple face, 9 secteurs";     
    ls->enumDiskMsx35Sgl8Sect    = "MSX 3.5\" simple face, 8 secteurs";     
    ls->enumDiskSvi525Dbl        = "SVI-328 5.25\" double face";           
    ls->enumDiskSvi525Sgl        = "SVI-328 5.25\" simple face";           
    ls->enumDiskSf3Sgl           = "Sega SF-7000 3\" simple face";  
    ls->enumDiskSize             = "Taille du disque";
    ls->enumDiskFormat           = "Format :";
    ls->enumDiskFormatUnformatted= "Non formaté";


    //----------------------
    // Configuration related lines
    //----------------------

    ls->confTitle               = "blueMSX+ - Editeur de machine";
    ls->confConfigText          = "Configuration";
    ls->confSlotLayout          = "Disposition des ports";
    ls->confMemory              = "Mémoire";
    ls->confChipEmulation       = "Emulation de la puce";
    ls->confChipExtras          = "Extras";

    ls->confOpenRom             = "Ouvrir une image-ROM";
    ls->confSaveTitle           = "blueMSX+ - Sauver la configuration";
    ls->confSaveText            = "Voulez-vous remplacer cette configuration ? :";
    ls->confSaveAsTitle         = "Sauver sous..."; 
    ls->confSaveAsMachineName   = "Nom de la machine:";
    ls->confDiscardTitle        = "blueMSX+ - Configuration";
    ls->confExitSaveTitle       = "blueMSX+ - Quitter l'éditeur de machine";
    ls->confExitSaveText        = "Voulez-vous ignorer les changements apportés à la configuration actuelle ?";

    ls->confSlotLayoutGB        = "Disposition des ports ";
    ls->confSlotExtSlotGB       = "Ports externes ";
    ls->confBoardGB             = "Système ";
    ls->confBoardText           = "Type de système:";
    ls->confSlotPrimary         = "Primaire";
    ls->confSlotExpanded        = "Etendu (4 sous-ports)";

    ls->confSlotCart            = "Cartouche";
    ls->confSlot                = "Slot";
    ls->confSubslot             = "Sous-slot";

    ls->confMemAdd              = "Ajouter...";
    ls->confMemEdit             = "Editer...";
    ls->confMemRemove           = "Supprimer";
    ls->confMemSlot             = "Port";
    ls->confMemAddresss         = "Adresses";
    ls->confMemType             = "Type";
    ls->confMemRomImage         = "Image de la ROM";

    ls->confChipVideoGB         = "Video ";
    ls->confChipVideoChip       = "Puce Video:";
    ls->confChipVideoRam        = "Video RAM:";
    ls->confChipSoundGB         = "Son ";
    ls->confChipPsgStereoText    = " PSG Stéréo";

    ls->confCmosGB                = "CMOS "; 
    ls->confCmosEnable            = " Activer la CMOS"; 
    ls->confCmosBattery           = " Utiliser une Pile Chargée";

    ls->confCpuFreqGB            = "Fréquence CPU ";
    ls->confZ80FreqText          = "Fréquence Z80:";
    ls->confR800FreqText         = "Fréquence R800:";
    ls->confFdcGB                = "Contrôleur de lecteur de disquettes ";
    ls->confCFdcNumDrivesText    = "Nombre de lecteurs:";

    ls->confEditMemTitle        = "blueMSX+ - Editer le Mapper";
    ls->confEditMemGB           = "Details du Mapper ";
    ls->confEditMemType         = "Type:";
    ls->confEditMemFile         = "Fichier:";
    ls->confEditMemAddress      = "Adresse";
    ls->confEditMemSize         = "Taille";
    ls->confEditMemSlot         = "Port";


    //----------------------
    // Shortcut lines
    //----------------------

    ls->shortcutKey             = "Touche rapide";
    ls->shortcutDescription     = "Raccourci";

    ls->shortcutSaveConfig      = "blueMSX+ - Sauver la configuration";
    ls->shortcutOverwriteConfig = "Voulez-vous remplacer cette configuration ?:";
    ls->shortcutCreateConfig    = "Voulez-vous enregistrer la nouvelle configuration ?:";
    ls->shortcutExitConfig      = "blueMSX+ - Quitter l'éditeur de raccourcis";
    ls->shortcutDiscardConfig   = "Voulez-vous ignorer les changements apportés à la configuration actuelle ?";
    ls->shortcutSaveConfigAs    = "blueMSX+ - Sauver la configuration comme....";
    ls->shortcutConfigName      = "Nom de la configuration:";
    ls->shortcutNewProfile      = "< Nouveau profil >";
    ls->shortcutConfigTitle     = "blueMSX+ - Editeur de la carte des raccourcis";
    ls->shortcutAssign          = "Assigner";
    ls->shortcutPressText       = "Appuyer sur les touches:";
    ls->shortcutHotkeyHint      = "(jusqu'à 3 touches)";
    ls->keyboardMappedHint      = "(jusqu'à 3 touches)";
    ls->shortcutTooltipAlsoBound = "Également assigné à : ";
    ls->keyboardKeyFormat       = "touche %s";
    ls->keyconfigResetTab       = "Réinitialiser les touches de cet onglet";
    ls->shortcutScheme          = "Agencement:";
    ls->shortcutCartInsert1     = "Insérer une cartouche dans le port 1";
    ls->shortcutCartRemove1     = "Ejecter la cartouche du port 1";
    ls->shortcutCartInsert2     = "Insérer la cartouche dans le port 2";
    ls->shortcutCartRemove2     = "Ejecter la cartouche du port 2";
    ls->shortcutSpecialMenu1    = "Accéder au menu spécial pour les cartouches en port 1";
    ls->shortcutSpecialMenu2    = "Accéder au menu spécial pour les cartouches en port 2";
    ls->shortcutCartAutoReset   = "Reset après insertion d'une cartouche";
    ls->shortcutDiskInsertA     = "Insérer une disquette dans le lecteur A";
    ls->shortcutDiskDirInsertA  = "Insérer un répertoire comme disquette A"; 
    ls->shortcutDiskRemoveA     = "Ejecter la disquette du lecteur A";
    ls->shortcutDiskChangeA     = "Changer rapidement de disquette dans le lecteur A";
    ls->shortcutDiskAutoResetA  = "Reset après insertion d'une disquette dans le lecteur A";
    ls->shortcutDiskInsertB     = "Insérer une disquette dans le lecteur B";
    ls->shortcutDiskDirInsertB  = "Insérer un répertoire comme disquette B"; 
    ls->shortcutDiskRemoveB     = "Ejecter la disquette du lecteur B";
    ls->shortcutCasInsert       = "Insérer une cassette";
    ls->shortcutCasEject        = "Ejecter la cassette";
    ls->shortcutCasAutorewind   = "Rembobinage automatique ou non de la cassette";
    ls->shortcutCasReadOnly     = "Cassette en mode lecture seule ou non";
    ls->shortcutCasSetPosition  = "Définir la position";
    ls->shortcutCasRewind       = "Rembobiner la cassette";
    ls->shortcutCasSave         = "Sauver l'image de la cassette";
    ls->shortcutPrnFormFeed     = "Passage à la page suivante"; 
    ls->shortcutCpuStateLoad    = "Charger une image du CPU";
    ls->shortcutCpuStateSave    = "Sauver une image du CPU";
    ls->shortcutCpuStateQload   = "Accès instantané à l'image du CPU";
    ls->shortcutCpuStateQsave   = "Sauvegarde instantanée de l'image du CPU";
    ls->shortcutAudioCapture    = "Démarrer/arrêter la capture du son";
    ls->shortcutScreenshotOrig  = "Capture d'écran";
    ls->shortcutScreenshotSmall = "Petite capture d'écran sans filtre";
    ls->shortcutScreenshotLarge = "Grande capture d'écran sans filtre";
    ls->shortcutQuit            = "Quitter blueMSX+";
    ls->shortcutRunPause        = "Démarrer/geler l'émulation";
    ls->shortcutStop            = "Arrêter l'émulation";
    ls->shortcutResetHard       = "Reset matériel";
    ls->shortcutResetSoft       = "Reset logiciel";
    ls->shortcutResetClean      = "Reset complet";
    ls->shortcutSize1x          = "Définir la fenêtre à 1x";
    ls->shortcutSize2x          = "Définir la fenêtre à 2x";
    ls->shortcutSize3x          = "Définir la fenêtre à 3x";
    ls->shortcutSize4x          = "Définir la fenêtre à 4x";
    ls->shortcutSize5x          = "Définir la fenêtre à 5x";
    ls->shortcutSize6x          = "Définir la fenêtre à 6x";
    ls->shortcutSize7x          = "Définir la fenêtre à 7x";
    ls->shortcutSize8x          = "Définir la fenêtre à 8x";
    ls->shortcutSizeFullscreen  = "Passer en mode plein écran";
    ls->shortcutYm2413BackendCycle = "Changer le backend MSX-MUSIC";
    ls->shortcutY8950BackendCycle  = "Changer le backend MSX-AUDIO";
    ls->shortcutSizeMinimized   = "Réduire la fenêtre";
    ls->shortcutToggleFullscren = "Balance mode fenêtre/mode plein écran";
    ls->shortcutMenuBarToggle   = "Afficher/cacher la barre de menus";
    ls->shortcutVolumeIncrease  = "Augmenter le volume sonore";
    ls->shortcutVolumeDecrease  = "Diminuer le volume sonore";
    ls->shortcutVolumeMute      = "Arrêter le son";
    ls->shortcutVolumeStereo    = "Balance mono/stéréo";
    ls->shortcutSwitchMsxAudio  = "Actionner le commutateur MSX-AUDIO";
    ls->shortcutSwitchFront     = "Actionner le commutateur frontal Panasonic";
    ls->shortcutSwitchPause     = "Actionner le commutateur Pause";
    ls->shortcutToggleMouseLock = "Connecter/déconnecter la souris PC au MSX";
    ls->shortcutEmuSpeedMax     = "Vitesse maximale d'émulation";
    ls->shortcutEmuPlayReverse  = "Rembobiner l'émulation";                     // New in 2.8.3
    ls->shortcutEmuFrameAdvance = "Avancer d'une image";
    ls->shortcutEmuAdvanceToChange = "Avancer jusqu'à la prochaine mise à jour de l'écran";
    ls->shortcutEmuBackFrame    = "Reculer d'une image";
    ls->shortcutEmuBackToChange = "Reculer jusqu'à la mise à jour précédente de l'écran";
    ls->shortcutEmuSpeedToggle  = "Balance vitesse maximale d'émulation";
    ls->shortcutEmuSpeedNormal  = "Vitesse normale d'émulation";
    ls->shortcutEmuSpeedInc     = "Augmenter la vitesse d'émulation";
    ls->shortcutEmuSpeedDec     = "Diminuer la vitesse d'émulation";
    ls->shortcutThemeSwitch     = "Changer de thème";
    ls->shortcutShowEmuProp     = "Accéder au menu Emulation";
    ls->shortcutShowVideoProp   = "Accéder au menu Video";
    ls->shortcutShowAudioProp   = "Accéder au menu Son";
    ls->shortcutShowCtrlProp    = "Accéder au menu Contrôles";
    ls->shortcutShowEffectsProp = "Afficher les propriétés d'effets";     // New in 2.9
    ls->shortcutShowSettProp    = "Accéder au menu Réglages";
    ls->shortcutShowPorts       = "Accéder au menu Ports";
    ls->shortcutShowLanguage    = "Accéder au menu Langue";
    ls->shortcutShowMachines    = "Accéder à l'éditeur de machines";
    ls->shortcutShowShortcuts   = "Accéder à l'éditeur de raccourcis";
    ls->shortcutShowKeyboard    = "Accéder à l'éditeur de contrôleurs/clavier"; 
    ls->shortcutShowMixer       = "Accéder au Mélangeur audio";
    ls->shortcutShowDebugger    = "Accéder au Débogueur"; 
    ls->shortcutShowTrainer     = "Accéder au Trainer"; 
    ls->shortcutShowHelp        = "Accéder aux rubriques d'aide";
    ls->shortcutShowAbout       = "Voir la rubrique A propos de blueMSX+";
    ls->shortcutShowFiles       = "Accéder au menu Fichiers";
    ls->shortcutToggleSpriteEnable = "Montrer/Cacher les sprites";
    ls->shortcutToggleFdcTiming = "Basculer l'accélération FDD"; 
    ls->shortcutToggleHddSdBoost = "Basculer l'accélération HDD/SD";
    ls->shortcutToggleNoSpriteLimits = "Basculer limitation de l'affichage des sprites";
    ls->shortcutEnableMsxKeyboardQuirk = "Émuler la particularité du clavier MSX";              // New in 2.9
    ls->shortcutToggleCpuTrace  = "Valider/Invalider la trace du CPU";
    ls->shortcutVideoLoad       = "Replay : Charger depuis un fichier";             
    ls->shortcutVideoPlay       = "Replay : Lire le dernier enregistrement";   
    ls->shortcutVideoRecord     = "Replay : Enregistrer";              
    ls->shortcutVideoStop       = "Replay : Arrêter";                
    ls->shortcutVideoRender     = "Replay : Exporter en vidéo";   


    //----------------------
    // Keyboard config lines
    //----------------------

    ls->keyconfigSelectedKey    = "Touche MSX:"; 
    ls->keyconfigMappedTo       = "Touche PC :"; 
    ls->keyconfigMappingScheme  = "Configuration du clavier:"; 

    
    //----------------------
    // Rom type lines
    //----------------------

    ls->romTypeStandard         = "Standard";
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

    ls->dbgMemVisible           = "Visible Memory";
    ls->dbgMemRamNormal         = "Normal";
    ls->dbgMemRamMapped         = "Mapped";
    ls->dbgMemYmf278            = "YMF278 Sample RAM";
    ls->dbgMemAy8950            = "AY8950 Sample RAM";
    ls->dbgMemScc               = "Memory";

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

    ls->aboutScrollThanksTo     = "Spécial remerciement à: ";
    ls->aboutScrollAndYou       = "et TOI !!!!";
};

#endif
