/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Language/LanguageFinnish.h,v $
**
** $Revision: 1.59 $
**
** $Date: 2009-04-04 20:57:19 $
**
** More info: http://www.bluemsx.com
**
** Copyright (C) 2003-2012 Daniel Vik, NYYRIKKI
**
** Modified 2026 by Hesoten for blueMSX+ fork.
** See https://github.com/Hesoten/blueMSX-plus for change history.
**
** Translated By : NYYRIKKI 2012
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
#ifndef LANGUAGE_FINNISH_H
#define LANGUAGE_FINNISH_H

#include "LanguageStrings.h"

void langInitFinnish(LanguageStrings* ls)
{
    //----------------------
    // Language lines
    //----------------------

    ls->langCatalan             = "Katalaani";
    ls->langChineseSimplified   = "Kiina, yksinkertaistettu";
    ls->langChineseTraditional  = "Kiina, perinteinen";
    ls->langDutch               = "Hollanti";
    ls->langEnglish             = "Englanti";
    ls->langFinnish             = "Suomi";
    ls->langFrench              = "Ranska";
    ls->langGerman              = "Saksa";
    ls->langItalian             = "Italia";
    ls->langJapanese            = "Japani";
    ls->langKorean              = "Korea";
    ls->langPolish              = "Puola";
    ls->langPortuguese          = "Portugali";
    ls->langRussian             = "Venäjä";            // v2.8
    ls->langSpanish             = "Espanja";
    ls->langSwedish             = "Ruotsi";


    //----------------------
    // Generic lines
    //----------------------

    ls->textDevice              = "Laite:";
    ls->textFilename            = "Tiedostonimi:";
    ls->textFile                = "Tiedosto";
    ls->textNone                = "Ei käytössä";
    ls->textUnknown             = "Tuntematon";


    //----------------------
    // Warning and Error lines
    //----------------------

    ls->warningTitle            = "blueMSX+ - Varoitus";
    ls->warningDiscardChanges   = "Haluatko perua tekemäsi muutokset?";
    ls->warningOverwriteFile    = "Haluatko korvata tiedoston:";
    ls->warningStateOldFormat   = "Tämä on vanhamuotoinen tilatallennus. Ei välttämättä jatku oikein. Ladataanko silti?";
    ls->errorTitle              = "blueMSX+ - Virhe";
    ls->errorEnterFullscreen    = "Siirtyminen kokoruututilaan epäonnistui.  \n";
    ls->errorDirectXFailed      = "DirectX objektien luonti epäonnistui.      \nDirectX on korvattu GDI:llä.\nTarkista video asetukset.";
    ls->errorNoRomInZip         = "Zip paketista ei löytynyt .ROM tiedostoa.";
    ls->errorNoDskInZip         = "Zip paketista ei löytynyt .DSK tiedostoa.";
    ls->errorCreateDiskImage    = "Levykuvatiedoston luonti epäonnistui.";
    ls->errorCreateTapeImage    = "Kasettitiedoston luonti epäonnistui.";
    ls->errorNoCasInZip         = "Zip paketista ei löytynyt .CAS tiedostoa.";
    ls->errorUnknownFileType    = "Tiedostoa ei voi avata: tuntematon tiedostotyyppi.";
    ls->errorCartV9968WithV9990 = "V9968-moduulia ei voi asettaa yhtä aikaa GFX9000- tai Video9000-moduulin kanssa, koska molemmat ottavat näytön hallintaansa. Poista ensin toinen moduuli.";
    ls->errorCartTwice          = "%s-moduulia ei voi asettaa molempiin paikkoihin yhtä aikaa, koska molemmat käyttäisivät samoja I/O-portteja. Poista ensin toinen moduuli.";
    ls->errorCartTwiceEthernet  = "%s-moduulia ei voi asettaa molempiin paikkoihin yhtä aikaa, koska molemmat käyttäisivät samaa verkkokorttia. Poista ensin toinen moduuli.";
    ls->errorCartTwiceSaveFile  = "%s-moduulia ei voi asettaa molempiin paikkoihin yhtä aikaa, koska molemmat käyttäisivät samaa tallennustiedostoa. Poista ensin toinen moduuli.";
    ls->errorCartBuiltIn        = "Tässä koneessa on sisäänrakennettu %s, joten sitä ei voi asettaa moduulina.";
    ls->errorCartBuiltInRemoved = "Tässä koneessa on sisäänrakennettu %s, joten moduuli poistettiin.";
    ls->errorDirDiskTooLarge    = "%d tiedosto(a) ei mahtunut levylle, ja ne jätettiin pois.";
    ls->errorDirDiskOnline      = "%d vain verkossa olevaa tiedostoa jätettiin pois. Ota ne käyttöön tässä laitteessa, jos haluat ne mukaan.";
    ls->errorDirDiskSubdirs     = "%d hakemistoa jätettiin pois, koska valittu muoto ei tue niitä.";
    ls->errorDirDiskUnreadable  = "Hakemiston asettaminen asemaan epäonnistui, koska sitä ei voitu lukea:\n%s";
    ls->dlgDirWriteSummary      = "MSX muutti tämän hakemiston sisältöä:\n%s\n\nUusia tiedostoja: %d\nMuutettuja tiedostoja: %d\nPoistettuja tiedostoja (siirretty hakemistoon .blueMSX-trash): %d\nOhitettuja: %d\n\nKirjoitetaanko muutokset hakemistoon?";
    ls->dlgDirWriteMass         = "Suurin osa tiedostoista poistettiin. MSX on ehkä alustanut taltion.";
    ls->dlgDirWriteApply        = "Kirjoita";
    ls->dlgDirWriteDiscard      = "Hylkää";
    ls->dlgDirWriteDiscardSure  = "Haluatko varmasti hylätä MSX:n tekemät muutokset? Niitä ei voi palauttaa.";
    ls->errorDirWriteInvalid    = "MSX:n tähän hakemistoon tekemiä muutoksia ei voi kirjoittaa, koska levyn tiedostojärjestelmä (FAT ja hakemistot) on puoliksi kirjoitettu tai vahingoittunut:\n%s\n\nJos MSX saattoi olla vielä kirjoittamassa levylle, valitse Ei, odota, kunnes se on valmis (MSX-DOS-kehote tai BASICin Ok), ja yritä uudelleen. Jos MSX alusti levyn tai osioi sen uudelleen, muutoksia ei voi kirjoittaa.\n\nHylätäänkö muutokset?";
    ls->errorDirWriteFailed     = "%d kohdetta ei voitu kirjoittaa takaisin. Tämän hakemiston log.txt luettelee ne:\n%s";
    ls->errorDirWriteHost       = "MSX:n tekemiä muutoksia ei voitu kirjoittaa tähän hakemistoon:\n%s\n\nHakemisto voi olla vain luku -tilassa tai levy täynnä.\n\nHylätäänkö muutokset?";
    ls->infoDirWriteState       = "MSX toimii tallennetusta tilasta. Tämän hakemiston muutoksia ei kirjoiteta takaisin ennen kuin MSX on sammutettu ja käynnistetty uudelleen.";
    ls->infoDirMemory           = "Hakemiston muutosten säilyttämiseen tarvittava muisti ylittää nyt %d Mt.";
    ls->errorNoHelp             = "blueMSX+:n käyttöohjetta ei voitu avata.";
    ls->errorStartEmu           = "MSX emulaattorin käynnistys epäonnistui.";
    ls->errorStartEmuNoMachine           = "Emulaatiolle ei ole asetettu MSX-konetta. Valitse yksi kohdasta Asetukset -> Emulaatio -> MSX malli.";
    ls->errorStartEmuMachinesDirMissing  = "Machines-kansiota ei löytynyt.";
    ls->errorStartEmuUseOwnMachinesDir   = "Haluatko käyttää jatkossa seuraavaa Machines-kansiota?";
    ls->errorStartEmuMachineNotFound     = "Valittua koneen kokoonpanoa '%s' ei löytynyt.";
    ls->errorStartEmuConfigInvalid       = "Koneen kokoonpanon '%s' config.ini-tiedostoa ei voitu lukea. Tiedosto voi olla vioittunut tai peräisin epäyhteensopivasta versiosta.";
    ls->errorMissingFiles       = "Seuraavia tiedostoja ei voitu ladata:";
    ls->errorSharedRomsFailed   = "Ei voitu ladata kansiosta Shared Roms:";
    ls->errorFileUnusable       = " (sisältöristiriita)";
    ls->errorFlashInvalid       = "Ohjelman %s tallennetut tiedot ovat vioittuneet, eikä niitä voitu ladata.";
    ls->errorFlashSramSize      = "Ohjelman %s tallennetut tiedot ovat väärän kokoiset, eikä niitä voitu ladata.";
    ls->errorFlashUnreadable    = "Ohjelman %s tallennettuja tietoja ei voitu avata. Jokin toinen ohjelma saattaa käyttää niitä.";
    ls->errorFlashNotKept       = "Ohjelma käynnistyy silti, mutta tallennukset eivät säily.";
    ls->errorFlashFixFile       = "Korjaa tilanne poistamalla tai siirtämällä alla oleva tiedosto ja käynnistämällä uudelleen.";
    ls->errorFlashFixInUse      = "Korjaa tilanne sulkemalla alla olevaa tiedostoa käyttävä ohjelma ja käynnistämällä uudelleen.";
    ls->errorFlashUnwritable    = "Ohjelman %s tallennettuja tietoja ei voitu kirjoittaa.";
    ls->errorFlashFixWritable   = "Korjaa tilanne varmistamalla, että alla olevaan tiedostoon voi kirjoittaa, ja käynnistämällä uudelleen.";
    ls->errorPortableReadonly   = "Kannettava laite tukee vain lukemista.";
    ls->errorMidiOpenFailed     = "MIDI-laitteen '%s' avaus epäonnistui. Toinen sovellus voi käyttää sitä.";
    ls->infoTitle               = "blueMSX+-tiedot";
    ls->infoGameReaderNoDll     = "MSX Game Readerin käyttöön tarvitaan MSXGr.dll.\nASCII:n alkuperäinen DLL ei toimi nykyisessä Windowsissa, joten asenna MSXGr-WinUSB (tekijä Sebbeug) tai käytä MSX Game Reader - Web Dumperia (tekijä Kunihiko Ohnaka).";
    ls->infoGameReaderNoDevice  = "Korttipaikalle %d ei löytynyt MSX Game Readeria. Tarkista, että se on kytketty oikein.";
    ls->dlgGameReaderGetDll     = "Avaa MSXGr-WinUSB:n lataussivu";
    ls->dlgGameReaderWebDumper  = "Avaa Web Dumper";
    ls->infoColorDepth          = "blueMSX+ toimii parhaiten 16 tai 32 bitin värisyvyydellä.";
    ls->errorKeyboardThemeMissing = "Näppäimistön muokkaus -teemaa ei löydy.";
    ls->errorMixerThemeMissing    = "Mikserin teemaa ei löydy.";
    ls->errorRecorderTitle      = "blueMSX+ - Tallennin";
    ls->errorRecorderSaveReplay = "Uusintatiedoston tallennus epäonnistui:\n  %s\n\nTarkista, että kohdehakemisto on olemassa ja kirjoitettavissa.";
    ls->errorRecorderReplayMissing = "Uusintatiedostoa ei löydy:\n  %s\n\nTallenna uusinta ensin tai valitse aiempi .cap-tiedosto Lataa-toiminnolla.";
    ls->errorRecorderRequiresDX12   = "Vaihda videoajuriksi Direct3D 12 ja aloita tallennus?";
    ls->errorRecorderRequiresDX12Title = "blueMSX+ - Videoajurin vaihto";
    ls->infoRecorderComplete    = "Videotiedosto tallennettu:\n  %s";
    ls->infoToastSaved          = "Tallennettu: %s";
    ls->infoToastAlreadyRecording   = "Tallennus jo käynnissä";
    ls->errorRecorderStopped        = "Videotallennus pysähtyi virheen vuoksi";
    ls->infoRecorderNothingSaved    = "Mitään ei tallentunut, joten tiedostoa ei tallennettu.";
    ls->errorRecorderStillSaving    = "Videotallennusta tallennetaan vielä, joten uusinnasta ei voitu tehdä videota.";
    ls->infoToastMouseConnected    = "PC-hiiri yhdistetty MSX:aan";
    ls->infoToastMouseDisconnected = "PC-hiiri katkaistu MSX:sta";
    ls->propControlsMouseSens      = "Herkkyys:";
    ls->dlgRecorderPickTitle        = "blueMSX+ - Tee uusinnasta video";
    ls->dlgRecorderPickSourceCap    = "Renderöitävä uusintatiedosto (.cap):";
    ls->dlgRecorderPickOutputMp4    = "Tulosvideotiedosto (.mp4):";
    ls->menuFileRecordVideo         = "Tallenna video";
    ls->menuFileStopRecordVideo     = "Pysäytä videotallennus";
    ls->shortcutRecordVideoStart    = "Videotallennus: Aloita";
    ls->shortcutRecordVideoStartAs  = "Videotallennus: Aloita nimellä";
    ls->shortcutRecordVideoStop     = "Videotallennus: Pysäytä";
    ls->shortcutRecordVideoToggle   = "Videotallennus: Vaihda";
    ls->shortcutAudioCaptureAs      = "Äänitallennus: Aloita nimellä";
    ls->shortcutVideoRecordAs       = "Uusinta: Nauhoita nimellä";
    ls->shortcutScreenshotAs        = "Kuvankaappaus: Tallenna nimellä";

    ls->propCapture                 = "Tallennus";
    ls->propCaptureAudioGB          = " Äänitallennus ";
    ls->propCaptureVideoGB          = " Videotallennus ";
    ls->propCaptureScreenshotGB     = " Kuvankaappaus ";
    ls->propCaptureReplayGB         = " Uusintatallennus ";
    ls->propCaptureSaveDir          = "Kansio:";
    ls->propCaptureFormat           = "Muoto:";
    ls->propCaptureCodec            = "Koodekki:";
    ls->propCaptureAutoName         = "Nimeä automaattisesti";
    ls->propCapturePromptName       = "Kysy tiedostonimi";
    ls->propCaptureShowToast        = "Näytä ilmoitus tallennuksen päätyttyä";
    ls->propCaptureSpeed            = "Muutetulla emulointinopeudella:";
    ls->propCaptureSpeedShown       = "Tallenna näytetyllä nopeudella";
    ls->propCaptureSpeedNormal      = "Tallenna normaalinopeudella";


    //----------------------
    // File related lines
    //----------------------

    ls->fileRom                 = "ROM-tiedosto";
    ls->fileAll                 = "Kaikki tiedostot";
    ls->fileCpuState            = "Tilannetallenne";
    ls->fileVideoCapture        = "Videokaappaus"; 
    ls->fileDisk                = "Levytiedosto";
    ls->fileCas                 = "Kasettitiedosto";
    ls->fileAvi                 = "Videopätkä";    


    //----------------------
    // Menu related lines
    //----------------------

    ls->menuNoRecentFiles       = "- ei viimeaikaisia tiedostoja -";
    ls->menuInsert              = "Aseta...";
    ls->menuEject               = "Poista";

    ls->menuCartGameReader      = "Game Reader";
    ls->menuCartIde             = "IDE";
    ls->menuCartBeerIde         = "Beer";
    ls->menuCartGIde            = "GIDE";
    ls->menuCartSunriseIde      = "Sunrise";  
    ls->menuCartScsi            = "SCSI";                // New in 2.7
    ls->menuCartMegaSCSI        = "MEGA-SCSI";           // New in 2.7
    ls->menuCartWaveSCSI        = "WAVE-SCSI";           // New in 2.7
    ls->menuCartGoudaSCSI       = "Gouda SCSI";          // New in 2.7
    ls->menuJoyrexPsg           = "Joyrex PSG Moduli"; // New in 2.9
    ls->menuCartSCC             = "SCC Moduli";
    ls->menuCartSCCPlus         = "SCC-I Moduli";
    ls->menuCartFMPac           = "FM-PAC Moduli";
    ls->menuCartPac             = "PAC Moduli";
    ls->menuCartHBI55           = "Sony HBI-55 Moduli";
    ls->menuCartInsertSpecial   = "Erikoismoduli";
    ls->menuCartMegaRam         = "MegaRAM";
    ls->menuCartExternalRam     = "Ulkoinen muisti";
    ls->menuCartEseRam          = "Ese-RAM";             // New in 2.7
    ls->menuCartEseSCC          = "Ese-SCC";             // New in 2.7
    ls->menuCartMegaFlashRom    = "MegaFlashROM";      // New in 2.7
    ls->menuCartFlashCart       = "Flash-kasetit";
    ls->menuCartSound           = "Äänikasetit";
    ls->menuCartVdp             = "VDP-kasetit";

    ls->menuDiskInsertNew       = "Uusi levytiedosto";
    ls->menuDiskInsertPhysical  = "Aseta fyysinen asema";
    ls->menuDiskInsertCdrom     = "Aseta CD-ROM";       // New in 2.7
    ls->menuDiskDirInsert       = "Aseta hakemisto";
    ls->menuDiskAutoStart       = "Käynnistä uudelleen asettamisen jälkeen";
    ls->menuCartAutoReset       = "Käynnistä uudelleen muutettaessa";

    ls->menuCasInsertNew         = "Uusi kasettitiedosto";
    ls->menuCasRewindAfterInsert = "Kelaa alkuun asetettaessa";
    ls->menuCasSaveMonitor       = "Kuuntele tallennuksen aikana";
    ls->menuCasUseReadOnly       = "Kirjoitussuojaa kasetti";
    ls->lmenuCasSaveAs           = "Tallenna kasetti nimellä";
    ls->menuCasSetPosition      = "Valitse kohta";
    ls->menuCasRewind           = "Kelaa alkuun";

    ls->menuVideoLoad           = "Lataa...";             
    ls->menuVideoPlay           = "Toista viimeisin kaappaus";   
    ls->menuVideoRecord         = "Nauhoita";              
    ls->menuVideoRecording      = "Nauhoittaa";           
    ls->menuVideoRecAppend      = "Jatka nauhoitusta";     
    ls->menuVideoStop           = "Pysäytä";                
    ls->menuVideoRender         = "Koosta videotiedosto";   

    ls->menuPrnFormfeed         = "Paperin vaihto";

    ls->menuZoom1x              = "1x-ikkuna";
    ls->menuZoom2x              = "2x-ikkuna";
    ls->menuZoom3x              = "3x-ikkuna";
    ls->menuZoom4x              = "4x-ikkuna";
    ls->menuZoom5x              = "5x-ikkuna";
    ls->menuZoom6x              = "6x-ikkuna";
    ls->menuZoom7x              = "7x-ikkuna";
    ls->menuZoom8x              = "8x-ikkuna";
    ls->menuZoomFullscreen      = "Kokoruututila";

    ls->menuPropsEmulation      = "Emulaatio";
    ls->menuPropsVideo          = "Video";
    ls->menuPropsSound          = "Ääni";
    ls->menuPropsMidi           = "MIDI";
    ls->menuPropsControls       = "Kontrollit";
    ls->menuPropsEffects        = "Tehosteet";               // New in 2.9
    ls->menuPropsSettings       = "Asetukset";
    ls->menuPropsFile           = "Tiedostot";
    ls->menuPropsDisk           = "Levyt";               // New in 2.7
    ls->menuPropsLanguage       = "Kieli";
    ls->menuPropsPorts          = "Liitännät";
    ls->menuPropsCapture        = "Tallennus";
    
    ls->menuVideoSource         = "Videoulostulo";
    ls->menuVideoSourceDefault  = "Videoulostuloa ei ole kytketty.";
    ls->menuVideoChipAutodetect = "Tunnista videopiiri automaattisesti";
    ls->menuVideoInSource       = "Videosisääntulo";
    ls->menuVideoInBitmap       = "Bittikarttatiedosto";
    
    ls->menuEthInterface        = "Verkkokortti"; 
    ls->menuEthAcceptOthers     = "Hyväksy yhteydet muista laitteista";

    ls->menuHelpHelp            = "Online-käyttöopas";
    ls->menuHelpAbout           = "Tietoja blueMSX+:stä";

    ls->menuFileCart            = "Moduliportti";
    ls->menuFileDisk            = "Levyasema";
    ls->menuFileCas             = "Kasetti";
    ls->menuFilePrn             = "Tulostin";
    ls->menuFileLoadState       = "Lataa tila...";
    ls->menuFileSaveState       = "Tallenna tila nimellä";
    ls->menuFileQLoadState      = "Tilan pikalataus";
    ls->menuFileQSaveState      = "Tilan pikatallennus";
    ls->menuFileCaptureAudio    = "Tallenna äänet";
    ls->menuFileStopAudio       = "Pysäytä ääni";
    ls->menuFileCaptureVideo    = "Videokaappaus"; 
    ls->menuFileScreenShot      = "Tallenna kuvaruutukaappaus";
    ls->menuFileExit            = "Poistu";
    ls->menuFileHarddisk        = "Kovalevy / SD-kortti";
    ls->menuFileHarddiskNoPesent= "Ohjaimia ei ole kytketty";
    ls->menuFileHarddiskRemoveAll= "Poista kaikki kovalevyt";    // New in 2.7

    ls->menuRunRun              = "Käynnistä";
    ls->menuRunPause            = "Keskeytä";
    ls->menuRunStop             = "Pysäytä";
    ls->menuRunSoftReset        = "Lämminkäynnistys";
    ls->menuRunHardReset        = "Kylmäkäynnistys";
    ls->menuRunCleanReset       = "Täydellinen uudelleenkäynnistys";

    ls->menuToolsMachine        = "Tietokonemuokkain";
    ls->menuToolsShortcuts      = "Pikanäppäinasetukset";
    ls->menuToolsCtrlEditor     = "Peliohjaimet / Näppäimistökartta"; 
    ls->menuToolsMixer          = "Mikseri";
    ls->menuToolsMixerDetailed  = "Yksityiskohtainen mikseri";
    ls->menuToolsAudioViewer    = "Äänikatselin";
    ls->menuToolsVdpViewer      = "VDP-katselin";
    ls->menuToolsControlDeck    = "Emuloinnin ohjaimet";
    ls->menuToolsLoadMemory     = "Lataa muisti";
    ls->menuToolsAgentControl   = "Agenttiohjaus";
    ls->menuToolsAgentActivity  = "Agentin toiminta...";
    ls->menuAgentOff            = "Pois";
    ls->menuAgentReadOnly       = "Vain luku";
    ls->menuAgentFull           = "Täysi";
    ls->activityTitle        = "blueMSX+ agentin toiminta";
    ls->activityListening    = "Kuunnellaan osoitteessa 127.0.0.1:%d     oikeudet: %s";
    ls->activityNotListening = "Ei kuunnella. Työkalut, Agenttiohjaus, Vain luku tai Täysi.";
    ls->activityStillClosing = "Ei vielä kuunnella: ennen Agenttiohjauksen kytkemistä Pois tehty pyyntö on vielä päättymässä. Valitse Vain luku tai Täysi uudelleen hetken kuluttua.";
    ls->activityNoTool       = "Yhtään työkalua ei ole yhdistetty.";
    ls->activityRevokedTag   = "katkaistu";
    ls->activityConnected    = "Yhdistetty: %s";
    ls->activityColTime      = "Aika";
    ls->activityColClient    = "Asiakas";
    ls->activityColOperation = "Toiminto";
    ls->activityColTarget    = "Kohde";
    ls->activityColResult    = "Tulos";
    ls->activityFailed       = "epäonnistui";
    ls->activityFailedWhy    = "epäonnistui (%s)";
    ls->activityWhyNoMachine = "emulaattori pysäytetty";
    ls->activityWhyNotPaused = "ei keskeytetty";
    ls->activityWhyBusy      = "emulaattori varattu";
    ls->activityWhyBadAddress = "virheellinen osoite";
    ls->activityWhyOutOfRange = "alueen ulkopuolella";
    ls->activityNotKeptSame  = "ei säilynyt (yhä %s)";
    ls->activityNotKeptRom   = "ei säilynyt: ROM (yhä %s)";
    ls->activityNotKeptChange = "ei säilynyt (%s)";
    ls->activityWhyReadOnly  = "oikeudet ovat Vain luku";
    ls->activityWhyCutOff    = "yhteys katkaistu";
    ls->activityWasNow       = "oli %s nyt %s";
    ls->activityNow          = "nyt %s";
    ls->activityWas          = "oli %s";
    ls->activityRefused      = "hylätty (%s)";
    ls->activityTimedOut     = "odotus aikakatkaistiin";
    ls->activityInstructions = "%u käskyä";
    ls->activityCandidates   = "%u ehdokasta";
    ls->activityLeft         = "%u jäljellä";
    ls->activityDropped      = "Vanhempia rivejä poistettu: %u";
    ls->activityVerbRead       = "luku";
    ls->activityVerbWrite      = "kirjoitus";
    ls->activityVerbRun        = "jatka";
    ls->activityVerbPause      = "keskeytä";
    ls->activityVerbStep       = "askella";
    ls->activityVerbReset      = "kylmäkäynnistys";
    ls->activityVerbBreakSet   = "aseta keskeytyskohta";
    ls->activityVerbBreakClear = "poista keskeytyskohta";
    ls->activityVerbWatchSet   = "aseta vahti";
    ls->activityVerbWatchClear = "poista vahti";
    ls->activityVerbHuntStart  = "aloita haku";
    ls->activityVerbHuntRefine = "rajaa hakua";
    ls->activityVerbHuntList   = "listaa osumat";
    ls->activityVerbHuntEnd    = "lopeta haku";
    ls->activityVerbConnect    = "yhdistetty";
    ls->activityVerbDisconnect = "yhteys katkaistu";
    ls->activityVerbRevoked    = "katkaistu";
    ls->activityVerbKeyTap     = "napauta näppäintä";
    ls->activityVerbLoadSymbols = "lataa symbolit";
    ls->activityVerbUndo       = "peru kirjoitus";
    ls->activityVerbSnapshot   = "ota tilannekuva";
    ls->activityVerbRegWrite   = "aseta rekisteri";
    ls->activityVerbBankSwitch = "vaihda pankki";
    ls->activityVerbScreenSave = "tallenna kuvaruutukaappaus";
    ls->activityVerbType       = "kirjoita teksti";
    ls->activityVerbResetSoft  = "lämminkäynnistys";
    ls->activityVerbKeyPress   = "paina näppäintä";
    ls->activityVerbKeyRelease = "vapauta näppäin";
    ls->activityVerbSnapshotRestore = "palauta tilannekuva";
    ls->activityVerbStepOver   = "askella yli";
    ls->activityVerbStepOut    = "askella ulos";
    ls->activityVerbRunUntilStop = "aja pysähdykseen";
    ls->activityVerbBreakClearAll = "poista kaikki keskeytyskohdat";
    ls->activityVerbScreenText = "lue näytön teksti";
    ls->activityVerbSnapshotDelete = "poista tilannekuva";
    ls->activityVerbMemorySave = "tallenna muisti";
    ls->menuToolsDebugger       = "Debugger";               
    ls->menuToolsTrainer        = "Trainer";                
    ls->menuToolsTraceLogger    = "Seurantalogi";         

    ls->menuFile                = "Tiedosto";
    ls->menuRun                 = "Emulaatio";
    ls->menuWindow              = "Ikkuna";
    ls->menuOptions             = "Asetukset";
    ls->menuTools                = "Työkalut";
    ls->menuHelp                = "Ohje";


    //----------------------
    // Dialog related lines
    //----------------------

    ls->dlgOK                   = "OK";
    ls->dlgOpen                 = "Avaa";
    ls->dlgCancel               = "Peruuta";
    ls->dlgYes                  = "Kyllä";
    ls->dlgNo                   = "Ei";
    ls->dlgSave                 = "Tallenna";
    ls->dlgSaveAs               = "Tallenna nimellä";
    ls->dlgRun                  = "Käynnistä";
    ls->dlgClose                = "Sulje";

    ls->dlgLoadRom              = "blueMSX+ - Lataa rom tiedosto";
    ls->dlgLoadDsk              = "blueMSX+ - Lataa dsk tiedosto";
    ls->dlgLoadCas              = "blueMSX+ - Lataa cas tiedosto";
    ls->dlgLoadRomDskCas        = "blueMSX+ - Valitse ladattava rom, dsk tai cas tiedosto";
    ls->dlgLoadRomDesc          = "Valitse ladattava ROM-tiedosto:";
    ls->dlgLoadDskDesc          = "Valitse ladattava levytiedosto:";
    ls->dlgLoadCasDesc          = "Valitse ladattava kasettitiedosto:";
    ls->dlgLoadRomDskCasDesc    = "Valitse ladattava ROM-, kasetti- tai levytiedosto:";
    ls->dlgLoadState            = "Lataa tila";
    ls->dlgLoadVideoCapture     = "Lataa videokaappaus";      
    ls->dlgSaveState            = "Tallenna tila nimellä";
    ls->dlgSaveCassette         = "blueMSX+ - Tallenna kasetti";
    ls->dlgSaveVideoClipAs      = "Tallenna videokaappaus nimellä";      
    ls->dlgSaveCaptureAudio     = "Tallenna äänitallennus nimellä";
    ls->dlgSaveCaptureVideo     = "Tallenna videotallennus nimellä";
    ls->dlgSaveCaptureReplay    = "Tallenna uusinta nimellä";
    ls->dlgSaveCaptureScreenshot = "Tallenna kuvankaappaus nimellä";
    ls->dlgAmountCompleted      = "Valmiina:";          
    ls->dlgInsertRom1           = "Aseta moduli porttiin 1";
    ls->dlgInsertRom2           = "Aseta moduli porttiin 2";
    ls->dlgInsertDiskA          = "Aseta levy asemaan A";
    ls->dlgInsertDiskB          = "Aseta levy asemaan B";
    ls->dlgInsertHarddisk       = "Aseta kovalevy";
    ls->dlgInsertCas            = "Aseta kasetti";
    ls->dlgCreateCas            = "Luo uusi kasettitiedosto";
    ls->dlgRomType              = "ROM-malli:";
    ls->dlgDiskSize             = "Levyn koko:";             

    ls->dlgTapeTitle            = "blueMSX+ - Kasetin kohta";
    ls->dlgTapeFrameText        = "Kasetin kohta";
    ls->dlgTapeCurrentPos       = "Tämänhetkinen kohta";
    ls->dlgTapeTotalTime        = "Kokonaispituus";
    ls->dlgTapeSetPosText       = "Kasetin kohta:";
    ls->dlgTapeCustom           = "Näytä erilliset tiedostojen osat";
    ls->dlgTabPosition          = "Kohta";
    ls->dlgTabType              = "Tyyppi";
    ls->dlgTabFilename          = "Tiedostonimi";
    ls->dlgZipReset             = "Käynnistä uudelleen";

    ls->dlgPhysDriveTitle       = "blueMSX+ - Fyysinen asema";
    ls->dlgPhysDriveChoose      = "Valitse asetettava siirrettävä asema:";
    ls->dlgPhysDriveNone        = "Siirrettävää asemaa ei löytynyt.";
    ls->dlgPhysDriveWarning     = "Fyysisen aseman suora käyttö vaatii järjestelmänvalvojan oikeudet.\n\n"
                                  "Windows ei voi käyttää asemaa sinä aikana, kun se on asetettuna blueMSX+:aan. MSX:n toiminnot sekä emulaattorin virhe tai kaatuminen kirjoituksen aikana voivat vioittaa tai tyhjentää aseman tiedostojärjestelmän ja tiedot. Varmuuskopioi tärkeät tiedot etukäteen.\n\n"
                                  "Älä irrota asemaa tietokoneesta ennen kuin olet poistanut sen emulaattorista.";
    ls->dlgPhysDriveNoWarning   = "Älä näytä tätä varoitusta uudelleen";
    ls->dlgPhysDriveContinue    = "Jatka";
    ls->dlgPhysDriveInUse       = "Asema on Windowsin tai toisen ohjelman käytössä. Sulje sitä käyttävät tiedostot ja ikkunat ja yritä uudelleen.";
    ls->dlgPhysDriveFailed      = "Asemaa ei voitu avata.";
    ls->infoRewindNoMedium      = "Taaksepäin suoritus ei ole käytettävissä, kun asetettuna on fyysinen asema tai kun MSX:n hakemistoon tekemiä muutoksia ei ole vielä kirjoitettu siihen.";
    ls->infoRewindNoNetwork     = "Taaksepäin suoritus ei ole käytettävissä, kun verkkoa käytetään tai heti sen käytön jälkeen.";

    ls->dlgAboutTitle           = "Tietoja blueMSX+:stä";

    ls->dlgLangLangText         = "Valitse käytettävä kieli";
    ls->dlgLangLangTitle        = "blueMSX+ - Kielivalinta";

    ls->dlgAboutAbout           = "TIEDOT\r\n====";
    ls->dlgAboutVersion         = "Versio:";
    ls->dlgAboutBuildNumber     = "Käännös:";
    ls->dlgAboutBuildDate       = "Päiväys:";
    ls->dlgAboutCreat           = "Tekijä: Daniel Vik";
    ls->dlgAboutDevel           = "KEHITTÄJÄT\r\n=======";
    ls->dlgAboutThanks          = "AVUSTAJAT\r\n===========";       // New in 2.7
    ls->dlgAboutLisence         = "LISENSSI\r\n"
                                  "=====\r\n\r\n"
                                  "Tämä ohjelmisto toimitetaan sellaisenaan ilman minkäänlaista takuuta. "
                                  "Kehittäjät eivät ota mitään vastuuta ohjelman kaytössä tai käytöstä "
                                  "aiheutuneista mahdollisista ongelmista tai vahingoista.\r\n\r\n"
                                  "Lisätietoja löydät osoitteesta www.bluemsx.com.";

    ls->dlgSavePreview          = "Näytä esikatselu";
    ls->dlgSaveDate             = "Tallennettu:";

    ls->dlgRenderVideoCapture   = "blueMSX+ - Videokaappauksen koostaminen...";  


    //----------------------
    // Properties related lines
    //----------------------

    ls->propTitle               = "blueMSX+ - Ominaisuudet";
    ls->propEmulation           = "Emulaatio";
    ls->propD3D                 = "Direct3D";
    ls->propVideo               = "Video";
    ls->propSound               = "Ääni";
    ls->propMidi                = "MIDI";
    ls->propControls            = "Kontrollit";
    ls->propPerformance         = "Suorituskyky";
    ls->propEffects             = "Tehosteet";             // New in 2.9
    ls->propSettings            = "Asetukset";
    ls->propFile                = "Tiedostot";
    ls->propDisk                = "Levyt";              // New in 2.7
    ls->propPorts               = "Liitännät";

    ls->propEmuGeneralGB        = "Yleistä ";
    ls->propEmuFamilyText       = "MSX malli:";
    ls->propEmuMemoryGB         = "Muisti ";
    ls->propEmuRamSizeText      = "RAM koko:";
    ls->propEmuVramSizeText     = "VRAM koko:";
    ls->propEmuSpeedGB          = "Emulaationopeus ";
    ls->propEmuSpeedText        = "Emulaattorin ydin:";
    ls->propEmuVdpCmdSpeedText  = "VDP-komennon odotus:";
    ls->propEmuFrontSwitchGB     = "Panasonicin kytkimet ";
    ls->propEmuFrontSwitch       = " Aplikaatiokytkin";
    ls->propEmuNoSpriteLimits   = " Poista spritejen rajoitus";  // New in 2.9
    ls->propEnableMsxKeyboardQuirk = " Emuloi MSX-näppäimistön erikoisuus";  // New in 2.9
    ls->propEmuBoostText        = "Kiihdytä laitekäytön aikana:";
    ls->propEmuFdcTiming        = " FDD";
    ls->propEmuCasBoost         = " Kasetti";
    ls->propEmuHddSdBoost       = " HDD/SD-kortti";
    ls->propEmuReversePlay      = " Salli taaksepäin suoritus"; // New in 2.8.3
    ls->propEmuPauseSwitch      = " PAUSE-näppäin";
    ls->propEmuAudioSwitch       = " MSX-AUDIO modulin kytkin";
    ls->propVideoFreqText       = "Videotaajuus:";
    ls->propVideoFreqAuto       = "Automaattinen";
    ls->propSndOversampleText   = "Ylinäytteistys:";
    ls->propSndYkInGB           = "YK-01/YK-10/YK-20 Sisään ";                
    ls->propSndMidiInGB         = "MIDI Sisään ";
    ls->propSndMidiOutGB        = "MIDI Ulos ";
    ls->propSndMidiChannel      = "MIDI-kanava:";                      
    ls->propSndMidiAll          = "Kaikki";                                

    ls->propMonMonGB            = "Monitori ";
    ls->propMonTypeText         = "Monitorin tyyppi:";
    ls->propMonEmuText          = "Monitorin emulointi:";
    ls->propVideoTypeText       = "Videotyyppi:";
    ls->propMonHorizStretch     = " Vaakavenytys";
    ls->propMonVertStretch      = " Pystyvenytys";
    ls->propMonDeInterlace      = " Lomituksen purku";
    ls->propBlendFrames         = " Yhdistä peräkkäiset kuvat";
    ls->propMonBrightness       = "Kirkkaus:";
    ls->propMonContrast         = "Kontrasti:";
    ls->propMonSaturation       = "Saturaatio:";
    ls->propMonGamma            = "Gamma:";
    ls->propMonScanlines        = " Juovat:";
    ls->propMonScanlinesBright  = "Kirkk. korj.:";
    ls->propMonScanlinesBrightAuto = " Auto";
    ls->propMonScanlinesShape   = "Esiasetus:";
    ls->propMonScanlinesDepth   = "Syvyys:";
    ls->propMonScanlinesSharpness = "Terävyys:";
    ls->enumScanShapeGentle     = "Pehmeä";
    ls->enumScanShapeStandard   = "Vakio";
    ls->enumScanShapeSharp      = "Terävä";
    ls->enumScanShapeTrinitron  = "Trinitron";
    ls->enumScanShapeCustom     = "Mukautettu";
    ls->propMonHdrEnable        = "HDR";
    ls->propMonHdrPaperWhite    = "Valk. kirkkaus:";
    ls->propMonHdrSystemMode    = "Järjestelmän HDR-tila:";
    ls->propMonHdrRestartHint   = "Käynnistä blueMSX uudelleen ottaaksesi HDR-tilan käyttöön.";
    ls->propMonHdrRecord        = " Tallenna HDR:llä";
    ls->propMonColorGhosting    = " Antennimuunnos:";
    ls->propMonEffectsGB        = "Tehosteet ";

    ls->propPerfVideoDrvGB      = "Videoajuri ";
    ls->propPerfVideoDispDrvText= "Näyttöajuri:";
    ls->propPerfFrameSkipText   = "Ruudunpäivitysten ohitus:";
    ls->propPerfAudioDrvGB      = "Ääniajuri ";
    ls->propPerfAudioDrvText    = "Ääniajuri:";
    ls->propPerfAudioBufSzText  = "Äänipuskurin koko:";
    ls->propPerfAudioBufSzActualFmt = "(todellinen puskuri: %u ms)";
    ls->propPerfEmuGB           = "Emulaatio ";
    ls->propPerfSyncModeText    = "Tahdistutapa:";
    ls->propFullscreenResText   = "Resoluutio kokoruututilassa:";

    ls->propSndChipEmuGB        = "Äänipiirien emulointi ";
    ls->propSoundChipsActive    = "Aktiivinen taustaohjain:";
    ls->propSoundChipsHint      = "Useat aktiiviset taustaohjaimet mahdollistavat A/B-vertailun ajossa.";
    ls->propSoundChipsYm2413GB  = " MSX-MUSIC taustaohjain ";
    ls->propSoundChipsY8950GB   = " MSX-AUDIO taustaohjain ";
    ls->propSndOpllAnalogText   = "Analogiasuodatin:";
    ls->propSndOpllAnalogLpfText = "LPF-rajataajuus:";
    ls->enumOpllFilterOff       = "Pois";
    ls->enumOpllFilterBright    = "Kirkas (LPF 12 kHz)";
    ls->enumOpllFilterClear     = "Selkeä (LPF 8 kHz)";
    ls->enumOpllFilterStandard  = "Vakio (LPF 5 kHz)";
    ls->enumOpllFilterSoft      = "Pehmeä (LPF 3.5 kHz)";
    ls->enumOpllFilterMellow    = "Lämmin (LPF 2.3 kHz)";
    ls->enumOpllFilterCustom    = "Mukautettu";
    ls->propSndMsxMusic         = " MSX-MUSIC";
    ls->propSndMsxAudio         = " MSX-AUDIO";
    ls->propSndMoonsound        = " MoonSound";
    ls->propSndMt32ToGm         = " Muunna MT-32 soittimet General MIDI soittimiksi";

    ls->propPortsLptGB          = "Rinnakkaisportti ";
    ls->propPortsComGB          = "Sarjaportit ";
    ls->propPortsLptText        = "Portti:";
    ls->propPortsCom1Text       = "Portti 1:";
    ls->propPortsNone           = "Ei mitään";
    ls->propPortsSimplCovox     = "SiMPL / Covox DAC";
    ls->propPortsFile           = "Tulosta tiedostoon";
    ls->propPortsComFile        = "Lähetys tiedostoon";
    ls->propPortsOpenLogFile    = "Avaa lokitiedosto";
    ls->propPortsEmulateMsxPrn  = "Emulaatio:";

    ls->propSetFileHistoryGB    = "Tiedostohistoria ";
    ls->propSetFileHistorySize  = "Tiedostojen lukumäärä:";
    ls->propSetFileHistoryClear = "Tyhjennä historia";
    ls->propFileTypes           = " Rekisteröi .rom/.dsk/.cas/.sta \"Avaa sovelluksessa\" -valikkoon";
    ls->propOpenDefaultApps     = "Avaa Windowsin oletussovellusten asetukset";
    ls->propWindowsEnvGB        = "Windows Ympäristö ";
    ls->propSetScreenSaver      = " Estä näytönsäästäjä/lepotila blueMSX+ käynnissä";
    ls->propPriorityBoost       = " Käytä Windowsin peliajastinta (MMCSS) emulointiin";
    ls->propScreenshotPng       = " Tallenna kuvaruutukaappaukset PNG-muodossa";
    ls->propEjectMediaOnExit    = " Poista mediat kun ohjelma suljetaan";        // New in 2.8
    ls->propClearHistory        = "Oletko varma, että haluat poistaa kaikki tiedostohistorian tiedot?";
    ls->propOpenRomGB           = "ROM-tiedostojen avaus ";
    ls->propDefaultRomType      = "Oletus ROM tyyppi:";
    ls->propGuessRomType        = "Arvaa ROM tyyppi";

    ls->propSettDefSlotGB       = "Tiedostojen raahaaminen emulaattoriin ";
    ls->propSettDefSlots        = "Aseta ROM Moduliporttiin:";
    ls->propSettDefSlot         = " Moduliportti";
    ls->propSettDefDrives       = "Aseta levy asemaan:";
    ls->propSettDefDrive        = " Levysema";

    ls->propThemeGB             = "Teemat ";
    ls->propTheme               = "Teema:";
    ls->propThemeNone           = "Ei teemaa (vain ikkuna)";
    ls->propMenuBar             = "Valikkorivi:";
    ls->propMenuBarAlways       = "Aina näkyvissä";
    ls->propMenuBarHover        = "Näkyvissä, kun osoitin on yläreunassa";
    ls->propMenuBarHidden       = "Piilotettu";
    ls->sysMenuShowMenuBar      = "Näytä valikkorivi";

    ls->propCdromGB             = "CD-ROM ";         // New in 2.7
    ls->propCdromMethod         = "Käyttötapa:";  // New in 2.7
    ls->propCdromMethodNone     = "None";            // New in 2.7
    ls->propCdromMethodIoctl    = "IOCTL";           // New in 2.7
    ls->propCdromMethodAspi     = "ASPI";            // New in 2.7
    ls->propCdromDrive          = "Asema:";          // New in 2.7

    ls->propD3DParametersGB         = "Parametrit ";                // New in 2.9
    ls->propD3DAspectRatioText      = "Kuvasuhde";               // New in 2.9
    ls->propD3DScalingFilterText     = "Skaalaussuodatin";
    ls->propD3DExtendBorderColorText    = " Laajenna reunan väri";   // New in 2.9

    ls->propD3DCroppingGB               = "Rajaus ";              // New in 2.9
    ls->propD3DCroppingTypeText         = "Rajaustyyppi:";         // New in 2.9
    ls->propD3DCroppingLeftText         = "Vasen:";                  // New in 2.9
    ls->propD3DCroppingRightText        = "Oikea:";                 // New in 2.9
    ls->propD3DCroppingTopText          = "Ylä:";                   // New in 2.9
    ls->propD3DCroppingBottomText       = "Ala:";                // New in 2.9


    //----------------------
    // Dropdown related lines
    //----------------------

    ls->enumVideoMonColor       = "Värillinen";
    ls->enumVideoMonGrey        = "Mustavalko";
    ls->enumVideoMonGreen       = "Vihermusta";
    ls->enumVideoMonAmber       = "Amber";

    ls->enumVideoTypePAL        = "PAL";
    ls->enumVideoTypeNTSC       = "NTSC";

    ls->enumVideoEmuNone        = "Ei käytössä";
    ls->enumVideoEmuYc          = "Y/C kaapeli (tarkka)";
    ls->enumVideoEmuMonitor     = "Monitori";
    ls->enumVideoEmuYcBlur      = "Kohiseva Y/C kaapeli (tarkka)";
    ls->enumVideoEmuComp        = "Komposiitti (samea)";
    ls->enumVideoEmuCompBlur    = "Kohiseva Komposiitti (samea)";
    ls->enumVideoEmuScale2x     = "Scale 2x";
    ls->enumVideoEmuHq2x        = "Hq2x";


    ls->enumVideoDrvDirectDrawHW= "Kiihdytetty DirectDraw";
    ls->enumVideoDrvDirectDraw  = "DirectDraw";
    ls->enumVideoDrvGDI         = "GDI";
    ls->enumVideoDrvD3D         = "Direct3D";

    ls->enumVideoFrameskip0     = "Ei käytössä";
    ls->enumVideoFrameskip1     = "1 päivitys";
    ls->enumVideoFrameskip2     = "2 päivitystä";
    ls->enumVideoFrameskip3     = "3 päivitystä";
    ls->enumVideoFrameskip4     = "4 päivitystä";
    ls->enumVideoFrameskip5     = "5 päivitystä";

    ls->enumD3DARAuto           = "Automaattinen";           // New in 2.9
    ls->enumD3DARStretch        = "Venytys";        // New in 2.9
    ls->enumD3DARPAL            = "PAL";            // New in 2.9
    ls->enumD3DARNTSC           = "NTSC";           // New in 2.9
    ls->enumD3DAR11             = "1:1";            // New in 2.9
    ls->enumD3DScaleNearest          = "Lähin";
    ls->enumD3DScaleBilinear         = "Bilineaarinen";
    ls->enumD3DScaleSharp            = "Terävä bilineaar.";
    ls->enumD3DScalePrescaled     = "Bilineaari (2x prescale)";

    ls->enumD3DCropNone         = "Ei mitään";           // New in 2.9
    ls->enumD3DCropMSX1         = "MSX1";           // New in 2.9
    ls->enumD3DCropMSX1Plus8    = "MSX1+8";         // New in 2.9
    ls->enumD3DCropMSX2         = "MSX2";           // New in 2.9
    ls->enumD3DCropMSX2Plus8    = "MSX2+8";         // New in 2.9
    ls->enumD3DCropCustom       = "Mukautettu";         // New in 2.9

    ls->enumSoundDrvNone        = "Ei ääntä";
    ls->enumSoundDrvWMM         = "WMM-ajuri";
    ls->enumSoundDrvDirectX     = "DirectX-ajuri";
    ls->enumSoundDrvWasapi      = "WASAPI-ajuri";

    ls->enumEmuSync1ms          = "Tahdistus MSX:n mukaan";
    ls->enumEmuSyncAuto         = "Automaattinen (nopea)";
    ls->enumEmuSyncNone         = "Ei käytössä";
    ls->enumEmuSyncVblank       = "Tahdistus PC:n mukaan";
    ls->enumEmuAsyncVblank      = "Tahdistamaton PC:n mukaan";

    ls->enumControlsJoyNone     = "Tyhjä";
    ls->enumControlsJoyMouse    = "Hiiri";
    ls->enumControlsJoyTetris2Dongle = "Tetris 2 Dongle";
    ls->enumControlsJoyTMagicKeyDongle = "MagicKey Dongle";
    ls->enumControlsJoy2Button = "2-näppäiminen Joystick";                   
    ls->enumControlsJoyGunstick  = "Gun Stick-valopistooli";                      
    ls->enumControlsJoyAsciiLaser="ASCII Plus-X Terminator Laser";      
    ls->enumControlsArkanoidPad  ="Arkanoid Pad";                   // New in 2.7.1
    ls->enumControlsJoyColeco = "ColecoVision Joystick";                

    ls->enumDiskMsx35Dbl9Sect    = "MSX 3.5\" Kaksipuolinen, 9 Sektoria";
    ls->enumDiskMsx35Dbl8Sect    = "MSX 3.5\" Kaksipuolinen, 8 Sektoria";
    ls->enumDiskMsx35Sgl9Sect    = "MSX 3.5\" Yksipuolinen, 9 Sektoria";
    ls->enumDiskMsx35Sgl8Sect    = "MSX 3.5\" Yksipuolinen, 8 Sektoria";
    ls->enumDiskSvi525Dbl        = "SVI-328 5.25\" Kaksipuolinen";
    ls->enumDiskSvi525Sgl        = "SVI-328 5.25\" Yksipuolinen";
    ls->enumDiskSf3Sgl           = "Sega SF-7000 3\" Yksipuolinen";  
    ls->enumDiskSize             = "Levyn koko";
    ls->enumDiskFormat           = "Muoto:";
    ls->enumDiskFormatUnformatted= "Alustamaton";


    //----------------------
    // Configuration related lines
    //----------------------

    ls->confTitle               = "blueMSX+ - Tietokonemuokkain";
    ls->confConfigText          = "Tietokoneprofiili:";
    ls->confSlotLayout          = "Slottijärjestys";
    ls->confMemory              = "Muisti";
    ls->confChipEmulation       = "Piirien Emulointi";
    ls->confChipExtras          = "Muuta";

    ls->confOpenRom             = "Valitse ROM tiedosto";
    ls->confSaveTitle           = "blueMSX+ - Tallenna tietokoneprofiili";
    ls->confSaveText            = "Haluatko korvata tietokoneprofiilin:";
    ls->confSaveAsTitle         = "Tallenna tietokoneprofiili nimellä...";
    ls->confSaveAsMachineName   = "Tietokoneprofiili:";
    ls->confDiscardTitle        = "blueMSX+ - Tietokonemuokkain";
    ls->confExitSaveTitle       = "blueMSX+ - Poistu tietokonemuokkaimesta";
    ls->confExitSaveText        = "Haluatko hylätä tekemäsi muutokset nykyiseen tietokoneprofiiliin?";

    ls->confSlotLayoutGB        = "Slotti jako ";
    ls->confSlotExtSlotGB       = "Ulkoiset Slotit ";
    ls->confBoardGB             = "Emolevy ";
    ls->confBoardText           = "Emolevytyyppi:";
    ls->confSlotPrimary         = "Jakamaton";
    ls->confSlotExpanded        = "Jaettu (4 alislottia)";

    ls->confSlotCart            = "Moduliportti";
    ls->confSlot                = "Slotti";
    ls->confSubslot             = "-";

    ls->confMemAdd              = "Lisää...";
    ls->confMemEdit             = "Muuta...";
    ls->confMemRemove           = "Poista";
    ls->confMemSlot             = "Slotti";
    ls->confMemAddresss         = "Muistialue";
    ls->confMemType             = "Tyyppi";
    ls->confMemRomImage         = "ROM tiedosto";

    ls->confChipVideoGB          = "Video ";
    ls->confChipVideoChip        = "Videopiiri:";
    ls->confChipVideoRam         = "Videomuisti:";
    ls->confChipSoundGB          = "Ääni ";
    ls->confChipPsgStereoText    = " PSG Stereo";

    ls->confCmosGB               = "Kellopiiri ";
    ls->confCmosEnable           = " Ota kellopiiri käyttöön";
    ls->confCmosBattery          = " Käytä ladattua paristoa";

    ls->confCpuFreqGB            = "Prosessorikellotaajuudet ";
    ls->confZ80FreqText          = "Z80 Kellotaajuus:";
    ls->confR800FreqText         = "R800 Kellotaajuus:";
    ls->confFdcGB                = "Levyasemaohjain ";
    ls->confCFdcNumDrivesText    = "Levyasemien lukumäärä:";

    ls->confEditMemTitle         = "blueMSX+ - Muistin hallinta";
    ls->confEditMemGB            = "Muistin tiedot ";
    ls->confEditMemType          = "Tyyppi:";
    ls->confEditMemFile          = "Tiedosto:";
    ls->confEditMemAddress       = "Muistialue";
    ls->confEditMemSize          = "Koko";
    ls->confEditMemSlot          = "Slotti";


    //----------------------
    // Shortcut lines
    //----------------------

    ls->shortcutKey             = "Tapahtuma";
    ls->shortcutDescription     = "Pikanäppäin";

    ls->shortcutSaveConfig      = "blueMSX+ - Tallenna Asetukset";
    ls->shortcutOverwriteConfig = "Haluatko korvata pikanäppäinasetukset:";
    ls->shortcutCreateConfig    = "Haluatko tallentaa uudet pikanäppäinasetukset:";
    ls->shortcutExitConfig      = "blueMSX+ - Poistu pikanäppäinasetuksista";
    ls->shortcutDiscardConfig   = "Haluatko hylätä tekemäsi muutokset pikanäppäinasetuksiin?";
    ls->shortcutSaveConfigAs    = "blueMSX+ - Tallenna pikanäppäinasetukset";
    ls->shortcutConfigName      = "Asetusten nimi:";
    ls->shortcutNewProfile      = "< Uusi profiili >";
    ls->shortcutConfigTitle     = "blueMSX+ - Pikanäppäinasetukset";
    ls->shortcutAssign          = "Käytä";
    ls->shortcutPressText       = "Pikanäppäin (paina):";
    ls->shortcutHotkeyHint      = "(enintään 3 näppäintä)";
    ls->keyboardMappedHint      = "(enintään 3 näppäintä)";
    ls->shortcutTooltipAlsoBound = "Sidottu myös: ";
    ls->keyboardKeyFormat       = "%s-näppäin";
    ls->keyconfigResetTab       = "Palauta tämän välilehden näppäimet";
    ls->shortcutScheme          = "Näppäinprofiili:";
    ls->shortcutCartInsert1     = "Aseta moduli 1";
    ls->shortcutCartRemove1     = "Poista moduli 1";
    ls->shortcutCartInsert2     = "Aseta moduli 2";
    ls->shortcutCartRemove2     = "Poista moduli 2";
    ls->shortcutSpecialMenu1    = "Näytä erikoismodulivalikko moduliportille 1";
    ls->shortcutSpecialMenu2    = "Näytä erikoismodulivalikko moduliportille 2";
    ls->shortcutCartAutoReset   = "Käynnistä kone uudelleen modulin asettamisen jälkeen";
    ls->shortcutDiskInsertA     = "Aseta levytiedosto asemaan A";
    ls->shortcutDiskDirInsertA  = "Aseta hakemisto levyasemaksi A";
    ls->shortcutDiskRemoveA     = "Poista levy levyasemasta A";
    ls->shortcutDiskChangeA     = "Pika vaihda levy A";
    ls->shortcutDiskAutoResetA  = "Käynnistä kone uudelleen levyn lisäämisen jälkeen asemaan A";
    ls->shortcutDiskInsertB     = "Aseta levytiedosto asemaan B";
    ls->shortcutDiskDirInsertB  = "Aseta hakemisto levyasemaksi B";
    ls->shortcutDiskRemoveB     = "Poista levy levyasemasta B";
    ls->shortcutCasInsert       = "Aseta kasetti";
    ls->shortcutCasEject        = "Poista kasetti";
    ls->shortcutCasAutorewind   = "Muuta kasetin automaattista alkuunkelaustoimintoa";
    ls->shortcutCasReadOnly     = "Muuta kasetin kirjoitussuojausta";
    ls->shortcutCasSetPosition  = "Aseta kasetin kohta";
    ls->shortcutCasRewind       = "Kelaa kasetti alkuun";
    ls->shortcutCasSave         = "Tallenna kasetti-image";
    ls->shortcutPrnFormFeed     = "Vaihda tulostimessa sivua";
    ls->shortcutCpuStateLoad    = "Lataa tila";
    ls->shortcutCpuStateSave    = "Tallenna tila nimellä";
    ls->shortcutCpuStateQload   = "Tilan pikalataus";
    ls->shortcutCpuStateQsave   = "Tilan pikatallennus";
    ls->shortcutAudioCapture    = "Käynnistä/Pysäytä äänen kaappaus";
    ls->shortcutScreenshotOrig  = "Ota ruudunkaappaus";
    ls->shortcutScreenshotSmall = "Pieni filtteröimätön ruudunkaappaus";
    ls->shortcutScreenshotLarge = "Suuri filtteröimätön ruudunkaappaus";
    ls->shortcutQuit            = "Poistu blueMSX+:stä";
    ls->shortcutRunPause        = "Käynnistä/Keskeytä emulaatio";
    ls->shortcutStop            = "Pysäytä emulaatio";
    ls->shortcutResetHard       = "Kylmäkäynnistys";
    ls->shortcutResetSoft       = "Lämminkäynnistys";
    ls->shortcutResetClean      = "Täydellinen uudelleenkäynnistys";
    ls->shortcutSize1x          = "Aseta 1x-ikkunakoko";
    ls->shortcutSize2x          = "Aseta 2x-ikkunakoko";
    ls->shortcutSize3x          = "Aseta 3x-ikkunakoko";
    ls->shortcutSize4x          = "Aseta 4x-ikkunakoko";
    ls->shortcutSize5x          = "Aseta 5x-ikkunakoko";
    ls->shortcutSize6x          = "Aseta 6x-ikkunakoko";
    ls->shortcutSize7x          = "Aseta 7x-ikkunakoko";
    ls->shortcutSize8x          = "Aseta 8x-ikkunakoko";
    ls->shortcutSizeFullscreen  = "Aseta kokoruututila";
    ls->shortcutYm2413BackendCycle = "Vaihda MSX-MUSIC taustaohjainta";
    ls->shortcutY8950BackendCycle  = "Vaihda MSX-AUDIO taustaohjainta";
    ls->shortcutSizeMinimized   = "Pienennä ikkuna";
    ls->shortcutToggleFullscren = "Vaihda kokoruututilaa";
    ls->shortcutMenuBarToggle   = "Näytä/piilota valikkorivi";
    ls->shortcutVolumeIncrease  = "Nosta äänenvoimakkuutta";
    ls->shortcutVolumeDecrease  = "Laske äänenvoimakkuutta";
    ls->shortcutVolumeMute      = "Hiljennä äänet";
    ls->shortcutVolumeStereo    = "Muuta mono/stereo";
    ls->shortcutSwitchMsxAudio  = "Muuta MSX-AUDIO kytkimen tila";
    ls->shortcutSwitchFront     = "Muuta Panasonic aplikaatiokytkimen tila";
    ls->shortcutSwitchPause     = "Muuta Pause-näppäimen tilaa";
    ls->shortcutToggleMouseLock = "Yhdistä/katkaise PC-hiiri MSX:ään";
    ls->shortcutEmuSpeedMax     = "Maksimi emulointinopeus";
    ls->shortcutEmuPlayReverse  = "Taaksepäin suoritus";                     // New in 2.8.3
    ls->shortcutEmuFrameAdvance = "Yksi kuva eteenpäin";
    ls->shortcutEmuAdvanceToChange = "Eteenpäin seuraavaan näytön päivitykseen";
    ls->shortcutEmuBackFrame    = "Yksi kuva taaksepäin";
    ls->shortcutEmuBackToChange = "Taaksepäin edelliseen näytön päivitykseen";
    ls->shortcutEmuSpeedToggle  = "Vaihda maksimi emulointinopeus";
    ls->shortcutEmuSpeedNormal  = "Normaali emulointinopeus";
    ls->shortcutEmuSpeedInc     = "Nopeuta emulointia";
    ls->shortcutEmuSpeedDec     = "Hidasta emulointia";
    ls->shortcutThemeSwitch     = "Vaihda teemaa";
    ls->shortcutShowEmuProp     = "Näytä emulaatioasetukset";
    ls->shortcutShowVideoProp   = "Näytä videoasetukset";
    ls->shortcutShowAudioProp   = "Näytä ääniasetukset";
    ls->shortcutShowCtrlProp    = "Näytä kontrolliasetukset";
    ls->shortcutShowEffectsProp = "Näytä tehostetiedot";     // New in 2.9
    ls->shortcutShowSettProp    = "Näytä yleisasetukset";
    ls->shortcutShowPorts       = "Näytä liitäntäasetukset";
    ls->shortcutShowLanguage    = "Näytä kielivalinnat";
    ls->shortcutShowMachines    = "Näytä tietokonemuokkain";
    ls->shortcutShowShortcuts   = "Näytä pikanäppäinvalinnat";
    ls->shortcutShowKeyboard    = "Näytä Peliohjain / Näppäimistöasetukset";
    ls->shortcutShowMixer       = "Näytä Mixeri";
    ls->shortcutShowDebugger    = "Näytä Debugger";
    ls->shortcutShowTrainer     = "Näytä Trainer";
    ls->shortcutShowHelp        = "Näytä ohjeet";
    ls->shortcutShowAbout       = "Näytä Tietoja blueMSX+:stä";
    ls->shortcutShowFiles       = "Näytä tiedosto asetukset";
    ls->shortcutToggleSpriteEnable = "Näytä/Piilota Spritet";
    ls->shortcutToggleFdcTiming = "Vaihda FDD-käytön kiihdytys";
    ls->shortcutToggleHddSdBoost = "Vaihda HDD/SD-käytön kiihdytys";
    ls->shortcutToggleNoSpriteLimits = "Vaihda spritejen rajoitus";                 // New in 2.9
    ls->shortcutEnableMsxKeyboardQuirk = "Emuloi MSX-näppäimistön erikoisuus";              // New in 2.9
    ls->shortcutToggleCpuTrace  = "Ota käyttöön/Poista käytöstä Prosessorin jäljitystoiminto";
    ls->shortcutVideoLoad       = "Uusinta: Lataa tiedostosta";             
    ls->shortcutVideoPlay       = "Uusinta: Toista viimeisin";   
    ls->shortcutVideoRecord     = "Uusinta: Nauhoita";              
    ls->shortcutVideoStop       = "Uusinta: Pysäytä";                
    ls->shortcutVideoRender     = "Uusinta: Vie videoksi";   


    //----------------------
    // Keyboard config lines
    //----------------------

    ls->keyconfigSelectedKey    = "Emuloitava näppäin:";
    ls->keyconfigMappedTo       = "PC-näppäin:";
    ls->keyconfigMappingScheme  = "Näppäinkarttaprofiili:";

    
    //----------------------
    // Rom type lines
    //----------------------

    ls->romTypeStandard         = "Standardi";

    ls->romTypeZenima80         = "Zemina 80 in 1";
    ls->romTypeZenima90         = "Zemina 90 in 1";
    ls->romTypeZenima126        = "Zemina 126 in 1";

    ls->romTypeSccMirrored      = "SCC peilattu";
    ls->romTypeSccExtended      = "SCC laajennettu";

    ls->romTypeKonamiGeneric    = "Konami Yleinen";

    ls->romTypeMirrored         = "Peilattu ROM";
    ls->romTypeNormal           = "Tavallinen ROM";
    ls->romTypeDiskPatch        = "Tavallinen + korjaus levyltä";
    ls->romTypeCasPatch         = "Tavallinen + korjaus kasetilta";
    ls->romTypeTc8566afFdc      = "TC8566AF Diskettiasemaohjain";
    ls->romTypeTc8566afTrFdc    = "TC8566AF Turbo-R Diskettiasemaohjain";
    ls->romTypeMicrosolFdc      = "Microsol Diskettiasemaohjain";
    ls->romTypeNationalFdc      = "National Diskettiasemaohjain";
    ls->romTypePhilipsFdc       = "Philips Diskettiasemaohjain";
    ls->romTypeSvi738Fdc        = "SVI-738 Diskettiasemaohjain";
    ls->romTypeMappedRam        = "Mapper RAM";
    ls->romTypeMirroredRam1k    = "1kB peilattu RAM";
    ls->romTypeMirroredRam2k    = "2kB peilattu RAM";
    ls->romTypeNormalRam        = "Tavallinen RAM";

    ls->romTypeTurborPause      = "Turbo-R Pause";
    ls->romTypeF4deviceNormal   = "Tavallinen F4 portti";
    ls->romTypeF4deviceInvert   = "Käännetty F4 portti";

    ls->romTypeTurborTimer      = "Turbo-R Ajastin";

    ls->romTypeNormal4000       = "Tavallinen #4000";
    ls->romTypeNormalC000       = "Tavallinen #C000";

    ls->romTypeExtRam           = "Ulkoinen RAM";
    ls->romTypeExtRam16         = "16kB Ulkoinen RAM";
    ls->romTypeExtRam32         = "32kB Ulkoinen RAM";
    ls->romTypeExtRam48         = "48kB Ulkoinen RAM";
    ls->romTypeExtRam64         = "64kB Ulkoinen RAM";
    ls->romTypeExtRam512        = "512kB Ulkoinen RAM";
    ls->romTypeExtRam1mb        = "1MB Ulkoinen RAM";
    ls->romTypeExtRam2mb        = "2MB Ulkoinen RAM";
    ls->romTypeExtRam4mb        = "4MB Ulkoinen RAM";

    ls->romTypeSvi328Cart       = "SVI-328 Moduli";
    ls->romTypeSvi328Fdc        = "SVI-328 Levyasemaohjain";
    ls->romTypeSvi328RsIde      = "SVI-328 RS IDE";
    ls->romTypeSvi328Prn        = "SVI-328 Tulostin";
    ls->romTypeSvi328Uart       = "SVI-328 Sarjaportti";
    ls->romTypeSvi328col80      = "SVI-328 80-merkin kortti";
    ls->romTypeSvi727col80      = "SVI-727 80-merkin kortti";
    ls->romTypeColecoCart       = "Coleco Moduli";
    ls->romTypeSg1000Cart       = "SG-1000 Moduli";
    ls->romTypeSc3000Cart       = "SC-3000 Moduli";

    ls->romTypeMsxPrinter       = "MSX tulostin";
    ls->romTypeTurborPcm        = "Turbo-R PCM piiri";
    
    ls->romTypeNms8280Digitiz   = "Philips NMS-8280 Digitoija";
    ls->romTypeHbiV1Digitiz     = "Sony HBI-V1 Digitoija";
    
    
    //----------------------
    // Debug type lines
    // Note: Only needs translation if debugger is translated
    //----------------------

    ls->dbgMemVisible           = "Näkyvä muisti";
    ls->dbgMemRamNormal         = "Normaali";
    ls->dbgMemRamMapped         = "Sivutettu";
    ls->dbgMemYmf278            = "YMF278 Sample RAM";
    ls->dbgMemAy8950            = "AY8950 Sample RAM";
    ls->dbgMemScc               = "Muisti";
    ls->dbgCallstack            = "Kutsupino";
    ls->dbgRegs                 = "Rekisterit";
    ls->dbgRegsCpu              = "CPU Rekisterit";
    ls->dbgRegsYmf262           = "YMF262 Rekisterit";
    ls->dbgRegsYmf278           = "YMF278 Rekisterit";
    ls->dbgRegsAy8950           = "AY8950 Rekisterit";
    ls->dbgRegsYm2413           = "YM2413 Rekisterit";
    ls->dbgDevRamMapper         = "RAM Mapper";
    ls->dbgDevRam               = "RAM";
    ls->dbgDevF4Device          = "F4 Portti";
    ls->dbgDevKorean80          = "Korea 80";
    ls->dbgDevKorean90          = "Korea 90";
    ls->dbgDevKorean128         = "Korea 128";
    ls->dbgDevFdcMicrosol       = "Microsol levyohjain";

    ls->dbgDevPrinter           = "Tulostin";

    ls->dbgDevSviFdc            = "SVI levyohjain";
    ls->dbgDevSviPrn            = "SVI Tulostin";
    ls->dbgDevSvi80Col          = "SVI 80-merkkiä";

    ls->dbgDevRtc               = "Kellopiiri";
    ls->dbgDevTrPause           = "tR Pause";


    //----------------------
    // Debug type lines
    // Note: Can only be translated to european languages
    //----------------------
   ls->aboutScrollThanksTo      = "Kiitoksen ansaitsevat : ";
   ls->aboutScrollAndYou        = "sekä SINÄ !!!!";
};

#endif
