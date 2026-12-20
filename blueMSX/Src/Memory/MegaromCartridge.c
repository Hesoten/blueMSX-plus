/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Memory/MegaromCartridge.c,v $
**
** $Revision: 1.65 $
**
** $Date: 2009-04-30 03:53:28 $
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
#include "MegaromCartridge.h"
#include "MediaDb.h"
#include "RomLoader.h"
#include "SlotManager.h"
#include "Board.h"

#include "ramMapper.h"
#include "ramNormal.h"
#include "romMapperNms1210Rs232.h"
#include "romMapperStandard.h"
#include "romMapperMsxDos2.h"
#include "romMapperKonami5.h"
#include "romMapperNormal.h"
#include "romMapperKonami4.h"
#include "romMapperASCII8.h"
#include "romMapperASCII16.h"
#include "romMapperGameMaster2.h"
#include "romMapperASCII8sram.h"
#include "romMapperASCII16sram.h"
#include "romMapperKoei.h"
#include "romMapperASCII16nf.h"
#include "romMapperKonami4nf.h"
#include "romMapperKanji.h"
#include "romMapperKanji12.h"
#include "romMapperHolyQuran.h"
#include "romMapperMegaRAM.h"
#include "romMapperMsxAudio.h"
#include "romMapperPlain.h"
#include "romMapperBasic.h"
#include "romMapperHarryFox.h"
#include "romMapperHalnote.h"
#include "romMapperRType.h"
#include "romMapperCrossBlaim.h"
#include "romMapperLodeRunner.h"
#include "romMapperKorean80.h"
#include "romMapperKorean90.h"
#include "romMapperKorean126.h"
#include "romMapperKorean128.h"
#include "romMapperNamco.h"
#include "romMapperWonderKid.h"
#include "romMapperMatraCompilation.h"
#include "romMapperPortMulticart.h"
#include "romMapperZemina25.h"
#include "romMapperSuperSwangi.h"
#include "romMapperSccFlashCart.h"
#include "romMapperKonamiSynth.h"
#include "romMapperKonamiKeyboardMaster.h"
#include "romMapperKonamiWordPro.h"
#include "romMapperMajutsushi.h"
#include "romMapperPAC.h"
#include "romMapperFMPAC.h"
#include "romMapperFMPAK.h"
#include "romMapperSCCplus.h"
#include "romMapperDisk.h"
#include "romMapperTC8566AF.h"
#include "romMapperMicrosol.h"
#include "romMapperNationalFdc.h"
#include "romMapperPhilipsFdc.h"
#include "romMapperSvi707Fdc.h"
#include "romMapperSvi738Fdc.h"
#include "romMapperSonyHBI55.h"
#include "romMapperMoonsound.h"
#ifdef WIN32
#include "romMapperGameReader.h"
#endif
#include "romMapperSunriseIDE.h"
#include "romMapperBeerIDE.h"
#include "romMapperGIDE.h"
#include "romMapperSg1000Castle.h"
#include "romMapperMicrosolVmx80.h"
#include "romMapperSvi727.h"
#include "romMapperSonyHBIV1.h"
#include "romMapperFmDas.h"
#include "romMapperSfg05.h"
#include "romMapperSf7000Ipl.h"
#include "romMapperPlayBall.h"
#include "romMapperObsonet.h"
#include "romMapperSg1000.h"
#include "romMapperSegaBasic.h"
#include "romMapperCvMegaCart.h"
#include "romMapperActivisionPcb.h"
#include "romMapperDumas.h"
#include "sramMapperMegaSCSI.h"
#include "sramMapperEseSCC.h"
#include "romMapperNoWind.h"
#include "romMapperGoudaSCSI.h"
#include "romMapperMegaFlashRomScc.h"
#include "romMapperMegaFlashRomSccPlus.h"
#include "AmdFlash.h"
#include "romMapperMegaFlashRomSccPlusSD.h"
#include "romMapperRookieDrive.h"
#include "romMapperGfx9000.h"
#include "romMapperV9968Cart.h"
#include "romMapperASCII16X.h"
#include "romMapperNeo8.h"
#include "romMapperNeo16.h"
#include "romMapperYamanooto.h"
#include "romMapperFlashRomScc.h"
#include "romMapperForteII.h"
#include "romMapperMatraINK.h"
#include "romMapperNettouYakyuu.h"
#include "romMapperNet.h"
#include "romMapperJoyrexPsg.h"
#include "romMapperMakoto.h"
#include "romMapperArc.h"
#include "romMapperDooly.h"
#include "romMapperSg1000RamExpander.h"
#include "romMapperMuPack.h"
#include "romMapperY8960.h"
#include "romMapperSmxWifi.h"
#include "Properties.h"
#include "sramLoader.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>


#include "romExclusion.h"


typedef struct {
    struct {
        int slot;
        int sslot;
    } cart[2];
} CartridgeInfo;


CartridgeInfo cartridgeInfo;


/* Looks up the Shared Roms file name and ROM size for an SFG cart name.
** Returns 0 for any other cart. */
static int sfgSharedRom(const char* cart, const char** file, int* size)
{
    if (strcmp(cart, CARTNAME_SFG01) == 0) {
        *file = SFG01_ROM_FILE;
        *size = SFG01_ROM_SIZE;
        return 1;
    }
    if (strcmp(cart, CARTNAME_SFG05) == 0) {
        *file = SFG05_ROM_FILE;
        *size = SFG05_ROM_SIZE;
        return 1;
    }
    return 0;
}

/* The SCC+ empty cartridge once saved its 1 MB flash in the 512 kB one's
** MegaFlashRomScc.sram. *data gets it while the SCC+ has no file of its own;
** returns the file that could not be checked or read, else NULL. plus: for
** the SCC+ cartridge, whose own file that is. */
static const char* oldSccPlusFlash(char* newName, int plus, UInt8** data, int* size)
{
    static char oldName[512];
    int newStatus;
    int oldStatus;
    int length;

    *data = NULL;
    strcpy(newName, sramCreateFilenameWithSuffix("MegaFlashRomSccPlus.rom", "", ".sram"));
    strcpy(oldName, sramCreateFilenameWithSuffix("MegaFlashRomScc.rom", "", ".sram"));
    newStatus = sramFileStatus(newName, &length);
    if (newStatus == SRAM_FILE_PRESENT) {
        return NULL;
    }
    if (newStatus == SRAM_FILE_ERROR && plus) {
        return newName;
    }
    oldStatus = sramFileStatus(oldName, &length);
    if (oldStatus == SRAM_FILE_ERROR) {
        return oldName;
    }
    if (oldStatus != SRAM_FILE_PRESENT || length != 0x100000) {
        return NULL;
    }
    if (newStatus == SRAM_FILE_ERROR) {
        return newName;
    }
    *data = sramLoadFile(oldName, size);
    if (*data == NULL || *size != 0x100000) {
        free(*data);
        *data = NULL;
        return oldName;
    }
    return NULL;
}

void cartridgeSetSlotInfo(int cartNo, int slot, int sslot) 
{
    cartridgeInfo.cart[cartNo].slot  = slot;
    cartridgeInfo.cart[cartNo].sslot = sslot;
}

int cartridgeInsert(int cartNo, RomType romType, const char* cart, const char* cartZip)
{
    const char* romName = cartZip != NULL ? cartZip : cart;
    int success = 1;
    UInt8* buf;
    int size;
    int slot  = cartridgeInfo.cart[cartNo].slot;
    int sslot = cartridgeInfo.cart[cartNo].sslot;
    const char* sfgFile;
    int sfgSize;

    // Delete old cartridge
    slotRemove(slot, sslot);
    slotClearContents(slot, sslot);

    if (cart == NULL) {
        return 0;
    }

    /* Named here because no mapper keeps the file it was built from. */
    {
        const char* leaf = strrchr(romName, '\\');
        const char* slash = strrchr(romName, '/');
        char text[96];

        /* A path can mix the two, as in C:\blueMSX\Machines/Shared Roms/X.rom. */
        if (leaf == NULL || (slash != NULL && slash > leaf)) {
            leaf = slash;
        }
        leaf = leaf != NULL ? leaf + 1 : romName;

        /* An SRAM cartridge such as PAC has no file, so only its type names it. */
        if (leaf[0] == 0) {
            sprintf(text, "%.40s", romTypeToString(romType));
        }
        else {
            sprintf(text, "%.48s (%.40s)", leaf, romTypeToString(romType));
        }
        slotAddContents(slot, sslot, text);
    }

    /* I/O-port devices plugged as a cartridge do not occupy the slot. */
    if (romType == ROM_JOYREXPSG || romType == ROM_MOONSOUND) {
        mixerSetCreateSlot(boardGetMixer(), -1, -1);
    }
    else {
        mixerSetCreateSlot(boardGetMixer(), slot, sslot);
    }

    switch (romType) {
    case ROM_EXTRAM16KB:
        success &= ramNormalCreate(0x4000, slot, sslot, 4, NULL, NULL);
        break;
    case ROM_EXTRAM32KB:
        success &= ramNormalCreate(0x8000, slot, sslot, 0, NULL, NULL);
        break;
    case ROM_EXTRAM48KB:
        success &= ramNormalCreate(0xc000, slot, sslot, 0, NULL, NULL);
        break;
    case ROM_EXTRAM64KB:
        success &= ramNormalCreate(0x10000, slot, sslot, 0, NULL, NULL);
        break;
    case ROM_EXTRAM512KB:
        success &= ramMapperCreate(0x80000, slot, sslot, 0, NULL, NULL);
        break;
        
    case ROM_EXTRAM1MB:
        success &= ramMapperCreate(0x100000, slot, sslot, 0, NULL, NULL);
        break;
        
    case ROM_EXTRAM2MB:
        success &= ramMapperCreate(0x200000, slot, sslot, 0, NULL, NULL);
        break;
        
    case ROM_EXTRAM4MB:
        success &= ramMapperCreate(0x400000, slot, sslot, 0, NULL, NULL);
        break;

    case ROM_MEGARAM128:
        success &= romMapperMegaRAMCreate(0x20000, slot, sslot, 0);
        break;

    case ROM_MEGARAM256:
        success &= romMapperMegaRAMCreate(0x40000, slot, sslot, 0);
        break;

    case ROM_MEGARAM512:
        success &= romMapperMegaRAMCreate(0x80000, slot, sslot, 0);
        break;

    case ROM_MEGARAM768:
        success &= romMapperMegaRAMCreate(0xc0000, slot, sslot, 0);
        break;

    case ROM_MEGARAM2M:
        success &= romMapperMegaRAMCreate(0x200000, slot, sslot, 0);
        break;

    case ROM_PAC:
        success &= romMapperPACCreate("PacA.rom", NULL, 0, slot, sslot, 2);
        break;

#ifdef WIN32
    case ROM_GAMEREADER:
        success &= romMapperGameReaderCreate(cartNo, slot, sslot);
        break;
#endif

    case ROM_JOYREXPSG:
        success &= romMapperJoyrexPsgCreate(slot, sslot);
        break;

    case ROM_GFX9000:
        success &= romMapperGfx9000Create(slot, sslot);
        break;

    case ROM_VIDEO9000:
        success &= romMapperVideo9000Create(slot, sslot);
        break;

    case ROM_V9968CART:
        success &= romMapperV9968CartCreate(slot, sslot);
        break;

    case ROM_MAKOTO:
        success &= romMapperMakotoCreate(slot, sslot);
        break;

    case ROM_GIDE:
        success &= romMapperGIdeCreate(cartNo, slot, sslot);
        break;

    case ROM_NMS1210:
        romMapperNms1210Rs232Create(slot, sslot, 2);
        break;

    case SRAM_MEGASCSI128:
        success &= sramMapperMegaSCSICreate("", NULL, 0x20000, slot, sslot, 2, cartNo, 1);
        break;

    case SRAM_MEGASCSI256:
        success &= sramMapperMegaSCSICreate("", NULL, 0x40000, slot, sslot, 2, cartNo, 1);
        break;

    case SRAM_MEGASCSI512:
        success &= sramMapperMegaSCSICreate("", NULL, 0x80000, slot, sslot, 2, cartNo, 1);
        break;

    case SRAM_MEGASCSI1MB:
        success &= sramMapperMegaSCSICreate("", NULL, 0x100000, slot, sslot, 2, cartNo, 1);
        break;

    case SRAM_ESERAM128:
        success &= sramMapperMegaSCSICreate("", NULL, 0x20000, slot, sslot, 2, 0, 0);
        break;

    case SRAM_ESERAM256:
        success &= sramMapperMegaSCSICreate("", NULL, 0x40000, slot, sslot, 2, 0, 0);
        break;

    case SRAM_ESERAM512:
        success &= sramMapperMegaSCSICreate("", NULL, 0x80000, slot, sslot, 2, 0, 0);
        break;

    case SRAM_ESERAM1MB:
        success &= sramMapperMegaSCSICreate("", NULL, 0x100000, slot, sslot, 2, 0, 0);
        break;

    case SRAM_WAVESCSI128:
        success &= sramMapperEseSCCCreate("", NULL, 0x20000, slot, sslot, 2, cartNo, 1);
        break;

    case SRAM_WAVESCSI256:
        success &= sramMapperEseSCCCreate("", NULL, 0x40000, slot, sslot, 2, cartNo, 1);
        break;

    case SRAM_WAVESCSI512:
        success &= sramMapperEseSCCCreate("", NULL, 0x80000, slot, sslot, 2, cartNo, 1);
        break;

    case SRAM_WAVESCSI1MB:
        success &= sramMapperEseSCCCreate("", NULL, 0x100000, slot, sslot, 2, cartNo, 1);
        break;

    case SRAM_ESESCC128:
        success &= sramMapperEseSCCCreate("", NULL, 0x20000, slot, sslot, 2, 0, 0);
        break;

    case SRAM_ESESCC256:
        success &= sramMapperEseSCCCreate("", NULL, 0x40000, slot, sslot, 2, 0, 0);
        break;

    case SRAM_ESESCC512:
        success &= sramMapperEseSCCCreate("", NULL, 0x80000, slot, sslot, 2, 0, 0);
        break;

    case ROM_FMPAC:
        if (cart[strlen(cart) - 4] != '.') {
            buf = romLoadShared(ROM_FMPAC, "FMPAC.rom", &size);
            if (buf != NULL) {
                if (!romMapperFMPACCreate("FmPacA.rom", buf, size, slot, sslot, 2)) {
                    romRejectShared(ROM_FMPAC, "FMPAC.rom");
                    success = 0;
                }
                free(buf);
            }
            else {
                static UInt8 romFMPAC[0x10000] = {
                    0x41, 0x42, 0x00, 0x00, 0x82, 0x40, 0x00, 0x00, 
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x50, 0x41, 0x43, 0x32, 0x4f, 0x50, 0x4c, 0x4c
                };
                success &= romMapperFMPACCreate("FmPacA.rom", romFMPAC, 0x10000, slot, sslot, 2);
            }
            break;
        }
        // Fall through.. 
    default:
        // Load roms for Special Carts
        if (strcmp(cart, "Sunrise IDE") == 0) {
            buf = romLoadShared(ROM_SUNRISEIDE, "SUNRISEIDE.rom", &size);
            if (buf == 0) {
                success &= romMapperSunriseIdeCreate(cartNo, romName, NULL, 0, slot, sslot, 0);
                break;
            }
        }
        // Load roms for Special Carts
        else if (strcmp(cart, "Beer IDE") == 0) {
            buf = romLoadShared(ROM_BEERIDE, "beeride.rom", &size);
            if (buf == 0) {
                success &= romMapperBeerIdeCreate(cartNo, romName, NULL, 0, slot, sslot, 0);
                break;
            }
        }
        // Load roms for Special Carts
        else if (strcmp(cart, "Gouda SCSI") == 0) {
            buf = romLoadShared(ROM_GOUDASCSI, "novaxis.rom", &size);
            if (buf == 0) {
                success &= romMapperGoudaSCSICreate(cartNo, romName, NULL, 0, slot, sslot, 2);
                break;
            }
        }
        // Load roms for Special Carts
        else if (strcmp(cart, "Nowind MSXDOS1") == 0) {
            buf = romLoadShared(ROM_NOWIND, "nowindDos1.rom", &size);
        }
        // Load roms for Special Carts
        else if (strcmp(cart, "Nowind MSXDOS2") == 0) {
            buf = romLoadShared(ROM_NOWIND, "nowindDos2.rom", &size);
        }
        else if (strcmp(cart, "MoonSound") == 0) {
            buf = romLoadShared(ROM_MOONSOUND, "MOONSOUND.rom", &size);
        }
        else if (strcmp(cart, CARTNAME_SMXWIFI) == 0) {
            buf = romLoadShared(ROM_SMXWIFI, SMX_WIFI_ROM_FILE, &size);
        }
        else if (sfgSharedRom(cart, &sfgFile, &sfgSize)) {
            buf = romLoadShared(romType, sfgFile, &size);
        }
        else {
            buf = romLoad(cart, cartZip, &size);
        }
        if (buf == NULL) {
            switch (romType) {
            case ROM_SNATCHER:
                success &= romMapperSCCplusCreate(NULL, NULL, 0, slot, sslot, 2, SCC_SNATCHER);
                break;

            case ROM_SDSNATCHER:
                success &= romMapperSCCplusCreate(NULL, NULL, 0, slot, sslot, 2, SCC_SDSNATCHER);
                break;

            case ROM_SCCMIRRORED:
                success &= romMapperSCCplusCreate(NULL, NULL, 0, slot, sslot, 2, SCC_MIRRORED);
                break;

            case ROM_SCCEXTENDED:
                success &= romMapperSCCplusCreate(NULL, NULL, 0, slot, sslot, 2, SCC_KONAMI);
                break;

            case ROM_SCC:
                success &= romMapperSCCplusCreate(romName, NULL, 0, slot, sslot, 2, SCC_KONAMI);
                break;

            case ROM_SCCPLUS:
                success &= romMapperSCCplusCreate(romName, NULL, 0, slot, sslot, 2, SCCP_EXTENDED);
                break;

            case ROM_SONYHBI55:
                success &= romMapperSonyHBI55Create(slot, sslot);
                break;

            case ROM_MEGAFLSHSCC:
                {
                    char sccPlusName[512];
                    int oldSize = 0;
                    UInt8* old;
                    const char* failed = oldSccPlusFlash(sccPlusName, 0, &old, &oldSize);

                    /* This cartridge saves over the start of the old file, so it
                    ** keeps nothing until the SCC+ data is safe under its own name. */
                    int problem = AMDFLASH_PROBLEM_UNREADABLE;

                    if (old != NULL && !sramSaveReplace(sccPlusName, old, oldSize)) {
                        failed = sccPlusName;
                        problem = AMDFLASH_PROBLEM_UNWRITABLE;
                    }
                    free(old);
                    if (failed != NULL) {
                        amdFlashReportProblem(problem, failed, "MegaFlashRomScc");
                        success &= romMapperMegaFlashRomSccCreateUnsaved("MegaFlashRomScc.rom", slot, sslot, 2);
                        break;
                    }
                }
                success &= romMapperMegaFlashRomSccCreate("MegaFlashRomScc.rom", NULL, 0, slot, sslot, 2, 0, 0x80000, 0);
                break;

            case ROM_MEGAFLSHSCCPLUS:
                {
                    char sccPlusName[512];
                    int oldSize = 0;
                    UInt8* old;
                    const char* failed = oldSccPlusFlash(sccPlusName, 1, &old, &oldSize);

                    /* Saved under the new name when the cartridge is removed; a blank
                    ** saved there instead would leave the old data behind for good. */
                    if (failed != NULL) {
                        amdFlashReportProblem(AMDFLASH_PROBLEM_UNREADABLE, failed, "MegaFlashRomSccPlus");
                    }
                    success &= romMapperMegaFlashRomSccPlusCreate("MegaFlashRomSccPlus.rom", old,
                                                                  old != NULL ? oldSize : 0, slot, sslot,
                                                                  failed != NULL ? AMDFLASH_PERSIST_NONE
                                                                                 : AMDFLASH_PERSIST_FULL);
                    free(old);
                }
                break;

            case ROM_MEGAFLSHSCCPLUS_SD:
                success &= romMapperMegaFlashRomSccPlusSDCreate(cartNo, slot, sslot, 2);
                break;

            case ROM_ROOKIEDRIVE:
                success &= romMapperRookieDriveCreate(cartNo, slot, sslot, 2);
                break;

            case ROM_ASCII16X:
                success &= romMapperASCII16XCreate("ASCII16X.rom", NULL, 0, slot, sslot, 2);
                break;

            case ROM_YAMANOOTO:
                success &= romMapperYamanootoCreate("Yamanooto.rom", NULL, 0, slot, sslot, 2);
                break;

            case ROM_FLASHROMSCC:
                success &= romMapperFlashRomSccCreate("FlashRomScc.rom", NULL, 0, slot, sslot, 2);
                break;

            case ROM_Y8960:
                success &= romMapperY8960CartCreate(romName, NULL, 0, slot, sslot);
                break;

            case ROM_MOONSOUND:
                /* The FM part and the sample RAM still work without the wave ROM. */
                if (strcmp(cart, "MoonSound") == 0) {
                    success &= romMapperMoonsoundCreate(romName, NULL, 0, 640, slot, sslot);
                }
                break;

            case ROM_MSXAUDIO:
                if (strcmp(cart, "MSX-AUDIO") == 0) {
                    success &= romMapperMsxAudioCreate(romName, NULL, 0, slot, sslot, 0);
                }
                break;

            case ROM_SMXWIFI:
                success &= romMapperSmxWifiCreate(NULL, 0, slot, sslot);
                break;

            case ROM_YAMAHASFG01:
            case ROM_YAMAHASFG05:
                /* The YM2151 and the MIDI ports still work without the ROM. */
                if (sfgSharedRom(cart, &sfgFile, &sfgSize)) {
                    success &= romMapperSfg05Create(romName, NULL, sfgSize, slot, sslot, 0);
                }
                break;
            }
            break;
        }
        
        if (romType == ROM_UNKNOWN) {
            MediaType* mediaType = mediaDbGuessRom(buf, size);
            romType =  mediaDbGetRomType(mediaType);
        }

        switch (romType) {
        case ROM_0x0000:
            success &= romMapperNormalCreate(romName, buf, size, slot, sslot, 0);
            break;

        case ROM_0x4000:
            success &= romMapperNormalCreate(romName, buf, size, slot, sslot, 2);
            break;
            
        case ROM_0xC000:
            success &= romMapperNormalCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_BASIC:
            success &= romMapperBasicCreate(romName, buf, size, slot, sslot, 4);
            break;

        case ROM_FMDAS:
            success &= romMapperFmDasCreate(romName, buf, size, slot, sslot, 0);
            break;

        case ROM_PLAIN:
            success &= romMapperPlainCreate(romName, buf, size, slot, sslot, 0);
            break;

        case ROM_NAMCO:
            success &= romMapperNamcoCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_NETTOUYAKYUU:
            success &= romMapperNettouYakyuuCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_MATRAINK:
            success &= romMapperMatraINKCreate(romName, buf, size, slot, sslot, 0);
            break;

        case ROM_FORTEII:
            success &= romMapperForteIICreate(romName, buf, size, slot, sslot, 0);
            break;

        case ROM_FMPAK:
            success &= romMapperFMPAKCreate(romName, buf, size, slot, sslot, 0);
            break;

        case ROM_STANDARD:
            success &= romMapperStandardCreate(romName, buf, size, slot, sslot, 2);
            break;
            
        case ROM_MSXDOS2:
            success &= romMapperMsxDos2Create(romName, buf, size, slot, sslot, 2);
            break;
            
        case ROM_KONAMI5:
            success &= romMapperKonami5Create(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_MUPACK:
            success &= romMapperMuPackCreate(romName, buf, size, slot, sslot, 2);
            break;


        case ROM_MANBOW2:
            if (size > 0x70000) size = 0x70000;
            success &= romMapperMegaFlashRomSccCreate(romName, buf, size, slot, sslot, 2, 0x7f, 0x80000, 0);
            break;

        case ROM_MANBOW2_V2:
            success &= romMapperMegaFlashRomSccCreate(romName, buf, size, slot, sslot, 2, 0x7f, 0x100000, 1);
            break;

        case ROM_HAMARAJANIGHT:
            success &= romMapperMegaFlashRomSccCreate(romName, buf, size, slot, sslot, 2, 0xcf, 0x100000, 1);
            break;

        case ROM_MEGAFLSHSCC:
            success &= romMapperMegaFlashRomSccCreate(romName, buf, size, slot, sslot, 2, 0, 0x80000, 0);
            break;

        case ROM_MEGAFLSHSCCPLUS:
            success &= romMapperMegaFlashRomSccPlusCreate(romName, buf, size, slot, sslot,
                                                          AMDFLASH_PERSIST_FULL);
            break;

        case ROM_MEGAFLSHSCCPLUS_SD:
            success &= romMapperMegaFlashRomSccPlusSDCreate(cartNo, slot, sslot, 2);
            break;

        case ROM_ASCII16X:
            success &= romMapperASCII16XCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_NEO8:
            success &= romMapperNeo8Create(romName, buf, size, slot, sslot, 0);
            break;

        case ROM_NEO16:
            success &= romMapperNeo16Create(romName, buf, size, slot, sslot, 0);
            break;

        case ROM_YAMANOOTO:
            success &= romMapperYamanootoCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_FLASHROMSCC:
            success &= romMapperFlashRomSccCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_OBSONET:
            success &= romMapperObsonetCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_SMXWIFI:
            if (size != SMX_WIFI_ROM_SIZE && strcmp(cart, CARTNAME_SMXWIFI) == 0) {
                romRejectShared(ROM_SMXWIFI, SMX_WIFI_ROM_FILE);
            }
            success &= romMapperSmxWifiCreate(buf, size, slot, sslot);
            break;

        case ROM_NOWIND:
            success &= romMapperNoWindCreate(cartNo, romName, buf, size, slot, sslot, 0);
            break;

        case ROM_DUMAS:
            {
                // Try to load voice rom before creating the rom mapper
                char eepromName[512];
                int eepromSize = 0;
                UInt8* eepromData;
                int i;

                strcpy(eepromName, cart);
                for (i = (int)strlen(eepromName); i > 0 && eepromName[i] != '.'; i--);
                eepromName[i] = 0;
                strcat(eepromName, "_eeprom.rom");
                    
                eepromData = romLoad(eepromName, NULL, &eepromSize);
                success &= romMapperDumasCreate(romName, buf, size, slot, sslot, 2, eepromData, eepromSize);
                if (eepromData != NULL) {
                    free(eepromData);
                }
            }
            break;

        case ROM_SNATCHER:
            success &= romMapperSCCplusCreate(NULL, buf, size, slot, sslot, 2, SCC_SNATCHER);
            break;

        case ROM_SDSNATCHER:
            success &= romMapperSCCplusCreate(NULL, buf, size, slot, sslot, 2, SCC_SDSNATCHER);
            break;

        case ROM_SCCMIRRORED:
            success &= romMapperSCCplusCreate(NULL, buf, size, slot, sslot, 2, SCC_MIRRORED);
            break;

        case ROM_SCCEXTENDED:
            success &= romMapperSCCplusCreate(NULL, buf, size, slot, sslot, 2, SCC_EXTENDED);
            break;

        case ROM_SCC:
            success &= romMapperSCCplusCreate(romName, buf, size, slot, sslot, 2, SCC_EXTENDED);
            break;

        case ROM_SCCPLUS:
            success &= romMapperSCCplusCreate(romName, buf, size, slot, sslot, 2, SCCP_EXTENDED);
            break;

        case ROM_MOONSOUND:
            success &= romMapperMoonsoundCreate(romName, buf, size, 640, slot, sslot);
            buf = NULL; // Buffer ownership is transferred to YMF278
            break;
            
        case ROM_KONAMI4:
            success &= romMapperKonami4Create(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_MAJUTSUSHI:
            success &= romMapperMajutsushiCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_HOLYQURAN:
            success &= romMapperHolyQuranCreate(romName, buf, size, slot, sslot, 2);
            break;

		case ROM_KONAMISYNTH:
            success &= romMapperKonamiSynthCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_KONWORDPRO:
            success &= romMapperKonamiWordProCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_KONAMKBDMAS:
            {
                // Try to load voice rom before creating the rom mapper
                char voiceName[512];
                int voiceSize = 0;
                UInt8* voiceData;
                int i;

                strcpy(voiceName, cart);
                for (i = (int)strlen(voiceName); i > 0 && voiceName[i] != '.'; i--);
                voiceName[i] = 0;
                strcat(voiceName, "_voice.rom");
                    
                voiceData = romLoad(voiceName, NULL, &voiceSize);
                success &= romMapperKonamiKeyboardMasterCreate(romName, buf, size, slot, sslot, 2, voiceData, voiceSize);
                if (voiceData != NULL) {
                    free(voiceData);
                }
            }
            break;
            
        case ROM_ASCII8:
            success &= romMapperASCII8Create(romName, buf, size, slot, sslot, 2, 0);
            break;

        case ROM_ASCII8R:
            success &= romMapperASCII8Create(romName, buf, size, slot, sslot, 2, 1);
            break;
            
        case ROM_ASCII16:
            success &= romMapperASCII16Create(romName, buf, size, slot, sslot, 2, 0);
            break;
            
        case ROM_ASCII8SRAM:
            success &= romMapperASCII8sramCreate(romName, buf, size, slot, sslot, 2);
            break;
            
        case ROM_ASCII16SRAM:
            success &= romMapperASCII16sramCreate(romName, buf, size, slot, sslot, 2, 0x800);
            break;
            
        case ROM_ASCII16SRAM8:
            success &= romMapperASCII16sramCreate(romName, buf, size, slot, sslot, 2, 0x2000);
            break;
            
        case ROM_KOEI:
            success &= romMapperKoeiCreate(romName, buf, size, slot, sslot, 2);
            break;
            
        case ROM_KONAMI4NF:
            success &= romMapperKonami4nfCreate(romName, buf, size, slot, sslot, 2);
            break;
            
        case ROM_ASCII16NF:
            success &= romMapperASCII16nfCreate(romName, buf, size, slot, sslot, 2, 0);
            break;
            
        case ROM_GAMEMASTER2:
            success &= romMapperGameMaster2Create(romName, buf, size, slot, sslot, 2);
            break;
            
        case ROM_HARRYFOX:
            success &= romMapperHarryFoxCreate(romName, buf, size, slot, sslot, 2);
            break;
            
        case ROM_HALNOTE:
            success &= romMapperHalnoteCreate(romName, buf, size, slot, sslot, 0);
            break;
            
        case ROM_RTYPE:
            success &= romMapperRTypeCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_LODERUNNER:
            success &= romMapperLodeRunnerCreate(romName, buf, size, slot, sslot, 4);
            break;
            
        case ROM_CROSSBLAIM:
            success &= romMapperCrossBlaimCreate(romName, buf, size, slot, sslot, 0);
            break;
            
        case ROM_KOREAN80:
            success &= romMapperKorean80Create(romName, buf, size, slot, sslot, 2);
            break;
            
        case ROM_KOREAN90:
            success &= romMapperKorean90Create(romName, buf, size, slot, sslot, 2);
            break;
            
        case ROM_KOREAN126:
            success &= romMapperKorean126Create(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_KOREAN128:
            success &= romMapperKorean128Create(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_WONDERKID:
            success &= romMapperWonderKidCreate(romName, buf, size, slot, sslot, 0);
            break;

        case ROM_GENERIC16KB:
            success &= romMapperASCII16nfCreate(romName, buf, size, slot, sslot, 2, 1);
            break;

        case ROM_MSXWRITE:
            success &= romMapperASCII16Create(romName, buf, size, slot, sslot, 2, 1);
            break;

        case ROM_MATRACOMP:
            success &= romMapperMatraCompilationCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_ALALAMIAH30:
        case ROM_RETROHARD31:
            success &= romMapperPortMulticartCreate(romType, romName, buf, size, slot, sslot, 0);
            break;

        case ROM_ZEMINA25:
            success &= romMapperZemina25Create(romName, buf, size, slot, sslot, 0);
            break;

        case ROM_SUPERSWANGI:
            success &= romMapperSuperSwangiCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_RBSCFLASH:
            success &= romMapperRbscFlashCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_REPRO1:
        case ROM_REPRO2:
        case ROM_KONAMIUC:
            success &= romMapperSccFlashCartCreate(romType, romName, buf, size, slot, sslot, 2);
            break;

        case ROM_MSXAUDIO:
            success &= romMapperMsxAudioCreate(romName, buf, size, slot, sslot, 0);
            break;

        case ROM_YAMAHASFG01:
        case ROM_YAMAHASFG05:
            /* A Shared Roms file of another size is not used: it would make the
            ** other model or fail the insert. */
            if (sfgSharedRom(cart, &sfgFile, &sfgSize) && size != sfgSize) {
                romRejectShared(romType, sfgFile);
                success &= romMapperSfg05Create(romName, NULL, sfgSize, slot, sslot, 0);
            }
            else {
                success &= romMapperSfg05Create(romName, buf, size, slot, sslot, 0);
            }
            break;

        case ROM_YAMAHANET:
            success &= romMapperNetCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_SF7000IPL:
            success &= romMapperSf7000IplCreate(romName, buf, size, slot, sslot, 0);
            break;

        case ROM_DISKPATCH:
            success &= romMapperDiskCreate(romName, buf, size, slot, sslot, 2);
           break;

        case ROM_TC8566AF:
            success &= romMapperTC8566AFCreate(romName, buf, size, slot, sslot, 2, ROM_TC8566AF);
            break;

        case ROM_TC8566AF_TR:
            success &= romMapperTC8566AFCreate(romName, buf, size, slot, sslot, 2, ROM_TC8566AF_TR);
            break;

        case ROM_MICROSOL:
            success &= romMapperMicrosolCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_ARC:
            success &= romMapperArcCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_NATIONALFDC:
            success &= romMapperNationalFdcCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_PHILIPSFDC:
            success &= romMapperPhilipsFdcCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_SVI707FDC:
            success &= romMapperSvi707FdcCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_SVI738FDC:
            success &= romMapperSvi738FdcCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_SVI328CART:
            success &= romMapperNormalCreate(romName, buf, size, 1, 0, 0);
            break;

        case ROM_COLECO:
            success &= romMapperNormalCreate(romName, buf, size, 0, 0, 4);
            break;

        case ROM_CVMEGACART:
            success &= romMapperCvMegaCartCreate(romName, buf, size, 0, 0, 4);
            break;
            
        case ROM_ACTIVISIONPCB:
        case ROM_ACTIVISIONPCB_2K:
        case ROM_ACTIVISIONPCB_16K:
        case ROM_ACTIVISIONPCB_256K:
            success &= romMapperActivisionPcbCreate(romName, romType, buf, size, 0, 0, 4);
            break;

        case ROM_SG1000:
        case ROM_SC3000:
            success &= romMapperSg1000Create(romName, buf, size, slot, sslot, 0);
            break;

        case ROM_SG1000CASTLE:
            success &= romMapperSg1000CastleCreate(romName, buf, size, slot, sslot, 0);
            break;

        case ROM_SG1000_RAMEXPANDER_A:
            success &= romMapperSg1000RamExpanderCreate(romName, buf, size, slot, sslot, 0, ROM_SG1000_RAMEXPANDER_A);
            break;

        case ROM_SG1000_RAMEXPANDER_B:
            success &= romMapperSg1000RamExpanderCreate(romName, buf, size, slot, sslot, 0, ROM_SG1000_RAMEXPANDER_B);
            break;

        case ROM_SEGABASIC:
            success &= romMapperSegaBasicCreate(romName, buf, size, slot, sslot, 0);
            break;

        case ROM_KANJI:
            success &= romMapperKanjiCreate(buf, size, slot, sslot);
            break;

        case ROM_KANJI12:
            success &= romMapperKanji12Create(buf, size);
            break;
            
        case ROM_FMPAC:
            success &= romMapperFMPACCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_Y8960:
            success &= romMapperY8960CartCreate(romName, buf, size, slot, sslot);
            break;

        case ROM_SUNRISEIDE:
            success &= romMapperSunriseIdeCreate(cartNo, romName, buf, size, slot, sslot, 0);
            break;

        case ROM_BEERIDE:
            success &= romMapperBeerIdeCreate(cartNo, romName, buf, size, slot, sslot, 2);
            break;

        case SRAM_MEGASCSI:
            success &= sramMapperMegaSCSICreate(romName, buf, size, slot, sslot, 2, cartNo, cartZip ? 0x81 : 1);
            break;

        case SRAM_WAVESCSI:
            success &= sramMapperEseSCCCreate(romName, buf, size, slot, sslot, 2, cartNo, cartZip ? 0x81 : 1);
            break;

        case ROM_GOUDASCSI:
            if (!romMapperGoudaSCSICreate(cartNo, romName, buf, size, slot, sslot, 2)) {
                if (strcmp(cart, "Gouda SCSI") == 0) {
                    romRejectShared(ROM_GOUDASCSI, "novaxis.rom");
                }
                success = 0;
            }
            break;

        case SRAM_ESERAM:
            success &= sramMapperMegaSCSICreate(romName, buf, size, slot, sslot, 2, 0, cartZip ? 0x80 : 0);
            break;

        case SRAM_ESESCC:
            success &= sramMapperEseSCCCreate(romName, buf, size, slot, sslot, 2, 0, cartZip ? 0x80 : 0);
            break;

        case ROM_SONYHBIV1:
            success &= romMapperSonyHbiV1Create(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_PLAYBALL:
            success &= romMapperPlayBallCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_DOOLY:
            success &= romMapperDoolyCreate(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_SVI727COL80:
            success &= romMapperSvi727Col80Create(romName, buf, size, slot, sslot, 2);
            break;

        case ROM_MICROSOL80:
            {
                // Try to load character rom before creating the rom mapper
                char charName[512];
                int charSize = 0;
                UInt8* charData;
                int i;

                strcpy(charName, cart);
                for (i = (int)strlen(charName); i > 0 && charName[i] != '.'; i--);
                charName[i] = 0;
                strcat(charName, "_char.rom");
                    
                charData = romLoad(charName, NULL, &charSize);
                if (charData == NULL) {
                    boardReportDeviceFile(ROM_MICROSOL80, charName, DEVICE_FILE_MISSING);
                }
                success &= romMapperMicrosolVmx80Create(romName, buf, size, slot, sslot, 2, charData, charSize);
                if (charData != NULL) {
                    free(charData);
                }
            }
            break;

        default:
            success = 0;
            break;
        }

        free(buf);
    }

    mixerSetCreateSlot(boardGetMixer(), -1, -1);
    return success;
}

