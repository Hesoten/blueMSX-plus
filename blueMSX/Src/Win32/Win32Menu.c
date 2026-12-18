/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Win32/Win32Menu.c,v $
**
** $Revision: 1.89 $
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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Win32Menu.h"
#include "Win32TextUtf8.h"
#include "Win32ToolLoader.h"
#include "FileHistory.h"
#include "LaunchFile.h"
#include "RomTypeList.h"
#include "Resource.h"
#include "Language.h"
#include "Board.h"
#include "ArchMenu.h"
#include "Actions.h"
#include "Casette.h"
#include "Disk.h"
#include "Win32PhysicalDisk.h"
#include "VideoManager.h"
#include "Win32VideoIn.h"
#include "Win32Eth.h"
#include "ArchNotifications.h"
#include "ArchMenu.h"
#include "ArchInput.h"
#include "JoystickPort.h"
#include "GameReader.h"
#include "ArchDialog.h"
#include "Emulator.h"
#include "AppConfig.h"
#include "ControlClient.h"
#include "ControlSocket.h"
#include "ControlInstance.h"
#include "Win32ActivityPanel.h"

/* showLoadMemoryDlg is the IDD_LOAD_MEMORY entry point, defined
   alongside the rest of the Win32 dialog handlers in Win32.c.
   No header carries it; declare locally so the call site doesn't
   implicit-declare it as int-returning by coincidence. */
extern int showLoadMemoryDlg(HWND hwnd);
#include "IsFileExtension.h"
#include "ziphelper.h"
#include "ImGui/DetailedMixer/DetailedMixer.h"
#include "ImGui/VdpViewer/VdpViewer.h"
#include "ImGui/AudioViewer/AudioViewer.h"
#include "ImGui/ControlDeck/ControlDeck.h"



#define ID_VIDEO_CONNECTORS             30250
#define ID_CTRLPORT1_BASE               30300
#define ID_CTRLPORT2_BASE               30350
#define ID_TOOLPLUGINS                  30400
#define ID_VIDEOIN_CONNECTORS           30450
#define ID_ETH_INTERFACE                30500
/* Above ID_ETH_INTERFACE + 16, the adapter ids. */
#define ID_ETH_ACCEPT_OTHERS            30540

#define ID_FILE                         40011
#define ID_FILE_LOAD                    40012
#define ID_FILE_SAVE                    40013
#define ID_FILE_QLOAD                   40014
#define ID_FILE_QSAVE                   40015
#define ID_FILE_LOGWAV                  40016
#define ID_FILE_PTRSCR                  40017
#define ID_FILE_EXIT                    40018
#define ID_FILE_PRINTER_FORMFEED        40019
#define ID_FILE_VIDEOCAPLOAD            40020
#define ID_FILE_VIDEOCAPPLAY            40021
#define ID_FILE_VIDEOCAPREC             40022
#define ID_FILE_VIDEOCAPSTOP            40023
#define ID_FILE_VIDEOCAPSAVE            40024
#define ID_FILE_RECORD_VIDEO_START      40080
#define ID_FILE_RECORD_VIDEO_STOP       40081

#define ID_RUN_RUN                      40025
#define ID_RUN_PAUSE                    40026
#define ID_RUN_STOP                     40027
#define ID_RUN_RESET                    40028
#define ID_RUN_SOFTRESET                40029
#define ID_RUN_CLEANRESET               40030

#define ID_VIDEO_AUTODETECT             40031
#define ID_SIZE_X1                      40032
#define ID_SIZE_X2                      40033
#define ID_SIZE_X3                      40034
#define ID_SIZE_X4                      40035
#define ID_SIZE_X5                      40053
#define ID_SIZE_X6                      40054
#define ID_SIZE_X7                      40055
#define ID_SIZE_X8                      40056
#define ID_SIZE_FULLSCREEN              40068
#define ID_SIZE_MINIMIZED               40069

#define ID_OPTIONS_EMULATION            40041
#define ID_OPTIONS_AUDIO                40042
#define ID_OPTIONS_VIDEO                40043
#define ID_OPTIONS_EFFECTS              40044
#define ID_OPTIONS_SETTINGS             40045
#define ID_OPTIONS_LANGUAGE             40046
#define ID_OPTIONS_APEARANCE            40047
#define ID_OPTIONS_PORTS                40048
#define ID_OPTIONS_DISK                 40049
#define ID_OPTIONS_MIDI                 40050
#define ID_OPTIONS_CAPTURE              40057

#define ID_HELP_HELP                    40051
#define ID_HELP_ABOUT                   40052

#define ID_TOOLS_MACHINEEDITOR          40064
#define ID_TOOLS_SHORTCUTSEDITOR        40065
#define ID_TOOLS_KEYBOARDEDITOR         40066
#define ID_TOOLS_MIXER                  40061
#define ID_TOOLS_MIXER_DETAILED         40062
#define ID_TOOLS_CONTROL_DECK           40070
#define ID_TOOLS_AUDIO_VIEWER           40071
#define ID_TOOLS_VDP_VIEWER             40063
#define ID_TOOLS_LOADMEMORY             40067
/* Clear of 4006x (window sizes) and 41600-43099 (hard disk entries, multiplied
** out by ID_HARDDISK_OFFSET); the next block above is 50000. */
#define ID_TOOLS_AGENT_OFF              43200
#define ID_TOOLS_AGENT_READONLY         43201
#define ID_TOOLS_AGENT_FULL             43202
#define ID_TOOLS_AGENT_ACTIVITY         43203

#define ID_NOWIND_ENABLEDOS2            40100
#define ID_NOWIND_ENABLEPHANTOMDRIVES   40101
#define ID_NOWIND_ENABLEOTHERDISKROMS   40102

#define ID_FILE_CART_OFFSET               150

#define ID_FILE_CART_INSERT             41000
#define ID_FILE_CART_REMOVE             41001
#define ID_FILE_CART_AUTORESET          41002
#define ID_FILE_CART_HISTORY            41003

#define ID_FILE_CART_FMPAC              41070
#define ID_FILE_CART_PAC                41071
#define ID_FILE_CART_MEGARAM128         41072
#define ID_FILE_CART_MEGARAM256         41073
#define ID_FILE_CART_MEGARAM512         41074
#define ID_FILE_CART_MEGARAM768         41075
#define ID_FILE_CART_MEGARAM2M          41076
#define ID_FILE_CART_SNATCHER           41077
#define ID_FILE_CART_SDSNATCHER         41078
#define ID_FILE_CART_SCCMIRRORED        41079
#define ID_FILE_CART_SCCEXPANDED        41080
#define ID_FILE_CART_SCC                41081
#define ID_FILE_CART_SCCPLUS            41082
#define ID_FILE_CART_EXTRAM512KB        41083
#define ID_FILE_CART_EXTRAM1MB          41084
#define ID_FILE_CART_EXTRAM2MB          41085
#define ID_FILE_CART_EXTRAM4MB          41086
#define ID_FILE_CART_SONYHBI55          41087
#define ID_FILE_CART_GAMEREADER         41088
#define ID_FILE_CART_SUNRISEIDE         41089
#define ID_FILE_CART_BEERIDE            41090
#define ID_FILE_CART_GIDE               41091
#define ID_FILE_CART_MEGASCSI128        41092
#define ID_FILE_CART_MEGASCSI256        41093
#define ID_FILE_CART_MEGASCSI512        41094
#define ID_FILE_CART_MEGASCSI1MB        41095
#define ID_FILE_CART_ESERAM128          41096
#define ID_FILE_CART_ESERAM256          41097
#define ID_FILE_CART_ESERAM512          41098
#define ID_FILE_CART_ESERAM1MB          41099
#define ID_FILE_CART_WAVESCSI128        41100
#define ID_FILE_CART_WAVESCSI256        41101
#define ID_FILE_CART_WAVESCSI512        41102
#define ID_FILE_CART_WAVESCSI1MB        41103
#define ID_FILE_CART_ESESCC128          41104
#define ID_FILE_CART_ESESCC256          41105
#define ID_FILE_CART_ESESCC512          41106
#define ID_FILE_CART_GOUDASCSI          41107
#define ID_FILE_CART_MEGAFLASHROMSCC    41108
#define ID_FILE_CART_MEGAFLSHSCCPLUS    41109
#define ID_FILE_CART_MEGAFLSHSCCPLUS_SD 41118
#define ID_FILE_CART_ASCII16X           41119
#define ID_FILE_CART_YAMANOOTO          41120
#define ID_FILE_CART_FLASHROMSCC        41121
#define ID_FILE_CART_ROOKIEDRIVE        41122
#define ID_FILE_CART_GFX9000            41123
#define ID_FILE_CART_VIDEO9000          41124
#define ID_FILE_CART_V9968CART          41125
#define ID_FILE_CART_MAKOTO             41126
#define ID_FILE_CART_Y8960              41127
#define ID_FILE_CART_MOONSOUND          41128
#define ID_FILE_CART_MSXAUDIO           41129
#define ID_FILE_CART_SMXWIFI            41130
#define ID_FILE_CART_SFG01              41131
#define ID_FILE_CART_SFG05              41132
#define ID_FILE_CART_JOYREXPSG          41110
#define ID_FILE_CART_EXTRAM16KB         41111
#define ID_FILE_CART_EXTRAM32KB         41112
#define ID_FILE_CART_EXTRAM48KB         41113
#define ID_FILE_CART_EXTRAM64KB         41114
#define ID_FILE_CART_NOWINDDOS1         41115
#define ID_FILE_CART_NOWINDDOS2         41116
#define ID_FILE_CART_NMS1210            41117

#define ID_FILE_DISK_OFFSET               100

#define ID_FILE_DISK_INSERT             41300
#define ID_FILE_DISK_INSERTDIR          41301
#define ID_FILE_DISK_REMOVE             41302
#define ID_FILE_DISK_AUTOSTART          41303
#define ID_FILE_DISK_INSERTNEW          41304
#define ID_FILE_DISK_HISTORY            41305

/* Inner-zip dispatch IDs for multi-disk .zip history submenus.
   ID = BASE + drive*DRIVE_STRIDE + hist_idx*MAX_INNER + inner_idx. */
#define ID_FILE_DISK_HISTORYINNER         50000
#define ID_FILE_DISK_HISTORYINNER_DRIVE   1000
#define MAX_INNER_DSK_PER_ZIP             16

#define ID_FILE_TAPE_INSERT             41500
#define ID_FILE_TAPE_REMOVE             41501
#define ID_FILE_TAPE_REWIND             41502
#define ID_FILE_TAPE_POSITION           41503
#define ID_FILE_TAPE_SAVE               41504
#define ID_FILE_TAPE_READONLY           41505
#define ID_FILE_TAPE_AUTOREWNIND        41506
#define ID_FILE_TAPE_HISTORY            41507
/* 41508 to 41536 belong to ID_FILE_TAPE_HISTORY + i, one per MAX_HISTORY entry */
#define ID_FILE_TAPE_INSERTNEW          41537
#define ID_FILE_TAPE_SAVEMONITOR        41538

#define ID_HARDDISK_REMOVEALL           41599

#define ID_HARDDISK_OFFSET                 50
#define ID_HARDDISK_COUNT                  30

#define ID_HARDDISK_INSERT              41600
#define ID_HARDDISK_INSERTNEW           41601
#define ID_HARDDISK_INSERTCDROM         41602
#define ID_HARDDISK_INSERTDIR           41603
#define ID_HARDDISK_REMOVE              41604
#define ID_HARDDISK_HISTORY             41605
#define ID_NOWINDHD_INSERT              41606
#define ID_NOWINDDD_INSERT              41607
#define ID_HARDDISK_INSERTPHYSICAL      41608




#ifndef MIM_BACKGROUND
#define MIM_BACKGROUND              0x00000002
#endif

typedef struct {
    int focused;
    unsigned int x;
    unsigned int y;
    unsigned int w;
    unsigned int h;
    char* text;
    void (*action)(int, int);
} MenuInfo;


static HWND     menuHwnd       = NULL;
static HWND     parentHwnd     = NULL;
static HBRUSH   menuBrush      = NULL;
static COLORREF menuText       = 0;
static HBRUSH   menuFocusBrush = NULL;
static HFONT    g_menuFont     = NULL;
static int      menuItemCount  = 0;
static int      menuX          = 0;
static int      menuY          = 0;
static int      menuDown       = -1;
static int      menuPending    = -1; /* button whose menu opens once the open one closes */
static MenuInfo menuInfo[10];

static HMENU hMenuReset = NULL;
static HMENU hMenuCartSpecialA = NULL;
static HMENU hMenuCartSpecialB = NULL;
static HMENU hMenuVideoConnect = NULL;
static HMENU hMenuVideoIn = NULL;
static HMENU hMenuEthInterface = NULL;
static HMENU hMenuCartA = NULL;
static HMENU hMenuCartB = NULL;
static HMENU hMenuHarddisk = NULL;
static HMENU hMenuRun = NULL;
static HMENU hMenuDiskA = NULL;
static HMENU hMenuDiskB = NULL;
static HMENU hMenuCasette = NULL;
static HMENU hMenuPrinter = NULL;
static HMENU hMenuJoyPort1 = NULL;
static HMENU hMenuJoyPort2 = NULL;
static HMENU hMenuZoom = NULL;
static HMENU hMenuOptions = NULL;
static HMENU hMenuHelp = NULL;
static HMENU hMenuFile = NULL;
static HMENU hMenuTools = NULL;


static HMENU menuCreateOptions(Properties* pProperties, Shortcuts* shortcuts, int isStopped);
static HMENU menuCreateHelp(Properties* pProperties, Shortcuts* shortcuts);
static HMENU menuCreateFile(Properties* pProperties, Shortcuts* shortcuts, int isRunning, int isStopped, int logSound, int logVideo, int tempStateExits, int enableSpecial);
static HMENU menuCreateTools(Properties* pProperties, Shortcuts* shortcuts);



static const char* getCleanFileName(const char* fileName)
{
    if (strcmp(fileName, CARTNAME_SNATCHER) == 0)       return langRomTypeSnatcher();
    if (strcmp(fileName, CARTNAME_SDSNATCHER) == 0)     return langRomTypeSdSnatcher();
    if (strcmp(fileName, CARTNAME_SCCMIRRORED) == 0)    return langRomTypeSccMirrored();
    if (strcmp(fileName, CARTNAME_SCCEXPANDED) == 0)    return langRomTypeSccExtended();
    if (strcmp(fileName, CARTNAME_SCC) == 0)            return langMenuCartSCC();
    if (strcmp(fileName, CARTNAME_SCCPLUS) == 0)        return langMenuCartSCCPlus();
    if (strcmp(fileName, CARTNAME_JOYREXPSG) == 0)      return langMenuCartJoyrexPsg();
    if (strcmp(fileName, CARTNAME_MAKOTO) == 0)         return "Makoto";
    if (strcmp(fileName, CARTNAME_MOONSOUND) == 0)      return romTypeToString(ROM_MOONSOUND);
    if (strcmp(fileName, CARTNAME_MSXAUDIO) == 0)       return romTypeToString(ROM_MSXAUDIO);
    if (strcmp(fileName, CARTNAME_SFG01) == 0)          return romTypeToString(ROM_YAMAHASFG01);
    if (strcmp(fileName, CARTNAME_SFG05) == 0)          return romTypeToString(ROM_YAMAHASFG05);
    if (strcmp(fileName, CARTNAME_FMPAC) == 0)          return langMenuCartFMPac();
    if (strcmp(fileName, CARTNAME_PAC) == 0)            return langMenuCartPac();
    if (strcmp(fileName, CARTNAME_SONYHBI55) == 0)      return langMenuCartHBI55();
    if (strcmp(fileName, CARTNAME_EXTRAM16KB) == 0)     return langRomTypeExtRam16();
    if (strcmp(fileName, CARTNAME_EXTRAM32KB) == 0)     return langRomTypeExtRam32();
    if (strcmp(fileName, CARTNAME_EXTRAM48KB) == 0)     return langRomTypeExtRam48();
    if (strcmp(fileName, CARTNAME_EXTRAM64KB) == 0)     return langRomTypeExtRam64();
    if (strcmp(fileName, CARTNAME_EXTRAM512KB) == 0)    return langRomTypeExtRam512();
    if (strcmp(fileName, CARTNAME_EXTRAM1MB) == 0)      return langRomTypeExtRam1mb();
    if (strcmp(fileName, CARTNAME_EXTRAM2MB) == 0)      return langRomTypeExtRam2mb();
    if (strcmp(fileName, CARTNAME_EXTRAM4MB) == 0)      return langRomTypeExtRam4mb();
    if (strcmp(fileName, CARTNAME_MEGARAM128) == 0)     return langRomTypeMegaRam128();
    if (strcmp(fileName, CARTNAME_MEGARAM256) == 0)     return langRomTypeMegaRam256();
    if (strcmp(fileName, CARTNAME_MEGARAM512) == 0)     return langRomTypeMegaRam512();
    if (strcmp(fileName, CARTNAME_MEGARAM768) == 0)     return langRomTypeMegaRam768();
    if (strcmp(fileName, CARTNAME_MEGARAM2M) == 0)      return langRomTypeMegaRam2mb();
    if (strcmp(fileName, CARTNAME_GAMEREADER) == 0)     return langRomTypeGameReader();
    if (strcmp(fileName, CARTNAME_SUNRISEIDE) == 0)     return langRomTypeSunriseIde();
    if (strcmp(fileName, CARTNAME_BEERIDE) == 0)        return langRomTypeBeerIde();
    if (strcmp(fileName, CARTNAME_GIDE) == 0)           return langRomTypeGide();
    if (strcmp(fileName, CARTNAME_NMS1210) == 0)        return "Philips NMS 1210";
    if (strcmp(fileName, CARTNAME_MEGASCSI128) == 0)    return langRomTypeMegaSCSI128();
    if (strcmp(fileName, CARTNAME_MEGASCSI256) == 0)    return langRomTypeMegaSCSI256();
    if (strcmp(fileName, CARTNAME_MEGASCSI512) == 0)    return langRomTypeMegaSCSI512();
    if (strcmp(fileName, CARTNAME_MEGASCSI1MB) == 0)    return langRomTypeMegaSCSI1mb();
    if (strcmp(fileName, CARTNAME_NOWINDDOS1) == 0)     return "Nowind USB MSXDOS1";
    if (strcmp(fileName, CARTNAME_NOWINDDOS2) == 0)     return "Nowind USB MSXDOS2";
    if (strcmp(fileName, CARTNAME_ESERAM128) == 0)      return langRomTypeEseRam128();
    if (strcmp(fileName, CARTNAME_MEGAFLSHSCC) == 0)    return langRomTypeMegaFlashRomScc();
    if (strcmp(fileName, CARTNAME_MEGAFLSHSCCPLUS) == 0)return "MegaFlashROM SCC+";
    if (strcmp(fileName, CARTNAME_ASCII16X) == 0)       return "ASCII16-X";
    if (strcmp(fileName, CARTNAME_YAMANOOTO) == 0)      return "Yamanooto";
    if (strcmp(fileName, CARTNAME_FLASHROMSCC) == 0)    return "Flash-ROM SCC";
    if (strcmp(fileName, CARTNAME_ROOKIEDRIVE) == 0)    return "Rookie Drive NX";
    if (strcmp(fileName, CARTNAME_SMXWIFI) == 0)        return romTypeToString(ROM_SMXWIFI);
    if (strcmp(fileName, CARTNAME_GFX9000) == 0)        return "GFX9000";
    if (strcmp(fileName, CARTNAME_VIDEO9000) == 0)      return "Video9000";
    if (strcmp(fileName, CARTNAME_V9968CART) == 0)      return langRomTypeV9968Cart();
    if (strcmp(fileName, CARTNAME_Y8960) == 0)          return langRomTypeY8960Cart();
    if (strcmp(fileName, CARTNAME_ESERAM256) == 0)      return langRomTypeEseRam256();
    if (strcmp(fileName, CARTNAME_ESERAM512) == 0)      return langRomTypeEseRam512();
    if (strcmp(fileName, CARTNAME_ESERAM1MB) == 0)      return langRomTypeEseRam1mb();
    if (strcmp(fileName, CARTNAME_WAVESCSI128) == 0)    return langRomTypeWaveSCSI128();
    if (strcmp(fileName, CARTNAME_WAVESCSI256) == 0)    return langRomTypeWaveSCSI256();
    if (strcmp(fileName, CARTNAME_WAVESCSI512) == 0)    return langRomTypeWaveSCSI512();
    if (strcmp(fileName, CARTNAME_WAVESCSI1MB) == 0)    return langRomTypeWaveSCSI1mb();
    if (strcmp(fileName, CARTNAME_ESESCC128) == 0)      return langRomTypeEseSCC128();
    if (strcmp(fileName, CARTNAME_ESESCC256) == 0)      return langRomTypeEseSCC256();
    if (strcmp(fileName, CARTNAME_ESESCC512) == 0)      return langRomTypeEseSCC512();
    if (strcmp(fileName, CARTNAME_GOUDASCSI) == 0)      return langRomTypeGoudaSCSI();

    if (diskIsHostMediumName(fileName))                 return fileName + strlen(DISK_HOSTMEDIUM_PREFIX);

    return stripPath(fileName);
}


static void showPopupMenu(HMENU hMenu, int x, int y)
{
    HWND hwnd = GetForegroundWindow();
    int flags = 0;
    if (x == -1 && y == -1) {
        RECT r;
        if (GetParent(hwnd) == parentHwnd) {
            hwnd = parentHwnd;
        }
        GetWindowRect(hwnd, &r);
        x = (r.left + r.right) / 2;
        y =  (r.top + r.bottom) / 2;
        flags = TPM_CENTERALIGN;
    }
    else {
        POINT pt = {x, y};
        ClientToScreen(hwnd, &pt);
        x = pt.x;
        y = pt.y;
    }

    enterDialogShow();
    TrackPopupMenu(hMenu, 0, x, y, flags, hwnd, NULL);
    exitDialogShow();
}

static void setMenuColor(HMENU hMenu) 
{
    MENUINFO mi;

    mi.cbSize = sizeof(mi);
    mi.fMask = MIM_BACKGROUND;
    mi.hbrBack = menuBrush;
//    SetMenuInfo(hMenu, &mi);
}

/* Cached 32bpp ARGB red-dot bitmap used as the "recording" indicator in
** the menu item bitmap area (MENUITEMINFO.hbmpItem) -- visually replacing
** the previous MFS_CHECKED tickmark. Created on first use, never freed
** (process-lifetime). Sized from SM_CXMENUCHECK so it scales with DPI. */
static HBITMAP g_hbmpRecDot = NULL;

static HBITMAP getRecDotBitmap(void)
{
    if (g_hbmpRecDot) return g_hbmpRecDot;

    int size = GetSystemMetrics(SM_CXMENUCHECK);
    if (size <= 0) size = 16;

    BITMAPINFO bmi;
    memset(&bmi, 0, sizeof(bmi));
    bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth       = size;
    bmi.bmiHeader.biHeight      = -size;   /* top-down */
    bmi.bmiHeader.biPlanes      = 1;
    bmi.bmiHeader.biBitCount    = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void* pixels = NULL;
    g_hbmpRecDot = CreateDIBSection(NULL, &bmi, DIB_RGB_COLORS, &pixels, NULL, 0);
    if (!g_hbmpRecDot || !pixels) return NULL;

    /* Filled red disc ~30% radius, nudged +4 px right and +1 px down for
    ** visual centering against the menu-text baseline (32bpp ARGB). */
    int cx = size / 2 + 4;
    int cy = size / 2 + 1;
    int r  = (size * 3) / 10;     /* radius ~= 30% of width */
    if (r < 2) r = 2;
    int r2 = r * r;
    DWORD* p = (DWORD*)pixels;
    int x, y;
    for (y = 0; y < size; ++y) {
        for (x = 0; x < size; ++x) {
            int dx = x - cx;
            int dy = y - cy;
            if (dx * dx + dy * dy <= r2) {
                p[y * size + x] = 0xFFCC0000u;   /* opaque deep red */
            } else {
                p[y * size + x] = 0x00000000u;   /* fully transparent */
            }
        }
    }

    return g_hbmpRecDot;
}

/* Mark the given menu item with the red-dot indicator in the bitmap area
** to the left of the text (same place a tickmark would render). */
static void setMenuRecDot(HMENU hMenu, UINT id)
{
    HBITMAP hbm = getRecDotBitmap();
    if (!hbm) return;
    MENUITEMINFOW mii;
    memset(&mii, 0, sizeof(mii));
    mii.cbSize   = sizeof(mii);
    mii.fMask    = MIIM_BITMAP;
    mii.hbmpItem = hbm;
    SetMenuItemInfoW(hMenu, id, FALSE, &mii);
}

static HMENU menuCreateReset(Properties* pProperties, Shortcuts* shortcuts) {
    char langBuffer[560];
    HMENU hMenu = CreatePopupMenu();
    
    setMenuColor(hMenu);

    sprintf(langBuffer, "%s        \t%hs", langMenuRunHardReset(), shortcutsSetToString(&shortcuts->resetHard));
    AppendMenuU(hMenu, MF_STRING, ID_RUN_RESET, langBuffer);
//    ModifyMenuU(hMenu, 0, MF_BYPOSITION | MF_OWNERDRAW, 0, NULL);
    sprintf(langBuffer, "%s        \t%hs", langMenuRunSoftReset(), shortcutsSetToString(&shortcuts->resetSoft));
    AppendMenuU(hMenu, MF_STRING, ID_RUN_SOFTRESET, langBuffer);
    sprintf(langBuffer, "%s        \t%hs", langMenuRunCleanReset(), shortcutsSetToString(&shortcuts->resetClean));
    AppendMenuU(hMenu, MF_STRING, ID_RUN_CLEANRESET, langBuffer);

    return hMenu;
}

static HMENU menuCreateEthInterface(Properties* pProperties, int isStopped) 
{
    char langBuffer[560];
    HMENU hMenu = CreatePopupMenu();

    int count = ethIfGetCount();
    int i;

    setMenuColor(hMenu);

    for (i = 0; i < count; i++) {
        sprintf(langBuffer, "%s        ", ethIfGetName(i));
        AppendMenuU(hMenu, MF_STRING | (isStopped ? 0 : MF_GRAYED) | (ethIfIsActive(i) ? MFS_CHECKED : 0), ID_ETH_INTERFACE + i, langBuffer);
    }
    if (count > 0) {
        AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    }
    AppendMenuU(hMenu, MF_STRING | (pProperties->ports.Eth.acceptOtherDevices ? MFS_CHECKED : 0),
                ID_ETH_ACCEPT_OTHERS, langMenuEthAcceptOthers());
    
    return hMenu;
}

static HMENU menuCreateVideoIn(Properties* pProperties, Shortcuts* shortcuts) 
{
    char langBuffer[560];
    HMENU hMenu = CreatePopupMenu();

    int count = videoInGetCount();
    int i;

    setMenuColor(hMenu);

    for (i = 0; i < count; i++) {
        sprintf(langBuffer, "%s        ", videoInGetName(i));
        AppendMenuU(hMenu, MF_STRING | (videoInIsActive(i) ? MFS_CHECKED : 0), ID_VIDEOIN_CONNECTORS + i, langBuffer);
    }
    
    return hMenu;
}

static HMENU menuCreateVideoConnect(Properties* pProperties, Shortcuts* shortcuts) 
{
    char langBuffer[560];
    HMENU hMenu = CreatePopupMenu();

    int count = videoManagerGetCount();
    int i;

    setMenuColor(hMenu);

    if (count == 0) {
        sprintf(langBuffer, "%s", langMenuVideoSourceDefault());
        AppendMenuU(hMenu, MF_STRING | MF_GRAYED, ID_VIDEO_CONNECTORS + 0, langBuffer);
    }

    for (i = 0; i < count; i++) {
        sprintf(langBuffer, "%s        ", videoManagerGetName(i));
        AppendMenuU(hMenu, MF_STRING | (videoManagerIsActive(i) ? MFS_CHECKED : 0), ID_VIDEO_CONNECTORS + i, langBuffer);
    }
    
    AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    
    sprintf(langBuffer, "%s", langMenuVideoChipAutodetect());
    AppendMenuU(hMenu, MF_STRING | (count > 1 ? (pProperties->video.detectActiveMonitor ? MFS_CHECKED : 0) : MF_GRAYED), ID_VIDEO_AUTODETECT, langBuffer);

    return hMenu;
}

static HMENU menuCreateCartSpecial(int cartNo, Properties* pProperties, Shortcuts* shortcuts) 
{
    int idOffset = cartNo * ID_FILE_CART_OFFSET;

    HMENU hMenu = CreatePopupMenu();
    HMENU hMenuExtRam = CreatePopupMenu();
    HMENU hMenuMegaRam = CreatePopupMenu();
    HMENU hMenuMegaSCSI = CreatePopupMenu();
    HMENU hMenuEseRam = CreatePopupMenu();
    HMENU hMenuFlashRom = CreatePopupMenu();
    HMENU hMenuFlashCart = CreatePopupMenu();
    HMENU hMenuWaveSCSI = CreatePopupMenu();
    HMENU hMenuEseSCC = CreatePopupMenu();
    HMENU hMenuNowind = CreatePopupMenu();

    HMENU hMenuIde = CreatePopupMenu();
    HMENU hMenuScsi = CreatePopupMenu();
    HMENU hMenuSound = CreatePopupMenu();
    HMENU hMenuVdp = CreatePopupMenu();

    setMenuColor(hMenu);
    setMenuColor(hMenuExtRam);
    setMenuColor(hMenuMegaRam);
    setMenuColor(hMenuMegaSCSI);
    setMenuColor(hMenuEseRam);
    setMenuColor(hMenuFlashRom);
    setMenuColor(hMenuFlashCart);
    setMenuColor(hMenuWaveSCSI);
    setMenuColor(hMenuNowind);
    setMenuColor(hMenuEseSCC);
    setMenuColor(hMenuIde);
    setMenuColor(hMenuScsi);
    setMenuColor(hMenuSound);
    setMenuColor(hMenuVdp);

    AppendMenuU(hMenuExtRam, MF_STRING, idOffset + ID_FILE_CART_EXTRAM16KB, "16 kB");
    AppendMenuU(hMenuExtRam, MF_STRING, idOffset + ID_FILE_CART_EXTRAM32KB, "32 kB");
    AppendMenuU(hMenuExtRam, MF_STRING, idOffset + ID_FILE_CART_EXTRAM48KB, "48 kB");
    AppendMenuU(hMenuExtRam, MF_STRING, idOffset + ID_FILE_CART_EXTRAM64KB, "64 kB");
    AppendMenuU(hMenuExtRam, MF_STRING, idOffset + ID_FILE_CART_EXTRAM512KB, "512 kB");
    AppendMenuU(hMenuExtRam, MF_STRING, idOffset + ID_FILE_CART_EXTRAM1MB, "1 MB");
    AppendMenuU(hMenuExtRam, MF_STRING, idOffset + ID_FILE_CART_EXTRAM2MB, "2 MB");
    AppendMenuU(hMenuExtRam, MF_STRING, idOffset + ID_FILE_CART_EXTRAM4MB, "4 MB");

    AppendMenuU(hMenuMegaRam, MF_STRING, idOffset + ID_FILE_CART_MEGARAM128, "128 kB");
    AppendMenuU(hMenuMegaRam, MF_STRING, idOffset + ID_FILE_CART_MEGARAM256, "256 kB");
    AppendMenuU(hMenuMegaRam, MF_STRING, idOffset + ID_FILE_CART_MEGARAM512, "512 kB");
    AppendMenuU(hMenuMegaRam, MF_STRING, idOffset + ID_FILE_CART_MEGARAM768, "768 kB");
    AppendMenuU(hMenuMegaRam, MF_STRING, idOffset + ID_FILE_CART_MEGARAM2M, "2 MB");

    AppendMenuU(hMenuMegaSCSI, MF_STRING, idOffset + ID_FILE_CART_MEGASCSI128, "128 kB");
    AppendMenuU(hMenuMegaSCSI, MF_STRING, idOffset + ID_FILE_CART_MEGASCSI256, "256 kB");
    AppendMenuU(hMenuMegaSCSI, MF_STRING, idOffset + ID_FILE_CART_MEGASCSI512, "512 kB");
    AppendMenuU(hMenuMegaSCSI, MF_STRING, idOffset + ID_FILE_CART_MEGASCSI1MB, "1 MB");

    AppendMenuU(hMenuEseRam, MF_STRING, idOffset + ID_FILE_CART_ESERAM128, "128 kB");
    AppendMenuU(hMenuEseRam, MF_STRING, idOffset + ID_FILE_CART_ESERAM256, "256 kB");
    AppendMenuU(hMenuEseRam, MF_STRING, idOffset + ID_FILE_CART_ESERAM512, "512 kB");
    AppendMenuU(hMenuEseRam, MF_STRING, idOffset + ID_FILE_CART_ESERAM1MB, "1 MB");

    AppendMenuU(hMenuNowind, MF_STRING, idOffset + ID_FILE_CART_NOWINDDOS1, "MSXDOS1");
    AppendMenuU(hMenuNowind, MF_STRING, idOffset + ID_FILE_CART_NOWINDDOS2, "MSXDOS2");
    
    AppendMenuU(hMenuFlashRom, MF_STRING, idOffset + ID_FILE_CART_MEGAFLASHROMSCC, langRomTypeMegaFlashRomScc());
    AppendMenuU(hMenuFlashRom, MF_STRING, idOffset + ID_FILE_CART_MEGAFLSHSCCPLUS, "MegaFlashROM SCC+");
    AppendMenuU(hMenuFlashRom, MF_STRING, idOffset + ID_FILE_CART_MEGAFLSHSCCPLUS_SD, "MegaFlashROM SCC+ SD");

    AppendMenuU(hMenuFlashCart, MF_STRING, idOffset + ID_FILE_CART_ASCII16X, "ASCII16-X");
    AppendMenuU(hMenuFlashCart, MF_STRING, idOffset + ID_FILE_CART_YAMANOOTO, "Yamanooto");
    AppendMenuU(hMenuFlashCart, MF_STRING, idOffset + ID_FILE_CART_FLASHROMSCC, "Flash-ROM SCC");

    AppendMenuU(hMenuWaveSCSI, MF_STRING, idOffset + ID_FILE_CART_WAVESCSI128, "128 kB");
    AppendMenuU(hMenuWaveSCSI, MF_STRING, idOffset + ID_FILE_CART_WAVESCSI256, "256 kB");
    AppendMenuU(hMenuWaveSCSI, MF_STRING, idOffset + ID_FILE_CART_WAVESCSI512, "512 kB");
    AppendMenuU(hMenuWaveSCSI, MF_STRING, idOffset + ID_FILE_CART_WAVESCSI1MB, "1 MB");

    AppendMenuU(hMenuEseSCC, MF_STRING, idOffset + ID_FILE_CART_ESESCC128, "128 kB");
    AppendMenuU(hMenuEseSCC, MF_STRING, idOffset + ID_FILE_CART_ESESCC256, "256 kB");
    AppendMenuU(hMenuEseSCC, MF_STRING, idOffset + ID_FILE_CART_ESESCC512, "512 kB");

    AppendMenuU(hMenuIde, MF_STRING, idOffset + ID_FILE_CART_SUNRISEIDE, langMenuCartSunriseIde());
    AppendMenuU(hMenuIde, MF_STRING, idOffset + ID_FILE_CART_BEERIDE, langMenuCartBeerIde());
    AppendMenuU(hMenuIde, MF_STRING, idOffset + ID_FILE_CART_GIDE, langMenuCartGIde());

    AppendMenuU(hMenuScsi, MF_POPUP, (UINT_PTR)hMenuMegaSCSI,  langMenuCartMegaSCSI());
    AppendMenuU(hMenuScsi, MF_POPUP, (UINT_PTR)hMenuWaveSCSI,  langMenuCartWaveSCSI());
    AppendMenuU(hMenuScsi, MF_STRING, idOffset + ID_FILE_CART_GOUDASCSI, langMenuCartGoudaSCSI());

    if (gameReaderSupported()) {
        AppendMenuU(hMenu, MF_STRING, idOffset + ID_FILE_CART_GAMEREADER, langMenuCartGameReader());
        AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    }
    AppendMenuU(hMenuSound, MF_STRING, idOffset + ID_FILE_CART_JOYREXPSG, langMenuCartJoyrexPsg());
    AppendMenuU(hMenuSound, MF_STRING, idOffset + ID_FILE_CART_SCC, langMenuCartSCC());
    AppendMenuU(hMenuSound, MF_STRING, idOffset + ID_FILE_CART_SCCPLUS, langMenuCartSCCPlus());
    AppendMenuU(hMenuSound, MF_STRING, idOffset + ID_FILE_CART_FMPAC, langMenuCartFMPac());
    AppendMenuU(hMenuSound, MF_STRING, idOffset + ID_FILE_CART_MSXAUDIO, romTypeToString(ROM_MSXAUDIO));
    AppendMenuU(hMenuSound, MF_STRING, idOffset + ID_FILE_CART_MOONSOUND, romTypeToString(ROM_MOONSOUND));
    AppendMenuU(hMenuSound, MF_STRING, idOffset + ID_FILE_CART_SFG01, romTypeToString(ROM_YAMAHASFG01));
    AppendMenuU(hMenuSound, MF_STRING, idOffset + ID_FILE_CART_SFG05, romTypeToString(ROM_YAMAHASFG05));
    AppendMenuU(hMenuSound, MF_STRING, idOffset + ID_FILE_CART_MAKOTO, "Makoto");
    AppendMenuU(hMenuSound, MF_STRING, idOffset + ID_FILE_CART_Y8960, langRomTypeY8960Cart());

    AppendMenuU(hMenuVdp, MF_STRING, idOffset + ID_FILE_CART_GFX9000, "GFX9000");
    AppendMenuU(hMenuVdp, MF_STRING, idOffset + ID_FILE_CART_VIDEO9000, "Video9000");
    AppendMenuU(hMenuVdp, MF_STRING, idOffset + ID_FILE_CART_V9968CART, langRomTypeV9968Cart());

    AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)hMenuSound, langMenuCartSound());
    AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)hMenuVdp, langMenuCartVdp());
    AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)hMenuIde, langMenuCartIde());
    AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)hMenuScsi, langMenuCartScsi());
    AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)hMenuNowind, "Nowind USB Disk Controller");
    AppendMenuU(hMenu, MF_STRING, idOffset + ID_FILE_CART_ROOKIEDRIVE, "Rookie Drive NX");
    AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuU(hMenu, MF_STRING, idOffset + ID_FILE_CART_PAC, langMenuCartPac());
    AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuU(hMenu, MF_STRING, idOffset + ID_FILE_CART_SONYHBI55, langMenuCartHBI55());
    AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuU(hMenu, MF_STRING, idOffset + ID_FILE_CART_NMS1210, "Philips NMS1210 Serial Interface");
    AppendMenuU(hMenu, MF_STRING, idOffset + ID_FILE_CART_SMXWIFI, romTypeToString(ROM_SMXWIFI));
    AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)hMenuExtRam, langMenuCartExternalRam());
    AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)hMenuMegaRam, langMenuCartMegaRam());
    AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)hMenuEseRam, langMenuCartEseRam());
    AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)hMenuEseSCC, langMenuCartEseSCC());
    AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)hMenuFlashRom, langMenuCartMegaFlashRom());
    AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)hMenuFlashCart, langMenuCartFlashCart());

    return hMenu;
}

static HMENU menuCreateCart(int cartNo, Properties* pProperties, Shortcuts* shortcuts, int enableSpecial)
{
    int idOffset = cartNo * ID_FILE_CART_OFFSET;
    char langBuffer[560];
    HMENU hMenu = CreatePopupMenu();
    int i, firstone;

    setMenuColor(hMenu);
#ifndef NO_FILE_HISTORY
    if (appConfigGetInt("filehistory", 1) != 0) {
        verifyFileHistory(*pProperties->filehistory.cartridge[cartNo],
                        pProperties->filehistory.cartridgeType[cartNo]);
    }
#endif
    sprintf(langBuffer, "%s      \t%hs", langMenuInsert(), shortcutsSetToString(&shortcuts->cartInsert[cartNo]));
    AppendMenuU(hMenu, MF_STRING, idOffset + ID_FILE_CART_INSERT, langBuffer);

    if (enableSpecial) {
        AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)menuCreateCartSpecial(cartNo, pProperties, shortcuts), langMenuCartInsertSpecial());
    }

    AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);

    sprintf(langBuffer, "%s%hs%hs", langMenuEject(), (*pProperties->media.carts[cartNo].fileName ? ": " : ""), getCleanFileName(pProperties->media.carts[cartNo].fileName));
    AppendMenuU(hMenu, MF_STRING | (*pProperties->media.carts[cartNo].fileName ? 0 : MF_GRAYED), idOffset + ID_FILE_CART_REMOVE, langBuffer);

    //AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);

    if (cartNo == 0) {
        AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
        AppendMenuU(hMenu, MF_STRING | (pProperties->cartridge.autoReset ? MFS_CHECKED : 0), idOffset + ID_FILE_CART_AUTORESET, langMenuCartAutoReset());
//        AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    }

#ifndef NO_FILE_HISTORY
    if (appConfigGetInt("filehistory", 1) != 0) {
        if (*pProperties->filehistory.cartridge[cartNo][0] == 0) {
            AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
            AppendMenuU(hMenu, MF_STRING | MF_GRAYED,  0, langMenuNoRecentFiles());
        }

        firstone=0;
        for (i = 0; i < pProperties->filehistory.count && *pProperties->filehistory.cartridge[cartNo][i]; i++) {
            if (pProperties->filehistory.cartridgeType[cartNo][i] != 94 &&
                pProperties->filehistory.cartridgeType[cartNo][i] != 95 &&
                pProperties->filehistory.cartridgeType[cartNo][i] != 76 &&
                pProperties->filehistory.cartridgeType[cartNo][i] != 74 &&
                pProperties->filehistory.cartridgeType[cartNo][i] != 108 &&
                pProperties->filehistory.cartridgeType[cartNo][i] != 112 &&
                pProperties->filehistory.cartridgeType[cartNo][i] != 107 &&
                pProperties->filehistory.cartridgeType[cartNo][i] != 113) {

                if (firstone==0) {
                    firstone++;
                    AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
                    sprintf(langBuffer, "%hs        \tMSX", getCleanFileName(pProperties->filehistory.cartridge[cartNo][i]));
                } else {
                    sprintf(langBuffer, "%hs", getCleanFileName(pProperties->filehistory.cartridge[cartNo][i]));
                }
                AppendMenuU(hMenu, MF_STRING, idOffset + ID_FILE_CART_HISTORY + i, langBuffer);
            }
        }

        firstone=0;
        for (i = 0; i < pProperties->filehistory.count && *pProperties->filehistory.cartridge[cartNo][i]; i++) {
            if (pProperties->filehistory.cartridgeType[cartNo][i] == 94 ||
                pProperties->filehistory.cartridgeType[cartNo][i] == 95 ||
                pProperties->filehistory.cartridgeType[cartNo][i] == 108 ||
                pProperties->filehistory.cartridgeType[cartNo][i] == 112 ||
                pProperties->filehistory.cartridgeType[cartNo][i] == 107) {

                if (firstone==0) {
                    firstone++;
                    AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
                    sprintf(langBuffer, "%hs        \tSega SG-1000[+]", getCleanFileName(pProperties->filehistory.cartridge[cartNo][i]));
                } else {
                    sprintf(langBuffer, "%hs", getCleanFileName(pProperties->filehistory.cartridge[cartNo][i]));
                }
                AppendMenuU(hMenu, MF_STRING, idOffset + ID_FILE_CART_HISTORY + i, langBuffer);
            }
        }

        firstone=0;
        for (i = 0; i < pProperties->filehistory.count && *pProperties->filehistory.cartridge[cartNo][i]; i++) {
            if (pProperties->filehistory.cartridgeType[cartNo][i] == 76 ||
                pProperties->filehistory.cartridgeType[cartNo][i] == 113) {

                if (firstone==0) {
                    firstone++;
                    AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
                    sprintf(langBuffer, "%hs        \tColeco", getCleanFileName(pProperties->filehistory.cartridge[cartNo][i]));
                } else {
                    sprintf(langBuffer, "%hs", getCleanFileName(pProperties->filehistory.cartridge[cartNo][i]));
                }
                AppendMenuU(hMenu, MF_STRING, idOffset + ID_FILE_CART_HISTORY + i, langBuffer);
            }
        }

        firstone=0;
        for (i = 0; i < pProperties->filehistory.count && *pProperties->filehistory.cartridge[cartNo][i]; i++) {
            if (pProperties->filehistory.cartridgeType[cartNo][i] == 74) {

                if (firstone==0) {
                    firstone++;
                    AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
                    sprintf(langBuffer, "%hs        \tSVI-318/328", getCleanFileName(pProperties->filehistory.cartridge[cartNo][i]));
                } else {
                    sprintf(langBuffer, "%hs", getCleanFileName(pProperties->filehistory.cartridge[cartNo][i]));
                }
                AppendMenuU(hMenu, MF_STRING, idOffset + ID_FILE_CART_HISTORY + i, langBuffer);
            }
        }

/*
        for (i = 0; i < pProperties->filehistory.count && *pProperties->filehistory.cartridge[cartNo][i]; i++) {
            char system[40];
            system[0] = 0;
            if (pProperties->filehistory.cartridgeType[cartNo][i] == 94) {
                strcpy(system, "  - Sega SG-1000[+]");
            } else
            if (pProperties->filehistory.cartridgeType[cartNo][i] == 76) {
                strcpy(system, "  - Coleco");
            } else
            if (pProperties->filehistory.cartridgeType[cartNo][i] == 74) {
                strcpy(system, "  - SVI-318/328");
            } else {
                sprintf(system, "  - MSX (RT:%d)", pProperties->filehistory.cartridgeType[cartNo][i]);
            }
            sprintf(langBuffer, "%hs %s", getCleanFileName(pProperties->filehistory.cartridge[cartNo][i]), system);
            AppendMenuU(hMenu, MF_STRING, idOffset + ID_FILE_CART_HISTORY + i, langBuffer);
        } */
    }
#endif
    return hMenu;
}

static HMENU menuCreateVideoCapture(Properties* pProperties, Shortcuts* shortcuts, int logVideo) 
{
    char langBuffer[560];
    HMENU hMenu = CreatePopupMenu();

    setMenuColor(hMenu);

    /* Label-swap by state: IDLE="Record", REC="Stop", PLAY="Append". */
    switch (logVideo) {
    case 0:
    default:
        sprintf(langBuffer, "%s      \t%hs", langMenuVideoRecord(),
                shortcutsSetToString(&shortcuts->videoCapRec));
        AppendMenuU(hMenu, MF_STRING, ID_FILE_VIDEOCAPREC, langBuffer);
        break;
    case 1:
        /* Live indicator while recording: red-dot bitmap drawn in the
        ** menu-check gutter, matching audio / video record indicators
        ** in the parent File menu. */
        sprintf(langBuffer, "%s      \t%hs", langMenuVideoStop(),
                shortcutsSetToString(&shortcuts->videoCapStop));
        AppendMenuU(hMenu, MF_STRING, ID_FILE_VIDEOCAPSTOP, langBuffer);
        setMenuRecDot(hMenu, ID_FILE_VIDEOCAPSTOP);
        break;
    case 2:
        sprintf(langBuffer, "%s      \t%hs", langMenuVideoRecAppend(),
                shortcutsSetToString(&shortcuts->videoCapRec));
        AppendMenuU(hMenu, MF_STRING, ID_FILE_VIDEOCAPREC, langBuffer);
        break;
    }

    AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    
    sprintf(langBuffer, "%s      \t%hs", langMenuVideoLoad(), shortcutsSetToString(&shortcuts->videoCapLoad));
    AppendMenuU(hMenu, MF_STRING, ID_FILE_VIDEOCAPLOAD, langBuffer);

    sprintf(langBuffer, "%s      \t%hs", langMenuVideoPlay(), shortcutsSetToString(&shortcuts->videoCapPlay));
    /* Keep Play always enabled: graying it while logVideo==2 left the user
    ** stuck after a replay finished (the menu isn't rebuilt on playback end,
    ** so Play stayed greyed and only "Append" was clickable). */
    AppendMenuU(hMenu, MF_STRING, ID_FILE_VIDEOCAPPLAY, langBuffer);

    AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);

    sprintf(langBuffer, "%s      \t%hs", langMenuVideoRender(), shortcutsSetToString(&shortcuts->videoCapSave));
    /* Render-to-video now picks the source .cap from disk inside its own
    ** dialog, so there's no requirement that a capture be loaded in memory
    ** first. Keep the item always enabled. */
    AppendMenuU(hMenu, MF_STRING, ID_FILE_VIDEOCAPSAVE, langBuffer);
    
    return hMenu;
}

static int diskNameCmp(const void* a, const void* b)
{
    return _stricmp((const char*)a, (const char*)b);
}

/* Enumerate disk-image filenames inside zipPath, sorted ASCII-ci. */
static void zipListDiskImages(const char* zipPath,
                              char names[MAX_INNER_DSK_PER_ZIP][256],
                              int* count)
{
    static const char* exts[] = { ".dsk", ".di1", ".di2",
                                  ".360", ".720", ".Sf7" };
    int total = 0;
    int e;

    *count = 0;
    if (!zipPath || !*zipPath) return;
    if (!isFileExtension((char*)zipPath, ".zip")) return;

    /* Keep names in zip-native encoding so insertDiskette's TOC lookup
       matches; menu display converts to UTF-8 at AppendMenuU time. */
    for (e = 0; e < (int)(sizeof(exts) / sizeof(exts[0])) &&
                total < MAX_INNER_DSK_PER_ZIP; e++) {
        int countThis = 0;
        char* list = zipGetFileList(zipPath, exts[e], &countThis);
        if (list) {
            const char* p = list;
            int i;
            for (i = 0; i < countThis && total < MAX_INNER_DSK_PER_ZIP; i++) {
                strncpy(names[total], p, sizeof(names[0]) - 1);
                names[total][sizeof(names[0]) - 1] = 0;
                total++;
                p += strlen(p) + 1;
            }
            free(list);
        }
    }

    qsort(names, total, sizeof(names[0]), diskNameCmp);
    *count = total;
}

static HMENU menuCreateDisk(int diskNo, Properties* pProperties, Shortcuts* shortcuts) 
{
    int idOffset = diskNo * ID_FILE_DISK_OFFSET;
    char langBuffer[560];
    HMENU hMenu = CreatePopupMenu();
    int i;

#ifndef NO_FILE_HISTORY
    if (appConfigGetInt("filehistory", 1) != 0) {
        verifyFileHistory(*pProperties->filehistory.diskdrive[diskNo], pProperties->filehistory.diskdriveFormat[diskNo]);
    }
#endif
    setMenuColor(hMenu);

    if (appConfigGetInt("menu.file.disk.insert", 1) > 0) {
        sprintf(langBuffer, "%s      \t%hs", langMenuInsert(), shortcutsSetToString(&shortcuts->diskInsert[diskNo]));
        AppendMenuU(hMenu, MF_STRING, idOffset + ID_FILE_DISK_INSERT, langBuffer);
    }

    if (appConfigGetInt("menu.file.disk.insertdir", 1) > 0) {
        sprintf(langBuffer, "%s      \t%hs", langMenuDiskDirInsert(), shortcutsSetToString(&shortcuts->diskDirInsert[diskNo]));
        AppendMenuU(hMenu, MF_STRING, idOffset + ID_FILE_DISK_INSERTDIR, langBuffer);
    }

    if (appConfigGetInt("menu.file.disk.insertnew", 1) > 0) {
        AppendMenuU(hMenu, MF_STRING, idOffset + ID_FILE_DISK_INSERTNEW, langMenuDiskInsertNew());
    }

    if (appConfigGetInt("menu.file.disk.eject", 1) > 0) {
        sprintf(langBuffer, "%s%hs%hs", langMenuEject(), (*pProperties->media.disks[diskNo].fileName ? ": " : ""), getCleanFileName(pProperties->media.disks[diskNo].fileName));
        AppendMenuU(hMenu, MF_STRING | (*pProperties->media.disks[diskNo].fileName ? 0 : MF_GRAYED), idOffset + ID_FILE_DISK_REMOVE, langBuffer);
    }

    if (appConfigGetInt("menu.file.disk.autostart", 1) > 0) {
        AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
        if (diskNo == 0) {
            AppendMenuU(hMenu, MF_STRING | (pProperties->diskdrive.autostartA ? MFS_CHECKED : 0), idOffset + ID_FILE_DISK_AUTOSTART, langMenuDiskAutoStart());
        }
    }

#ifndef NO_FILE_HISTORY
    if (appConfigGetInt("filehistory", 1) != 0) {
        AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
        if (*pProperties->filehistory.diskdrive[diskNo][0] == 0) {
            AppendMenuU(hMenu, MF_STRING | MF_GRAYED,  0, langMenuNoRecentFiles());
        }

        for (i = 0; i < pProperties->filehistory.count && *pProperties->filehistory.diskdrive[diskNo][i]; i++) {
            const char* histPath = pProperties->filehistory.diskdrive[diskNo][i];
            char innerNames[MAX_INNER_DSK_PER_ZIP][256];
            int innerCount = 0;

            sprintf(langBuffer, "%hs", getCleanFileName(histPath));
            zipListDiskImages(histPath, innerNames, &innerCount);

            if (innerCount >= 2) {
                /* Multi-disk zip: submenu lists each inner image; clicking
                   an inner item inserts it directly. */
                HMENU subMenu = CreatePopupMenu();
                int j;
                setMenuColor(subMenu);
                for (j = 0; j < innerCount; j++) {
                    int innerId = ID_FILE_DISK_HISTORYINNER
                                  + diskNo * ID_FILE_DISK_HISTORYINNER_DRIVE
                                  + i * MAX_INNER_DSK_PER_ZIP
                                  + j;
                    /* innerNames[j] is zip-native (e.g. CP932); convert. */
                    char displayName[512];
                    AnyToUtf8(innerNames[j], displayName, (int)sizeof(displayName));
                    AppendMenuU(subMenu, MF_STRING, innerId, displayName);
                }
                AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)subMenu, langBuffer);
            }
            else {
                AppendMenuU(hMenu, MF_STRING, idOffset + ID_FILE_DISK_HISTORY + i, langBuffer);
            }
        }
    }
#endif
    return hMenu;
}

static HMENU menuCreateNowindSettings(Properties* pProperties)
{
    HMENU hMenu = CreatePopupMenu();
    setMenuColor(hMenu);

    AppendMenuU(hMenu, MF_STRING | (pProperties->nowind.enableDos2 ? MFS_CHECKED : 0), ID_NOWIND_ENABLEDOS2, "Enable DOS2");
    AppendMenuU(hMenu, MF_STRING | (pProperties->nowind.enablePhantomDrives ? MFS_CHECKED : 0), ID_NOWIND_ENABLEPHANTOMDRIVES, "Enable Phantom Drives");
    AppendMenuU(hMenu, MF_STRING | (pProperties->nowind.enableOtherDiskRoms ? MFS_CHECKED : 0), ID_NOWIND_ENABLEOTHERDISKROMS, "Enable Other Diskroms");

    return hMenu;
}

static HMENU menuCreateIdeHd(int diskNo, Properties* pProperties, Shortcuts* shortcuts, int showCdrom, int showPhysical)
{
    int idOffset = diskNo * ID_HARDDISK_OFFSET;
    HMENU hMenu = CreatePopupMenu();
    char langBuffer[560];
    UINT image = actionHarddiskCanChange(diskNo, 0) ? 0 : MF_GRAYED;
    UINT dir = actionHarddiskCanChange(diskNo, 1) ? 0 : MF_GRAYED;

    setMenuColor(hMenu);

    /* While the MSX runs, most interfaces could not tell it that the medium changed. */
    AppendMenuU(hMenu, MF_STRING | image, idOffset + ID_HARDDISK_INSERT, langMenuInsert());
    AppendMenuU(hMenu, MF_STRING | dir, idOffset + ID_HARDDISK_INSERTDIR, langMenuDiskDirInsert());
    if (showCdrom) {
        AppendMenuU(hMenu, MF_STRING | image, idOffset + ID_HARDDISK_INSERTCDROM, langMenuDiskDirInsertCdrom());
    }
    if (showPhysical) {
        AppendMenuU(hMenu, MF_STRING | image, idOffset + ID_HARDDISK_INSERTPHYSICAL, langMenuDiskInsertPhysical());
    }
    AppendMenuU(hMenu, MF_STRING | image, idOffset + ID_HARDDISK_INSERTNEW, langMenuDiskInsertNew());
    AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    sprintf(langBuffer, "%s%hs%hs", langMenuEject(), (*pProperties->media.disks[diskNo].fileName ? ": " : ""), getCleanFileName(pProperties->media.disks[diskNo].fileName));
    AppendMenuU(hMenu, MF_STRING | (*pProperties->media.disks[diskNo].fileName && actionHarddiskCanChange(diskNo, diskIsDir(diskNo)) ? 0 : MF_GRAYED),
                idOffset + ID_HARDDISK_REMOVE, langBuffer);

    return hMenu;
}

static HMENU menuCreateHarddisk(Properties* pProperties, Shortcuts* shortcuts)
{
    HMENU hMenu = CreatePopupMenu();
    char langBuffer[560];
    int hasHd = 0;
    int i;
    int j;
    int flag;

    setMenuColor(hMenu);

    for (i = 0; i < MAX_HD_COUNT; i++) {
        switch (boardGetHdType(i)) {
        case HD_SUNRISEIDE:
            hasHd = 1;
            sprintf(langBuffer, "IDE%d  - Sunrise Primary", i);
            AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)menuCreateIdeHd(diskGetHdDriveId(i, 0), pProperties, shortcuts, 0, 0), langBuffer);
            sprintf(langBuffer, "IDE%d  - Sunrise Secondary", i);
            AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)menuCreateIdeHd(diskGetHdDriveId(i, 1), pProperties, shortcuts, 0, 0), langBuffer);
            break;
        case HD_BEERIDE:
            hasHd = 1;
            sprintf(langBuffer, "IDE%d Beer", i);
            AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)menuCreateIdeHd(diskGetHdDriveId(i, 0), pProperties, shortcuts, 0, 0), langBuffer);
            break;
        case HD_NOWIND:
            hasHd = 1;
            sprintf(langBuffer, "Disk 1");
            AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)menuCreateIdeHd(diskGetHdDriveId(i, 0), pProperties, shortcuts, 0, 0), langBuffer);
            sprintf(langBuffer, "Disk 2");
            AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)menuCreateIdeHd(diskGetHdDriveId(i, 1), pProperties, shortcuts, 0, 0), langBuffer);
            sprintf(langBuffer, "Disk 3");
            AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)menuCreateIdeHd(diskGetHdDriveId(i, 2), pProperties, shortcuts, 0, 0), langBuffer);
            sprintf(langBuffer, "Disk 4");
            AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)menuCreateIdeHd(diskGetHdDriveId(i, 3), pProperties, shortcuts, 0, 0), langBuffer);
            AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
            AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)menuCreateNowindSettings(pProperties), langPropSettings());
            break;
        case HD_RSIDE:
            hasHd = 1;
            sprintf(langBuffer, "IDE%d RS IDE", i);
            AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)menuCreateIdeHd(diskGetHdDriveId(i, 0), pProperties, shortcuts, 0, 0), langBuffer);
            break;
        case HD_GIDE:
            hasHd = 1;
            sprintf(langBuffer, "IDE%d GIDE", i);
            AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)menuCreateIdeHd(diskGetHdDriveId(i, 0), pProperties, shortcuts, 0, 0), langBuffer);
            break;
        case HD_MEGASCSI:
        case HD_WAVESCSI:
            hasHd = 1;
            for (j = 0; j < 8; j++) {
                sprintf(langBuffer, "SCSI%d %s-SCSI #%d", i, (boardGetHdType(i) == HD_MEGASCSI) ? "MEGA" : "WAVE", j);
#if 1  // CD_UPDATE: Don't grey out id #6
                AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)menuCreateIdeHd(diskGetHdDriveId(i, j), pProperties, shortcuts, 1, 0), langBuffer);
#else
                if (j != 6) {
                    AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)menuCreateIdeHd(diskGetHdDriveId(i, j), pProperties, shortcuts, 1, 0), langBuffer);
                } else {
                    AppendMenuU(hMenu, MF_STRING | MF_GRAYED, 0, langBuffer);
                }
#endif
            }
            break;
        case HD_GOUDASCSI:
            hasHd = 1;
            // CD_UPDATE: Add id #3 (should it be 8 as the mega scsi??
            for (j = 0; j < 8; j++) {
                sprintf(langBuffer, "SCSI%d Gouda SCSI #%d", i, j);
                AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)menuCreateIdeHd(diskGetHdDriveId(i, j), pProperties, shortcuts, 1, 0), langBuffer);
            }
            break;
        case HD_MFRSD:
            hasHd = 1;
            sprintf(langBuffer, "SD%d - MFR SCC+ SD slot 1", i);
            AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)menuCreateIdeHd(diskGetHdDriveId(i, 0), pProperties, shortcuts, 0, 1), langBuffer);
            sprintf(langBuffer, "SD%d - MFR SCC+ SD slot 2", i);
            AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)menuCreateIdeHd(diskGetHdDriveId(i, 1), pProperties, shortcuts, 0, 1), langBuffer);
            break;
        case HD_ROOKIEDRIVE:
            hasHd = 1;
            sprintf(langBuffer, "USB%d - Rookie Drive NX", i);
            AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)menuCreateIdeHd(diskGetHdDriveId(i, 0), pProperties, shortcuts, 0, 1), langBuffer);
            break;
        }
    }
#if 1
    if (hasHd) {
        AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);

        flag = 1;
        for (i = 0; i < MAX_HD_COUNT && flag; i++) {
            for (j = 0; j < MAX_DRIVES_PER_HD && flag; j++) {
                if (*pProperties->media.disks[diskGetHdDriveId(i, j)].fileName) {
                    flag = 0;
                }
            }
        }
        AppendMenuU(hMenu, MF_STRING | flag ? MF_GRAYED : 0, ID_HARDDISK_REMOVEALL, langMenuFileHarddiskRemoveAll());
    } else {
        AppendMenuU(hMenu, MF_STRING | MF_GRAYED, 0, langMenuFileHarddiskNoPresent());
    }
#else
    if (!hasHd) {
        AppendMenuU(hMenu, MF_STRING | MF_GRAYED, 0, langMenuFileHarddiskNoPresent());
    }
#endif
    return hMenu;
}

static HMENU menuCreateCassette(Properties* pProperties, Shortcuts* shortcuts)
{
    char langBuffer[560];
    HMENU hMenu = CreatePopupMenu();
    int i;

#ifndef NO_FILE_HISTORY
    if (appConfigGetInt("filehistory", 1) != 0) {
        verifyFileHistory(*pProperties->filehistory.cassette[0], NULL);
    }
#endif

    setMenuColor(hMenu);

    sprintf(langBuffer, "%s      \t%hs", langMenuInsert(), shortcutsSetToString(&shortcuts->casInsert));
    AppendMenuU(hMenu, MF_STRING, ID_FILE_TAPE_INSERT, langBuffer);

    if (appConfigGetInt("menu.file.cassette.insertnew", 1) > 0) {
        AppendMenuU(hMenu, MF_STRING, ID_FILE_TAPE_INSERTNEW, langMenuCasInsertNew());
    }

    sprintf(langBuffer, "%s%hs%hs", langMenuEject(), (*pProperties->media.tapes[0].fileName ? ": " : ""), getCleanFileName(pProperties->media.tapes[0].fileName));
    AppendMenuU(hMenu, MF_STRING | (*pProperties->media.tapes[0].fileName ? 0 : MF_GRAYED), ID_FILE_TAPE_REMOVE, langBuffer);

    AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);

    AppendMenuU(hMenu, MF_STRING | (pProperties->cassette.rewindAfterInsert ? MFS_CHECKED : 0), ID_FILE_TAPE_AUTOREWNIND, langMenuCasRewindAfterInsert());

    AppendMenuU(hMenu, MF_STRING | (pProperties->cassette.saveMonitor ? MFS_CHECKED : 0), ID_FILE_TAPE_SAVEMONITOR, langMenuCasSaveMonitor());

    AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);

    AppendMenuU(hMenu, MF_STRING | (pProperties->cassette.readOnly ? MFS_CHECKED : 0), ID_FILE_TAPE_READONLY, langMenuCasUseReadOnly());

    /* Save As only writes the CAS variants, and a signal only image has no byte
    ** stream to write, so it stays out of reach for those. */
    AppendMenuU(hMenu, MF_STRING | (*pProperties->media.tapes[0].fileName && !tapeIsSignalOnly() ? 0 : MF_GRAYED), ID_FILE_TAPE_SAVE, langMenuCasSaveAs());

    AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);

    sprintf(langBuffer, "%s      \t%hs", langMenuCasSetPosition(), shortcutsSetToString(&shortcuts->casSetPos));
    AppendMenuU(hMenu, MF_STRING | (*pProperties->media.tapes[0].fileName ? 0 : MF_GRAYED), ID_FILE_TAPE_POSITION, langBuffer);

    sprintf(langBuffer, "%s      \t%hs", langMenuCasRewind(), shortcutsSetToString(&shortcuts->casRewind));
    AppendMenuU(hMenu, MF_STRING | (*pProperties->media.tapes[0].fileName ? 0 : MF_GRAYED), ID_FILE_TAPE_REWIND, langBuffer);

#ifndef NO_FILE_HISTORY
    if (appConfigGetInt("filehistory", 1) != 0) {
        AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);

        if (*pProperties->filehistory.cassette[0][0] == 0) {
            AppendMenuU(hMenu, MF_STRING | MF_GRAYED,  0, langMenuNoRecentFiles());
        }

        for (i = 0; i < pProperties->filehistory.count && *pProperties->filehistory.cassette[0][i]; i++) {
            sprintf(langBuffer, "%hs", getCleanFileName(pProperties->filehistory.cassette[0][i]));
            AppendMenuU(hMenu, MF_STRING, ID_FILE_TAPE_HISTORY + i, langBuffer);
        }
    }
#endif
    return hMenu;
}

static HMENU menuCreatePrinter(Properties* pProperties, Shortcuts* shortcuts) 
{
    char langBuffer[560];
    HMENU hMenu = CreatePopupMenu();

    setMenuColor(hMenu);

    sprintf(langBuffer, "%s      \t%hs", langMenuPrnFormfeed(), shortcutsSetToString(&shortcuts->prnFormFeed));
    AppendMenuU(hMenu, MF_STRING, ID_FILE_PRINTER_FORMFEED, langBuffer);

    return hMenu;
}

static HMENU menuCreateJoyPort(int port, int portBase,
                               Properties* pProperties, Shortcuts* shortcuts)
{
    HMENU            hMenu = CreatePopupMenu();
    JoystickPortType joyType = joystickPortGetType(port);
    int count = joystickPortGetTypeCount();
    int type;

    setMenuColor(hMenu);

    for (type = 0; type < count; type++) {
        if (joystickPortTypeEnabled(port, type)) {
            AppendMenuU(hMenu, MF_STRING | (joyType == type ? MFS_CHECKED : 0), 
                       portBase + type, joystickPortGetDescription(type, 1));
        }
    }

    return hMenu;
}

static HMENU menuCreateJoyPort1(Properties* pProperties, Shortcuts* shortcuts)
{
    return menuCreateJoyPort(0, ID_CTRLPORT1_BASE, pProperties, shortcuts);
}

static HMENU menuCreateJoyPort2(Properties* pProperties, Shortcuts* shortcuts) 
{
    return menuCreateJoyPort(1, ID_CTRLPORT2_BASE, pProperties, shortcuts);
}

static HMENU menuCreateZoom(Properties* pProperties, Shortcuts* shortcuts)
{
    char langBuffer[560];
    HMENU hMenu = CreatePopupMenu();

    setMenuColor(hMenu);

    sprintf(langBuffer, "%s      \t%hs", langMenuZoom1x(), shortcutsSetToString(&shortcuts->windowSize1x));
    AppendMenuU(hMenu, MF_STRING | (pProperties->video.windowSize == P_VIDEO_SIZEX1 ? MFS_CHECKED : 0), ID_SIZE_X1, langBuffer);

    sprintf(langBuffer, "%s      \t%hs", langMenuZoom2x(), shortcutsSetToString(&shortcuts->windowSize2x));
    AppendMenuU(hMenu, MF_STRING | (pProperties->video.windowSize == P_VIDEO_SIZEX2 ? MFS_CHECKED : 0), ID_SIZE_X2, langBuffer);

    sprintf(langBuffer, "%s      \t%hs", langMenuZoom3x(), shortcutsSetToString(&shortcuts->windowSize3x));
    AppendMenuU(hMenu, MF_STRING | (pProperties->video.windowSize == P_VIDEO_SIZEX3 ? MFS_CHECKED : 0), ID_SIZE_X3, langBuffer);

    sprintf(langBuffer, "%s      \t%hs", langMenuZoom4x(), shortcutsSetToString(&shortcuts->windowSize4x));
    AppendMenuU(hMenu, MF_STRING | (pProperties->video.windowSize == P_VIDEO_SIZEX4 ? MFS_CHECKED : 0), ID_SIZE_X4, langBuffer);

    sprintf(langBuffer, "%s      \t%hs", langMenuZoom5x(), shortcutsSetToString(&shortcuts->windowSize5x));
    AppendMenuU(hMenu, MF_STRING | (pProperties->video.windowSize == P_VIDEO_SIZEX5 ? MFS_CHECKED : 0), ID_SIZE_X5, langBuffer);

    sprintf(langBuffer, "%s      \t%hs", langMenuZoom6x(), shortcutsSetToString(&shortcuts->windowSize6x));
    AppendMenuU(hMenu, MF_STRING | (pProperties->video.windowSize == P_VIDEO_SIZEX6 ? MFS_CHECKED : 0), ID_SIZE_X6, langBuffer);

    sprintf(langBuffer, "%s      \t%hs", langMenuZoom7x(), shortcutsSetToString(&shortcuts->windowSize7x));
    AppendMenuU(hMenu, MF_STRING | (pProperties->video.windowSize == P_VIDEO_SIZEX7 ? MFS_CHECKED : 0), ID_SIZE_X7, langBuffer);

    sprintf(langBuffer, "%s      \t%hs", langMenuZoom8x(), shortcutsSetToString(&shortcuts->windowSize8x));
    AppendMenuU(hMenu, MF_STRING | (pProperties->video.windowSize == P_VIDEO_SIZEX8 ? MFS_CHECKED : 0), ID_SIZE_X8, langBuffer);

    sprintf(langBuffer, "%s      \t%hs", langMenuZoomFullscreen(), shortcutsSetToString(&shortcuts->windowSizeFullscreen));
    AppendMenuU(hMenu, MF_STRING | (pProperties->video.windowSize == P_VIDEO_SIZEFULLSCREEN ? MFS_CHECKED : 0), ID_SIZE_FULLSCREEN, langBuffer);

    return hMenu;
}

static HMENU menuCreateOptions(Properties* pProperties, Shortcuts* shortcuts, int isStopped)
{
    HMENU hMenu = CreatePopupMenu();

    setMenuColor(hMenu);

    if (appConfigGetInt("menu.options.videoin", 1) != 0) {
        AppendMenuU(hMenu, MF_POPUP,     (UINT_PTR)menuCreateVideoIn(pProperties, shortcuts), langMenuVideoInSource());
        AppendMenuU(hMenu, MF_POPUP,     (UINT_PTR)menuCreateVideoConnect(pProperties, shortcuts), langMenuVideoSource());
        AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    }
    if (appConfigGetInt("menu.options.ethernet", 1) != 0) {
        AppendMenuU(hMenu, MF_POPUP,     (UINT_PTR)menuCreateEthInterface(pProperties, isStopped), langMenuEthInterface());
        AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    }
    if (appConfigGetInt("menu.options.emulation", 1) != 0) {
        AppendMenuU(hMenu, MF_STRING, ID_OPTIONS_EMULATION, langMenuPropsEmulation());
    }
    if (appConfigGetInt("menu.options.video", 1) != 0) {
        AppendMenuU(hMenu, MF_STRING, ID_OPTIONS_VIDEO, langMenuPropsVideo());
    }
    if (appConfigGetInt("menu.options.effects", 1) != 0) {
        AppendMenuU(hMenu, MF_STRING, ID_OPTIONS_EFFECTS, langMenuPropsEffects());
    }
    if (appConfigGetInt("menu.options.sound", 1) != 0) {
        AppendMenuU(hMenu, MF_STRING, ID_OPTIONS_AUDIO, langMenuPropsSound());
    }
    if (appConfigGetInt("menu.options.midi", 1) != 0) {
        AppendMenuU(hMenu, MF_STRING, ID_OPTIONS_MIDI, langMenuPropsMidi());
    }
    if (appConfigGetInt("menu.options.ports", 1) != 0) {
        AppendMenuU(hMenu, MF_STRING, ID_OPTIONS_PORTS, langMenuPropsPorts());
    }
    if (appConfigGetInt("menu.options.settings", 1) != 0) {
        AppendMenuU(hMenu, MF_STRING, ID_OPTIONS_SETTINGS, langMenuPropsFile());
    }
    if (appConfigGetInt("menu.options.capture", 1) != 0) {
        AppendMenuU(hMenu, MF_STRING, ID_OPTIONS_CAPTURE, langMenuPropsCapture());
    }
    if (appConfigGetInt("menu.options.appearance", 1) != 0) {
        AppendMenuU(hMenu, MF_STRING, ID_OPTIONS_APEARANCE, langMenuPropsSettings());
    }
    if (appConfigGetInt("menu.options.language", 1) != 0) {
        AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
        AppendMenuU(hMenu, MF_STRING, ID_OPTIONS_LANGUAGE, langMenuPropsLanguage());
    }
    return hMenu;
}

static HMENU menuCreateHelp(Properties* pProperties, Shortcuts* shortcuts) 
{
    HMENU hMenu = CreatePopupMenu();

    setMenuColor(hMenu);

    AppendMenuU(hMenu, MF_STRING, ID_HELP_HELP, langMenuHelpHelp());
    AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuU(hMenu, MF_STRING, ID_HELP_ABOUT, langMenuHelpAbout());

    return hMenu;
}

/* Takes effect at once: turning it off disconnects any client. */
static void setAgentControl(Properties* pProperties, int level)
{
    /* The same level again starts a socket a still closing one held off. */
    if (level == ctrlGateLevel() && (level == CTRL_GATE_OFF || ctrlSocketIsListening())) {
        return;
    }
    pProperties->emulation.agentControl = level;
    ctrlGateSetLevel(level);
    /* Before the socket starts, so no client finds a minimized window not drawing. */
    updateMinimizedDrawing();

    if (level == CTRL_GATE_OFF) {
        ctrlClientBlockAll(1);
        ctrlSocketStop(0);
    }
    else {
        ctrlClientBlockAll(0);
        ctrlSocketStart();
        /* Rewrites the instance file with the new level. */
        ctrlInstanceSetMachine(NULL);
    }
    activityPanelStatusChanged();
}

static HMENU menuCreateTools(Properties* pProperties, Shortcuts* shortcuts)
{
    HMENU hMenu = CreatePopupMenu();
    int count;

    setMenuColor(hMenu);

    if (appConfigGetInt("menu.tools.machine", 1) != 0) {
        AppendMenuU(hMenu, MF_STRING, ID_TOOLS_MACHINEEDITOR, langMenuToolsMachine());
    }
    if (appConfigGetInt("menu.tools.shortcuts", 1) != 0) {
        AppendMenuU(hMenu, MF_STRING, ID_TOOLS_SHORTCUTSEDITOR, langMenuToolsShortcuts());
    }
    if (appConfigGetInt("menu.tools.contols", 1) != 0) {
        AppendMenuU(hMenu, MF_STRING, ID_TOOLS_KEYBOARDEDITOR, langMenuToolsCtrlEditor());
    }
    if (appConfigGetInt("menu.tools.mixer", 1) != 0) {
        AppendMenuU(hMenu, MF_STRING, ID_TOOLS_MIXER, langMenuToolsMixer());
        AppendMenuU(hMenu, MF_STRING, ID_TOOLS_MIXER_DETAILED, langMenuToolsMixerDetailed());
    }
    if (appConfigGetInt("menu.tools.audioviewer", 1) != 0) {
        AppendMenuU(hMenu, MF_STRING, ID_TOOLS_AUDIO_VIEWER, langMenuToolsAudioViewer());
    }
    if (appConfigGetInt("menu.tools.vdpviewer", 1) != 0) {
        AppendMenuU(hMenu, MF_STRING, ID_TOOLS_VDP_VIEWER, langMenuToolsVdpViewer());
    }
    if (appConfigGetInt("menu.tools.controldeck", 1) != 0) {
        AppendMenuU(hMenu, MF_STRING | (controlDeckIsOpen() ? MF_CHECKED : 0),
                    ID_TOOLS_CONTROL_DECK, langMenuToolsControlDeck());
    }
    if (appConfigGetInt("menu.tools.loadmemory", 1) != 0) {
        AppendMenuU(hMenu, MF_STRING, ID_TOOLS_LOADMEMORY, langMenuToolsLoadMemory());
    }

    {
        HMENU hAgent = CreatePopupMenu();
        int   level = ctrlGateLevel();

        setMenuColor(hAgent);
        AppendMenuU(hAgent, MF_STRING | (level == CTRL_GATE_OFF ? MF_CHECKED : 0),
                    ID_TOOLS_AGENT_OFF, langMenuAgentOff());
        AppendMenuU(hAgent, MF_STRING | (level == CTRL_GATE_READONLY ? MF_CHECKED : 0),
                    ID_TOOLS_AGENT_READONLY, langMenuAgentReadOnly());
        AppendMenuU(hAgent, MF_STRING | (level == CTRL_GATE_FULL ? MF_CHECKED : 0),
                    ID_TOOLS_AGENT_FULL, langMenuAgentFull());
        AppendMenuU(hAgent, MF_SEPARATOR, 0, NULL);
        AppendMenuU(hAgent, MF_STRING, ID_TOOLS_AGENT_ACTIVITY,
                    langMenuToolsAgentActivity());

        AppendMenuU(hMenu, MF_POPUP, (UINT_PTR)hAgent, langMenuToolsAgentControl());
    }

    count = toolGetCount();
    if (count > 0) {
        int i;

        AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);

        for (i = 0; i < count; i++) {
            const char* toolName = toolInfoGetName(toolInfoGet(i));
            if (strcmp(toolName, "Debugger") == 0)      toolName = langMenuToolsDebugger();
            if (strcmp(toolName, "Trainer") == 0)       toolName = langMenuToolsTrainer();
            if (strcmp(toolName, "Trace Logger") == 0)  toolName = langMenuToolsTraceLogger();
            AppendMenuU(hMenu, MF_STRING, ID_TOOLPLUGINS + i, toolName);
        }
    }
    
    return hMenu;
}

static HMENU menuCreateFile(Properties* pProperties, Shortcuts* shortcuts, int isRunning, int isStopped, int logSound, int logVideo, int tempStateExits, int enableSpecial) 
{
    HMENU hMenu = CreatePopupMenu();
    char langBuffer[512];

    setMenuColor(hMenu);

    if (appConfigGetInt("menu.file.cart", 2) > 0) {
        sprintf(langBuffer, "%s 1", langMenuFileCart());
        AppendMenuU(hMenu, MF_POPUP,     (UINT_PTR)menuCreateCart(0, pProperties, shortcuts, enableSpecial), langBuffer);
    }
    if (appConfigGetInt("menu.file.cart", 2) > 1) {
        sprintf(langBuffer, "%s 2", langMenuFileCart());
        AppendMenuU(hMenu, MF_POPUP,     (UINT_PTR)menuCreateCart(1, pProperties, shortcuts, enableSpecial), langBuffer);
        AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    }
    if (appConfigGetInt("menu.file.disk", 2) > 0) {
        sprintf(langBuffer, "%s A", langMenuFileDisk());
        AppendMenuU(hMenu, MF_POPUP,     (UINT_PTR)menuCreateDisk(0, pProperties, shortcuts), langBuffer);
    }
    if (appConfigGetInt("menu.file.disk", 2) > 1) {
        sprintf(langBuffer, "%s B", langMenuFileDisk());
        AppendMenuU(hMenu, MF_POPUP,     (UINT_PTR)menuCreateDisk(1, pProperties, shortcuts), langBuffer);
        AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    }
    if (appConfigGetInt("menu.file.cassette", 1) != 0) {
        AppendMenuU(hMenu, MF_POPUP,     (UINT_PTR)menuCreateCassette(pProperties, shortcuts), langMenuFileCas());
        AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    }
    if (appConfigGetInt("menu.file.harddisk", 1) != 0) {
        AppendMenuU(hMenu, MF_POPUP,     (UINT_PTR)menuCreateHarddisk(pProperties, shortcuts), langMenuFileHarddisk());
        AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    }
    if (appConfigGetInt("menu.file.printer", 1) != 0) {
        AppendMenuU(hMenu, MF_POPUP,     (UINT_PTR)menuCreatePrinter(pProperties, shortcuts), langMenuFilePrn());
        AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    }

    if (appConfigGetInt("menu.file.savestate", 1) != 0) {
        sprintf(langBuffer, "%s        \t%hs", langMenuFileLoadState(), shortcutsSetToString(&shortcuts->cpuStateLoad));
        AppendMenuU(hMenu, MF_STRING, ID_FILE_LOAD, langBuffer);
        sprintf(langBuffer, "%s        \t%hs", langMenuFileSaveState(), shortcutsSetToString(&shortcuts->cpuStateSave));
        AppendMenuU(hMenu, MF_STRING | (!isStopped ? 0 : MF_GRAYED), ID_FILE_SAVE, langBuffer);
        AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);

        sprintf(langBuffer, "%s        \t%hs", langMenuFileQLoadState(), shortcutsSetToString(&shortcuts->cpuStateQuickLoad));
        AppendMenuU(hMenu, MF_STRING | (tempStateExits ? 0 : MF_GRAYED), ID_FILE_QLOAD, langBuffer);
        sprintf(langBuffer, "%s        \t%hs", langMenuFileQSaveState(), shortcutsSetToString(&shortcuts->cpuStateQuickSave));
        AppendMenuU(hMenu, MF_STRING | (!isStopped ? 0 : MF_GRAYED), ID_FILE_QSAVE, langBuffer);
        AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    }

    if (appConfigGetInt("menu.file.capture", 1) != 0) {
        /* Record/Stop label-swap with a red-dot gutter indicator in place
           of the MFS_CHECKED tickmark. */
        if (logSound) {
            sprintf(langBuffer, "%s        \t%hs",
                    langMenuFileStopAudio(),
                    shortcutsSetToString(&shortcuts->wavCapture));
        } else {
            sprintf(langBuffer, "%s        \t%hs",
                    langMenuFileCaptureAudio(),
                    shortcutsSetToString(&shortcuts->wavCapture));
        }
        AppendMenuU(hMenu, MF_STRING, ID_FILE_LOGWAV, langBuffer);
        if (logSound) setMenuRecDot(hMenu, ID_FILE_LOGWAV);

        if (archRecordVideoIsActive()) {
            sprintf(langBuffer, "%s        \t%hs",
                    langMenuFileStopRecordVideo(),
                    shortcutsSetToString(&shortcuts->recordVideoStop));
            AppendMenuU(hMenu, MF_STRING, ID_FILE_RECORD_VIDEO_STOP, langBuffer);
            setMenuRecDot(hMenu, ID_FILE_RECORD_VIDEO_STOP);
        } else {
            sprintf(langBuffer, "%s        \t%hs",
                    langMenuFileRecordVideo(),
                    shortcutsSetToString(&shortcuts->recordVideoStart));
            AppendMenuU(hMenu, MF_STRING, ID_FILE_RECORD_VIDEO_START, langBuffer);
        }

        sprintf(langBuffer, "%s        \t%hs", langMenuFileScreenShot(), shortcutsSetToString(&shortcuts->screenCapture));
        AppendMenuU(hMenu, MF_STRING, ID_FILE_PTRSCR, langBuffer);

        /* Replay submenu sits last (more complex / less frequently used). */
        sprintf(langBuffer, "%s", langMenuFileCaptureVideo());
        AppendMenuU(hMenu, MF_POPUP,
                    (UINT_PTR)menuCreateVideoCapture(pProperties, shortcuts, logVideo),
                    langBuffer);

        AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);
    }

    if (appConfigGetInt("menu.file.run", 0) != 0) {
        if (isRunning) {
            sprintf(langBuffer, "%s        \t%hs", langMenuRunPause(), shortcutsSetToString(&shortcuts->emulationRunPause));
            AppendMenuU(hMenu, MF_STRING, ID_RUN_RUN, langBuffer);
        }
        else {
            sprintf(langBuffer, "%s        \t%hs", langMenuRunRun(), shortcutsSetToString(&shortcuts->emulationRunPause));
            AppendMenuU(hMenu, MF_STRING, ID_RUN_RUN, langBuffer);
        }
        AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);  
    }

    sprintf(langBuffer, "%s        \t%hs", langMenuFileExit(), shortcutsSetToString(&shortcuts->quit));
    AppendMenuU(hMenu, MF_STRING, ID_FILE_EXIT, langBuffer);

    return hMenu;
}

static HMENU menuCreateRun(Properties* pProperties, Shortcuts* shortcuts, int isRunning, int isStopped)
{
    char langBuffer[560];
    HMENU hMenu = CreatePopupMenu();

    setMenuColor(hMenu);

    if (isRunning) {
        sprintf(langBuffer, "%s        \t%hs", langMenuRunPause(), shortcutsSetToString(&shortcuts->emulationRunPause));
        AppendMenuU(hMenu, MF_STRING, ID_RUN_RUN, langBuffer);
    }
    else {
        sprintf(langBuffer, "%s        \t%hs", langMenuRunRun(), shortcutsSetToString(&shortcuts->emulationRunPause));
        AppendMenuU(hMenu, MF_STRING, ID_RUN_RUN, langBuffer);
    }

    sprintf(langBuffer, "%s        \t%hs", langMenuRunStop(), shortcutsSetToString(&shortcuts->emulationStop));
    AppendMenuU(hMenu, MF_STRING | (!isStopped ? 0 : MF_GRAYED), ID_RUN_STOP, langBuffer);

    AppendMenuU(hMenu, MF_SEPARATOR, 0, NULL);

    sprintf(langBuffer, "%s        \t%hs", langMenuRunHardReset(), shortcutsSetToString(&shortcuts->resetHard));
    AppendMenuU(hMenu, MF_STRING, ID_RUN_RESET, langBuffer);

    sprintf(langBuffer, "%s        \t%hs", langMenuRunSoftReset(), shortcutsSetToString(&shortcuts->resetSoft));
    AppendMenuU(hMenu, MF_STRING, ID_RUN_SOFTRESET, langBuffer);

    sprintf(langBuffer, "%s        \t%hs", langMenuRunCleanReset(), shortcutsSetToString(&shortcuts->resetClean));
    AppendMenuU(hMenu, MF_STRING, ID_RUN_CLEANRESET, langBuffer);

    return hMenu;
}

///////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////


static void menuDrawItem(HDC hdc, MenuInfo* mi, int focused) 
{
    SIZE sz;
    int ty;
    HFONT hOldFont = g_menuFont ? (HFONT)SelectObject(hdc, g_menuFont) : NULL;
    HBRUSH hBrush = (HBRUSH)SelectObject(hdc, focused ? menuFocusBrush : menuBrush);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, menuText);

    Rectangle(hdc, mi->x, mi->y, mi->x + mi->w, mi->y + mi->h); 

    GetTextExtentPoint32U(hdc, mi->text, (int)strlen(mi->text), &sz);
    ty = mi->y + (mi->h - sz.cy) / 2;
    TextOutU(hdc, mi->x + 8, ty, mi->text, (int)strlen(mi->text));

    if (hOldFont) SelectObject(hdc, hOldFont);
    SelectObject(hdc, hBrush);
}

static void menuOpen(HWND hwnd, int i)
{
    MenuInfo* mi = menuInfo + i;

    menuDown = i;
    InvalidateRect(hwnd, NULL, TRUE);
    mi->action(mi->x + menuX, mi->y + mi->h + menuY);
}

static void menuButtonDown(HWND hwnd, unsigned int x, unsigned int y)
{
    int i;

    for (i = 0; i < menuItemCount; i++) {
        MenuInfo* mi = menuInfo + i;
        int hit = ((x - mi->x) < mi->w) && ((y - mi->y) < mi->h);
        if (hit) {
            menuOpen(hwnd, i);
            return;
        }
    }
}

static void menuMouseMove(HWND hwnd, unsigned int x, unsigned int y, int forceUpdate)
{
    MenuInfo* mi = menuInfo;
    int i=menuItemCount;

    while (i--) {
        MenuInfo* mi = menuInfo + i;
        int focused = ((x - mi->x) < mi->w) & ((y - mi->y) < mi->h);
        if ((focused ^ mi->focused) | forceUpdate) {
            HDC hdc = GetDC(hwnd);
            menuDrawItem(hdc, mi, focused | (menuDown == i));
            ReleaseDC(hwnd, hdc);
        }
        if (focused && menuDown != -1 && menuDown != i) {
            menuDown = -1;
            menuPending = i;
            EndMenu();
        }
        mi->focused = focused;
    }
}


static LRESULT CALLBACK menuProc(HWND hwnd, UINT iMsg, WPARAM wParam, LPARAM lParam) 
{
    switch (iMsg) {
    case WM_CREATE:
        return 0;

    case WM_MOUSEMOVE:
        {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            menuMouseMove(hwnd, pt.x, pt.y, 0);
            SetTimer(hwnd, 1, 25, NULL);
        }
        return 0;

    case WM_TIMER:
        {
            POINT pt;
            RECT r;

            GetCursorPos(&pt);
            GetWindowRect(hwnd, &r);

            ScreenToClient(hwnd, &pt);

            if (wParam == 1) {
                menuMouseMove(hwnd, pt.x, pt.y, 0);
            }
            else {
                /* WM_EXITMENULOOP skipped its cleanup for this menu, so it opens even
                ** if the cursor has left the strip; else the emulator stays suspended. */
                int i = menuPending;

                KillTimer(hwnd, 2);
                menuPending = -1;
                menuOpen(menuHwnd, i);
            }
        }
        return 0;

    case WM_LBUTTONDOWN:
        {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            menuButtonDown(hwnd, pt.x, pt.y);
        }
        return 0;

    case WM_PAINT:
         {
            PAINTSTRUCT ps;
            HDC hdc;
            RECT r;
            HBRUSH hBrush;
            POINT pt;

            hdc = BeginPaint(hwnd, &ps); 

            GetClientRect(hwnd, &r);

            hBrush = (HBRUSH)SelectObject(hdc, menuBrush);

            Rectangle(hdc, r.left - 1, r.top - 1, r.right + 1, r.bottom + 1); 

            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            menuMouseMove(hwnd, pt.x, pt.y, 1);

            SelectObject(hdc, hBrush);

            EndPaint(hwnd, &ps);
        }
        return 0;
    }

    return DefWindowProc(hwnd, iMsg, wParam, lParam);  
}


void addMenuItem(char* text, void (*action)(int, int), int append)
{
    SIZE size;
    int i;
    int offset = 0;
    HDC hdc;

    if (!append) {
        menuItemCount = 0;
    }

    for (i = 0; i < menuItemCount; i++) {
        offset += menuInfo[i].w;
    }

    hdc = GetDC(menuHwnd);
    if (g_menuFont) SelectObject(hdc, g_menuFont);
    GetTextExtentPoint32U(hdc, text, (int)strlen(text), &size);
    ReleaseDC(menuHwnd, hdc);
    
    menuInfo[menuItemCount].x = offset;
    menuInfo[menuItemCount].y = 0;
    menuInfo[menuItemCount].w = size.cx + 17;
    menuInfo[menuItemCount].h = archMenuStripHeight();
    menuInfo[menuItemCount].text = text;
    menuInfo[menuItemCount].focused = 0;
    menuInfo[menuItemCount].action = action;

    menuItemCount++;
}

/* A popup opened from a button of the strip is open; other popups use the same menu loop. */
int menuStripPopupIsOpen(void) {
    return menuDown != -1;
}

int menuExitMenuLoop() {
    menuDown = -1;
    if (menuPending >= 0 && menuPending < menuItemCount) {
        SetTimer(menuHwnd, 2, 10, NULL);
        return 1;
    }
    menuPending = -1;
    return 0;
}

static UINT g_archDpiOverride = 0;

void archSetDpiOverride(unsigned int dpi)
{
    g_archDpiOverride = (UINT)dpi;
}

/* Menu font: 11pt to match Win11 modern menu surfaces; _BASE = system's
   9pt SM_CYMENU calibration.  Both strip height and text scale off the
   PT / PT_BASE ratio so they grow together. */
#define MENU_FONT_PT       11
#define MENU_FONT_PT_BASE   9

/* Menu strip height scaled by PT/PT_BASE to fit our larger font.
   DPI priority: archSetDpiOverride > GetDpiForWindow > GetDpiForSystem. */
int archMenuStripHeight(void)
{
    typedef UINT (WINAPI *PFN_GETDPIFORWINDOW)(HWND);
    typedef int  (WINAPI *PFN_GETDPIFORSYSTEM)(VOID);
    typedef int  (WINAPI *PFN_GETSYSMETRICSDPI)(int, UINT);
    static PFN_GETDPIFORWINDOW   pGetDpiForWindow   = (PFN_GETDPIFORWINDOW)(LONG_PTR)-1;
    static PFN_GETDPIFORSYSTEM   pGetDpiForSystem   = (PFN_GETDPIFORSYSTEM)(LONG_PTR)-1;
    static PFN_GETSYSMETRICSDPI  pGetSysMetricsDpi  = (PFN_GETSYSMETRICSDPI)(LONG_PTR)-1;
    int sysH;

    if (pGetDpiForSystem == (PFN_GETDPIFORSYSTEM)(LONG_PTR)-1) {
        HMODULE u32 = GetModuleHandleA("user32.dll");
        pGetDpiForWindow  = (PFN_GETDPIFORWINDOW)GetProcAddress(u32, "GetDpiForWindow");
        pGetDpiForSystem  = (PFN_GETDPIFORSYSTEM)GetProcAddress(u32, "GetDpiForSystem");
        pGetSysMetricsDpi = (PFN_GETSYSMETRICSDPI)GetProcAddress(u32, "GetSystemMetricsForDpi");
    }
    if (pGetSysMetricsDpi) {
        UINT dpi = g_archDpiOverride;
        if (dpi == 0 && menuHwnd && pGetDpiForWindow) dpi = pGetDpiForWindow(menuHwnd);
        if (dpi == 0 && pGetDpiForSystem) dpi = pGetDpiForSystem();
        if (dpi != 0) {
            sysH = pGetSysMetricsDpi(SM_CYMENU, dpi);
            return MulDiv(sysH, MENU_FONT_PT, MENU_FONT_PT_BASE);
        }
    }
    sysH = GetSystemMetrics(SM_CYMENU);
    return MulDiv(sysH, MENU_FONT_PT, MENU_FONT_PT_BASE);
}

int menuShow(int show) 
{
    ShowWindow(menuHwnd, (show || menuDown != -1 || menuPending != -1) ? SW_NORMAL : SW_HIDE);

    return show;
}

void menuSetInfo(COLORREF color, COLORREF focusColor, COLORREF textColor, int x, int y, int width, int height)
{
    HDC hdc;
    
    DeleteObject(menuBrush);
    menuBrush = CreateSolidBrush(color);
    menuText = textColor;
    DeleteObject(menuFocusBrush);
    menuFocusBrush = CreateSolidBrush(focusColor);
    menuX = x;
    menuY = y;

    SetWindowPos(menuHwnd, HWND_TOP, x, y, width, archMenuStripHeight(), 0);

    hdc = GetDC(menuHwnd);
    SetTextColor(hdc, textColor);
    ReleaseDC(menuHwnd, hdc);
}

void menuUpdate(Properties* pProperties, 
                Shortcuts* shortcuts, 
                int isRunning, 
                int isStopped, 
                int logSound,
                int logVideo,
                int tempStateExits,
                int enableSpecial)
{
    if (hMenuReset) DestroyMenu(hMenuReset);
    if (hMenuCartSpecialA) DestroyMenu(hMenuCartSpecialA);
    if (hMenuCartSpecialB) DestroyMenu(hMenuCartSpecialB);
    if (hMenuVideoConnect) DestroyMenu(hMenuVideoConnect);
    if (hMenuVideoIn) DestroyMenu(hMenuVideoIn);
    if (hMenuEthInterface) DestroyMenu(hMenuEthInterface);
    if (hMenuCartA) DestroyMenu(hMenuCartA);
    if (hMenuCartB) DestroyMenu(hMenuCartB);
    if (hMenuHarddisk) DestroyMenu(hMenuHarddisk);
    if (hMenuRun) DestroyMenu(hMenuRun);
    if (hMenuDiskA) DestroyMenu(hMenuDiskA);
    if (hMenuDiskB) DestroyMenu(hMenuDiskB);
    if (hMenuCasette) DestroyMenu(hMenuCasette);
    if (hMenuPrinter) DestroyMenu(hMenuPrinter);
    if (hMenuJoyPort1) DestroyMenu(hMenuJoyPort1);
    if (hMenuJoyPort2) DestroyMenu(hMenuJoyPort2);
    if (hMenuZoom) DestroyMenu(hMenuZoom);
    if (hMenuOptions) DestroyMenu(hMenuOptions);
    if (hMenuHelp) DestroyMenu(hMenuHelp);
    if (hMenuFile) DestroyMenu(hMenuFile);
    if (hMenuTools) DestroyMenu(hMenuTools);

    hMenuReset         = menuCreateReset(pProperties, shortcuts);
    hMenuCartSpecialA  = menuCreateCartSpecial(0, pProperties, shortcuts);
    hMenuCartSpecialB  = menuCreateCartSpecial(1, pProperties, shortcuts);
    hMenuVideoConnect  = menuCreateVideoConnect(pProperties, shortcuts);
    hMenuVideoIn       = menuCreateVideoIn(pProperties, shortcuts);
    hMenuEthInterface  = menuCreateEthInterface(pProperties, isStopped);
    hMenuCartA         = menuCreateCart(0, pProperties, shortcuts, enableSpecial);
    hMenuCartB         = menuCreateCart(1, pProperties, shortcuts, enableSpecial);
    hMenuHarddisk      = menuCreateHarddisk(pProperties, shortcuts);
    hMenuRun           = menuCreateRun(pProperties, shortcuts, isRunning, isStopped);
    hMenuDiskA         = menuCreateDisk(0, pProperties, shortcuts);
    hMenuDiskB         = menuCreateDisk(1, pProperties, shortcuts);
    hMenuCasette       = menuCreateCassette(pProperties, shortcuts);
    hMenuPrinter       = menuCreatePrinter(pProperties, shortcuts);
    hMenuJoyPort1      = menuCreateJoyPort1(pProperties, shortcuts);
    hMenuJoyPort2      = menuCreateJoyPort2(pProperties, shortcuts);
    hMenuZoom          = menuCreateZoom(pProperties, shortcuts);
    hMenuOptions       = menuCreateOptions(pProperties, shortcuts, isStopped);
    hMenuHelp          = menuCreateHelp(pProperties, shortcuts);
    hMenuFile          = menuCreateFile(pProperties, shortcuts, isRunning, isStopped, logSound, logVideo, tempStateExits, enableSpecial);
    hMenuTools         = menuCreateTools(pProperties, shortcuts);
 
    InvalidateRect(menuHwnd, NULL, TRUE);
}

/* Recreate the menu font for the given DPI.  Keep the system typeface,
   override lfHeight to MulDiv(MENU_FONT_PT, dpi, 72) so the size
   doesn't compound off SPI's already-scaled metric. */
static void menuRebuildFont(UINT dpi)
{
    typedef UINT (WINAPI *PFN_GDFW)(HWND);
    static PFN_GDFW pGdfw = (PFN_GDFW)(LONG_PTR)-1;
    NONCLIENTMETRICS ncm;
    HFONT newFont;

    if (pGdfw == (PFN_GDFW)(LONG_PTR)-1) {
        pGdfw = (PFN_GDFW)GetProcAddress(GetModuleHandleA("user32.dll"),
                                         "GetDpiForWindow");
    }

    if (dpi == 0) dpi = g_archDpiOverride;
    if (dpi == 0 && menuHwnd && pGdfw) dpi = pGdfw(menuHwnd);
    if (dpi == 0) dpi = 96;

    memset(&ncm, 0, sizeof(ncm));
    ncm.cbSize = sizeof(ncm);
    SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0);

    /* Keep the OS menu typeface from lfMenuFont, just pin the height
    ** to MENU_FONT_PT at the target dpi. */
    ncm.lfMenuFont.lfHeight = -MulDiv(MENU_FONT_PT, (int)dpi, 72);

    newFont = CreateFontIndirect(&ncm.lfMenuFont);
    if (newFont) {
        if (g_menuFont) DeleteObject(g_menuFont);
        g_menuFont = newFont;
    }
}

/* Rebuild the menu font + recompute cached item widths (item w is sticky
   from addMenuItem time, h is read live).  Caller repaints the strip. */
void menuRebuildForDpi(unsigned int dpi)
{
    HDC hdc;
    int offset;
    int i;
    int stripH;
    if (!menuHwnd) return;
    menuRebuildFont(dpi);

    hdc = GetDC(menuHwnd);
    if (g_menuFont) SelectObject(hdc, g_menuFont);
    offset = 0;
    stripH = archMenuStripHeight();
    for (i = 0; i < menuItemCount; i++) {
        SIZE size;
        GetTextExtentPoint32U(hdc, menuInfo[i].text, (int)strlen(menuInfo[i].text), &size);
        menuInfo[i].x = offset;
        menuInfo[i].w = size.cx + 17;
        menuInfo[i].h = stripH;
        offset += menuInfo[i].w;
    }
    ReleaseDC(menuHwnd, hdc);

    InvalidateRect(menuHwnd, NULL, TRUE);
}

void menuCreate(HWND parent)
{
    static WNDCLASSEX wndClass;
    HINSTANCE hInstance = (HINSTANCE)GetModuleHandle(NULL);
    HDC hdc;

    wndClass.cbSize         = sizeof(wndClass);
    wndClass.style          = CS_OWNDC;
    wndClass.lpfnWndProc    = menuProc;
    wndClass.cbClsExtra     = 0;
    wndClass.cbWndExtra     = 0;
    wndClass.hInstance      = hInstance;
    wndClass.hIcon          = NULL;
    wndClass.hIconSm        = NULL;
    wndClass.hCursor        = LoadCursor(NULL, IDC_ARROW);
    wndClass.hbrBackground  = NULL;
    wndClass.lpszMenuName   = NULL;
    wndClass.lpszClassName  = "blueMSXmenuWindow";

    RegisterClassEx(&wndClass);

    menuBrush      = CreateSolidBrush(RGB(219, 221, 224));
    menuFocusBrush = CreateSolidBrush(RGB(200, 50, 50));
    parentHwnd     = parent;

    menuHwnd = CreateWindow(wndClass.lpszClassName, NULL, WS_CHILD | WS_CLIPSIBLINGS, 
                            0, 0, 0, 0, parent, 0, hInstance, NULL);
    
    hdc = GetDC(menuHwnd);
    SelectObject(hdc, CreatePen(PS_NULL, 0, 0));
    menuRebuildFont(0);  /* picks up GetDpiForWindow(menuHwnd) */
    if (g_menuFont) SelectObject(hdc, g_menuFont);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, 0);
    ReleaseDC(menuHwnd, hdc);
}

void archShowMenuSpecialCart1(int x, int y) {
    showPopupMenu(hMenuCartSpecialA, x, y);
}

void archShowMenuSpecialCart2(int x, int y) {
    showPopupMenu(hMenuCartSpecialB, x, y);
}

void archShowMenuReset(int x, int y) {
    showPopupMenu(hMenuReset, x, y);
}

void menuShowResetChoices(int x, int y)
{
    HWND mainWnd = getMainHwnd();
    HMENU hMenu = CreatePopupMenu();
    int command;

    if (hMenu == NULL) {
        return;
    }
    AppendMenuU(hMenu, MF_STRING, ID_RUN_RESET, langMenuRunHardReset());
    AppendMenuU(hMenu, MF_STRING, ID_RUN_SOFTRESET, langMenuRunSoftReset());
    AppendMenuU(hMenu, MF_STRING, ID_RUN_CLEANRESET, langMenuRunCleanReset());

    /* A popup closes on a click elsewhere only while its owner is in front;
    ** the WM_NULL after it is the documented fix for the next one. */
    SetForegroundWindow(mainWnd);
    enterDialogShow();
    command = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN, x, y, 0, mainWnd, NULL);
    exitDialogShow();
    PostMessage(mainWnd, WM_NULL, 0, 0);
    DestroyMenu(hMenu);

    if (command == ID_RUN_RESET) {
        menuPostRunCommand(MENU_RUN_RESET_HARD);
    }
    else if (command == ID_RUN_SOFTRESET) {
        menuPostRunCommand(MENU_RUN_RESET_SOFT);
    }
    else if (command == ID_RUN_CLEANRESET) {
        menuPostRunCommand(MENU_RUN_RESET_CLEAN);
    }
}

void archShowMenuHelp(int x, int y) {
    showPopupMenu(hMenuHelp, x, y);
}


void archShowMenuRun(int x, int y) {
    showPopupMenu(hMenuRun, x, y);
}

void archShowMenuFile(int x, int y) {
    showPopupMenu(hMenuFile, x, y);
}

void archShowMenuCart1(int x, int y) {
    showPopupMenu(hMenuCartA, x, y);
}

void archShowMenuCart2(int x, int y) {
    showPopupMenu(hMenuCartB, x, y);
}

void archShowMenuHarddisk(int x, int y) {
    showPopupMenu(hMenuHarddisk, x, y);
}

void archShowMenuDiskA(int x, int y) {
    showPopupMenu(hMenuDiskA, x, y);
}

void archShowMenuDiskB(int x, int y) {
    showPopupMenu(hMenuDiskB, x, y);
}

void archShowMenuCassette(int x, int y) {
    showPopupMenu(hMenuCasette, x, y);
}

void archShowMenuPrinter(int x, int y) {
    showPopupMenu(hMenuPrinter, x, y);
}

void archShowMenuJoyPort1(int x, int y) {
    archUpdateMenu(0);
    showPopupMenu(hMenuJoyPort1, x, y);
}

void archShowMenuJoyPort2(int x, int y) {
    archUpdateMenu(0);
    showPopupMenu(hMenuJoyPort2, x, y);
}

void archShowMenuZoom(int x, int y) {
    showPopupMenu(hMenuZoom, x, y);
}

void archShowMenuOptions(int x, int y) {
    archUpdateMenu(0);
    showPopupMenu(hMenuOptions, x, y);
}

void archShowMenuTools(int x, int y) {
    showPopupMenu(hMenuTools, x, y);
}

int menuCommand(Properties* pProperties, int command) 
{
    int i;
    int h;

    // Parse Cart Menu Items
    for (i = 0; i < 2; i++) {
        int cmd = command - i * ID_FILE_CART_OFFSET;
        
#ifndef NO_FILE_HISTORY
        if (appConfigGetInt("filehistory", 1) != 0) {
            h = cmd - ID_FILE_CART_HISTORY;
            if (h >= 0 && h < MAX_HISTORY) {
                insertCartridge(pProperties, i, pProperties->filehistory.cartridge[i][h], NULL, pProperties->filehistory.cartridgeType[i][h], 0);
                return 1;
            }
        }
#endif

        switch (cmd) {
        case ID_FILE_CART_EXTRAM16KB:
            insertCartridge(pProperties, i, CARTNAME_EXTRAM16KB, NULL, ROM_EXTRAM16KB, 0);
            return 1;
        case ID_FILE_CART_EXTRAM32KB:
            insertCartridge(pProperties, i, CARTNAME_EXTRAM32KB, NULL, ROM_EXTRAM32KB, 0);
            return 1;
        case ID_FILE_CART_EXTRAM48KB:
            insertCartridge(pProperties, i, CARTNAME_EXTRAM48KB, NULL, ROM_EXTRAM48KB, 0);
            return 1;
        case ID_FILE_CART_EXTRAM64KB:
            insertCartridge(pProperties, i, CARTNAME_EXTRAM64KB, NULL, ROM_EXTRAM64KB, 0);
            return 1;
        case ID_FILE_CART_EXTRAM512KB:
            insertCartridge(pProperties, i, CARTNAME_EXTRAM512KB, NULL, ROM_EXTRAM512KB, 0);
            return 1;
        case ID_FILE_CART_EXTRAM1MB:
            insertCartridge(pProperties, i, CARTNAME_EXTRAM1MB, NULL, ROM_EXTRAM1MB, 0);
            return 1;
        case ID_FILE_CART_EXTRAM2MB:
            insertCartridge(pProperties, i, CARTNAME_EXTRAM2MB, NULL, ROM_EXTRAM2MB, 0);
            return 1;
        case ID_FILE_CART_EXTRAM4MB:
            insertCartridge(pProperties, i, CARTNAME_EXTRAM4MB, NULL, ROM_EXTRAM4MB, 0);
            return 1;
        case ID_FILE_CART_GAMEREADER: {
            /* Once insertCartridge has run it is too late to refuse. */
            int grState;
            int grWanted = 1;
            int grRunning = emulatorGetState() == EMU_RUNNING;
            int j;

            for (j = 0; j < PROP_MAX_CARTS; j++) {
                if (j != i && pProperties->media.carts[j].fileName[0] &&
                    pProperties->media.carts[j].type == ROM_GAMEREADER) grWanted++;
            }

            if (grRunning) emulatorSuspend();
            grState = gameReaderAvailability(grWanted);
            if (grRunning) emulatorResume();
            if (grState != GAMEREADER_AVAILABLE) {
                archShowGameReaderUnavailableDialog(grState, i);
                return 1;
            }
            insertCartridge(pProperties, i, CARTNAME_GAMEREADER, NULL, ROM_GAMEREADER, 0);
            return 1;
        }
        case ID_FILE_CART_SUNRISEIDE:
            insertCartridge(pProperties, i, CARTNAME_SUNRISEIDE, NULL, ROM_SUNRISEIDE, 0);
            return 1;
        case ID_FILE_CART_BEERIDE:
            insertCartridge(pProperties, i, CARTNAME_BEERIDE, NULL, ROM_BEERIDE, 0);
            return 1;
        case ID_FILE_CART_GIDE:
            insertCartridge(pProperties, i, CARTNAME_GIDE, NULL, ROM_GIDE, 0);
            return 1;
        case ID_FILE_CART_NMS1210:
            insertCartridge(pProperties, i, CARTNAME_NMS1210, NULL, ROM_NMS1210, 0);
            return 1;
        case ID_FILE_CART_MEGARAM128:
            insertCartridge(pProperties, i, CARTNAME_MEGARAM128, NULL, ROM_MEGARAM128, 0);
            return 1;
        case ID_FILE_CART_MEGARAM256:
            insertCartridge(pProperties, i, CARTNAME_MEGARAM256, NULL, ROM_MEGARAM256, 0);
            return 1;
        case ID_FILE_CART_MEGARAM512:
            insertCartridge(pProperties, i, CARTNAME_MEGARAM512, NULL, ROM_MEGARAM512, 0);
            return 1;
        case ID_FILE_CART_MEGARAM768:
            insertCartridge(pProperties, i, CARTNAME_MEGARAM768, NULL, ROM_MEGARAM768, 0);
            return 1;
        case ID_FILE_CART_MEGARAM2M:
            insertCartridge(pProperties, i, CARTNAME_MEGARAM2M, NULL, ROM_MEGARAM2M, 0);
            return 1;
        case ID_FILE_CART_SNATCHER:
            insertCartridge(pProperties, i, CARTNAME_SNATCHER, NULL, ROM_SNATCHER, 0);
            return 1;
        case ID_FILE_CART_SDSNATCHER:
            insertCartridge(pProperties, i, CARTNAME_SDSNATCHER, NULL, ROM_SDSNATCHER, 0);
            return 1;
        case ID_FILE_CART_SCCMIRRORED:
            insertCartridge(pProperties, i, CARTNAME_SCCMIRRORED, NULL, ROM_SCCMIRRORED, 0);
            return 1;
        case ID_FILE_CART_SCCEXPANDED:
            insertCartridge(pProperties, i, CARTNAME_SCCEXPANDED, NULL, ROM_SCCEXTENDED, 0);
            return 1;
        case ID_FILE_CART_SCC:
            insertCartridge(pProperties, i, CARTNAME_SCC, NULL, ROM_SCC, 0);
            return 1;
        case ID_FILE_CART_SCCPLUS:
            insertCartridge(pProperties, i, CARTNAME_SCCPLUS, NULL, ROM_SCCPLUS, 0);
            return 1;
        case ID_FILE_CART_Y8960:
            insertCartridge(pProperties, i, CARTNAME_Y8960, NULL, ROM_Y8960, 0);
            return 1;
        case ID_FILE_CART_JOYREXPSG:
            insertCartridge(pProperties, i, CARTNAME_JOYREXPSG, NULL, ROM_JOYREXPSG, 0);
            return 1;
        case ID_FILE_CART_MAKOTO:
            insertCartridge(pProperties, i, CARTNAME_MAKOTO, NULL, ROM_MAKOTO, 0);
            return 1;
        case ID_FILE_CART_MOONSOUND:
            insertCartridge(pProperties, i, CARTNAME_MOONSOUND, NULL, ROM_MOONSOUND, 0);
            return 1;
        case ID_FILE_CART_MSXAUDIO:
            insertCartridge(pProperties, i, CARTNAME_MSXAUDIO, NULL, ROM_MSXAUDIO, 0);
            return 1;
        case ID_FILE_CART_SFG01:
            insertCartridge(pProperties, i, CARTNAME_SFG01, NULL, ROM_YAMAHASFG01, 0);
            return 1;
        case ID_FILE_CART_SFG05:
            insertCartridge(pProperties, i, CARTNAME_SFG05, NULL, ROM_YAMAHASFG05, 0);
            return 1;
        case ID_FILE_CART_FMPAC:
            insertCartridge(pProperties, i, CARTNAME_FMPAC, NULL, ROM_FMPAC, 0);
            return 1;
        case ID_FILE_CART_PAC:            
            insertCartridge(pProperties, i, CARTNAME_PAC, NULL, ROM_PAC, 0);
            return 1;
        case ID_FILE_CART_SONYHBI55:            
            insertCartridge(pProperties, i, CARTNAME_SONYHBI55, NULL, ROM_SONYHBI55, 0);
            return 1;
        case ID_FILE_CART_MEGASCSI128:
            insertCartridge(pProperties, i, CARTNAME_MEGASCSI128, NULL, SRAM_MEGASCSI128, 0);
            return 1;
        case ID_FILE_CART_MEGASCSI256:
            insertCartridge(pProperties, i, CARTNAME_MEGASCSI256, NULL, SRAM_MEGASCSI256, 0);
            return 1;
        case ID_FILE_CART_MEGASCSI512:
            insertCartridge(pProperties, i, CARTNAME_MEGASCSI512, NULL, SRAM_MEGASCSI512, 0);
            return 1;
        case ID_FILE_CART_MEGASCSI1MB:
            insertCartridge(pProperties, i, CARTNAME_MEGASCSI1MB, NULL, SRAM_MEGASCSI1MB, 0);
            return 1;
        case ID_FILE_CART_ESERAM128:
            insertCartridge(pProperties, i, CARTNAME_ESERAM128, NULL, SRAM_ESERAM128, 0);
            return 1;
        case ID_FILE_CART_ESERAM256:
            insertCartridge(pProperties, i, CARTNAME_ESERAM256, NULL, SRAM_ESERAM256, 0);
            return 1;
        case ID_FILE_CART_ESERAM512:
            insertCartridge(pProperties, i, CARTNAME_ESERAM512, NULL, SRAM_ESERAM512, 0);
            return 1;
        case ID_FILE_CART_ESERAM1MB:
            insertCartridge(pProperties, i, CARTNAME_ESERAM1MB, NULL, SRAM_ESERAM1MB, 0);
            return 1;
        case ID_FILE_CART_NOWINDDOS1:
            insertCartridge(pProperties, i, CARTNAME_NOWINDDOS1, NULL, ROM_NOWIND, 0);
            return 1;
        case ID_FILE_CART_NOWINDDOS2:
            insertCartridge(pProperties, i, CARTNAME_NOWINDDOS2, NULL, ROM_NOWIND, 0);
            return 1;
        case ID_FILE_CART_MEGAFLASHROMSCC:
            insertCartridge(pProperties, i, CARTNAME_MEGAFLSHSCC, NULL, ROM_MEGAFLSHSCC, 0);
            return 1;
        case ID_FILE_CART_MEGAFLSHSCCPLUS:
            insertCartridge(pProperties, i, CARTNAME_MEGAFLSHSCCPLUS, NULL, ROM_MEGAFLSHSCCPLUS, 0);
            return 1;
        case ID_FILE_CART_MEGAFLSHSCCPLUS_SD:
            insertCartridge(pProperties, i, CARTNAME_MEGAFLSHSCCPLUS_SD, NULL, ROM_MEGAFLSHSCCPLUS_SD, 0);
            return 1;
        case ID_FILE_CART_ROOKIEDRIVE:
            insertCartridge(pProperties, i, CARTNAME_ROOKIEDRIVE, NULL, ROM_ROOKIEDRIVE, 0);
            return 1;
        case ID_FILE_CART_SMXWIFI:
            insertCartridge(pProperties, i, CARTNAME_SMXWIFI, NULL, ROM_SMXWIFI, 0);
            return 1;
        case ID_FILE_CART_GFX9000:
            insertCartridge(pProperties, i, CARTNAME_GFX9000, NULL, ROM_GFX9000, 0);
            return 1;
        case ID_FILE_CART_VIDEO9000:
            insertCartridge(pProperties, i, CARTNAME_VIDEO9000, NULL, ROM_VIDEO9000, 0);
            return 1;
        case ID_FILE_CART_V9968CART:
            insertCartridge(pProperties, i, CARTNAME_V9968CART, NULL, ROM_V9968CART, 0);
            return 1;
        case ID_FILE_CART_ASCII16X:
            insertCartridge(pProperties, i, CARTNAME_ASCII16X, NULL, ROM_ASCII16X, 0);
            return 1;
        case ID_FILE_CART_YAMANOOTO:
            insertCartridge(pProperties, i, CARTNAME_YAMANOOTO, NULL, ROM_YAMANOOTO, 0);
            return 1;
        case ID_FILE_CART_FLASHROMSCC:
            insertCartridge(pProperties, i, CARTNAME_FLASHROMSCC, NULL, ROM_FLASHROMSCC, 0);
            return 1;
        case ID_FILE_CART_WAVESCSI128:
            insertCartridge(pProperties, i, CARTNAME_WAVESCSI128, NULL, SRAM_WAVESCSI128, 0);
            return 1;
        case ID_FILE_CART_WAVESCSI256:
            insertCartridge(pProperties, i, CARTNAME_WAVESCSI256, NULL, SRAM_WAVESCSI256, 0);
            return 1;
        case ID_FILE_CART_WAVESCSI512:
            insertCartridge(pProperties, i, CARTNAME_WAVESCSI512, NULL, SRAM_WAVESCSI512, 0);
            return 1;
        case ID_FILE_CART_WAVESCSI1MB:
            insertCartridge(pProperties, i, CARTNAME_WAVESCSI1MB, NULL, SRAM_WAVESCSI1MB, 0);
            return 1;
        case ID_FILE_CART_ESESCC128:
            insertCartridge(pProperties, i, CARTNAME_ESESCC128, NULL, SRAM_ESESCC128, 0);
            return 1;
        case ID_FILE_CART_ESESCC256:
            insertCartridge(pProperties, i, CARTNAME_ESESCC256, NULL, SRAM_ESESCC256, 0);
            return 1;
        case ID_FILE_CART_ESESCC512:
            insertCartridge(pProperties, i, CARTNAME_ESESCC512, NULL, SRAM_ESESCC512, 0);
            return 1;
        case ID_FILE_CART_GOUDASCSI:
            insertCartridge(pProperties, i, CARTNAME_GOUDASCSI, NULL, ROM_GOUDASCSI, 0);
            return 1;
        case ID_FILE_CART_INSERT:       
            actionCartInsert(i);            
            return 0;
        case ID_FILE_CART_REMOVE:   
            actionCartRemove(i);          
            return 0;
        case ID_FILE_CART_AUTORESET:    
            actionToggleCartAutoReset();
            return 0;
        }
    }

#ifndef NO_FILE_HISTORY
    /* Zip-inner history click: dispatch by inner ID range. */
    if (appConfigGetInt("filehistory", 1) != 0) {
        int innerCmd = command - ID_FILE_DISK_HISTORYINNER;
        if (innerCmd >= 0 && innerCmd < 2 * ID_FILE_DISK_HISTORYINNER_DRIVE) {
            int innerDrive = innerCmd / ID_FILE_DISK_HISTORYINNER_DRIVE;
            int innerLocal = innerCmd % ID_FILE_DISK_HISTORYINNER_DRIVE;
            int historyIdx = innerLocal / MAX_INNER_DSK_PER_ZIP;
            int dskIdx     = innerLocal % MAX_INNER_DSK_PER_ZIP;
            if (innerDrive >= 0 && innerDrive < 2 &&
                historyIdx >= 0 && historyIdx < MAX_HISTORY) {
                const char* zipPath = pProperties->filehistory.diskdrive[innerDrive][historyIdx];
                if (*zipPath) {
                    char innerNames[MAX_INNER_DSK_PER_ZIP][256];
                    int innerCount = 0;
                    zipListDiskImages(zipPath, innerNames, &innerCount);
                    if (dskIdx < innerCount) {
                        insertDiskette(pProperties, innerDrive,
                                       zipPath, innerNames[dskIdx], 0);
                        return 1;
                    }
                }
            }
        }
    }
#endif

    // Parse Disk Menu Items
    for (i = 0; i < 2; i++) {
        int cmd = command - i * ID_FILE_DISK_OFFSET;
        
#ifndef NO_FILE_HISTORY
        if (appConfigGetInt("filehistory", 1) != 0) {
            h = cmd - ID_FILE_DISK_HISTORY;
            if (h >= 0 && h < MAX_HISTORY) {
                insertDisketteRecalled(pProperties, i, pProperties->filehistory.diskdrive[i][h]);
                return 1;
            }
        }
#endif

        switch (cmd) {
        case ID_FILE_DISK_INSERT:
            actionDiskInsert(i);
            return 0;
        case ID_FILE_DISK_INSERTDIR:
            actionDiskInsertDir(i); 
            return 0;
        case ID_FILE_DISK_INSERTNEW:
            actionDiskInsertNew(i);
            return 0;
        case ID_FILE_DISK_REMOVE:  
            actionDiskRemove(i);
            return 0;
        case ID_FILE_DISK_AUTOSTART:
            actionToggleDiskAutoReset();
            return 0;
        }
    }
    
#ifndef NO_FILE_HISTORY
    if (appConfigGetInt("filehistory", 1) != 0) {
        // Parse Tape Menu Items
        h = command - ID_FILE_TAPE_HISTORY;
        if (h >= 0 && h < MAX_HISTORY) {
            if (pProperties->cassette.rewindAfterInsert) tapeRewindNextInsert();
            insertCassette(pProperties, 0, pProperties->filehistory.cassette[0][h], NULL, 0);
            return 1;
        }
    }
#endif

    // Parse Harddisk Menu Items
    for (i = 0; i < ID_HARDDISK_COUNT; i++) {
        int cmd = command - i * ID_HARDDISK_OFFSET;
        
#ifndef NO_FILE_HISTORY
        if (appConfigGetInt("filehistory", 1) != 0) {
            h = command - ID_HARDDISK_HISTORY;
            if (h >= 0 && h < MAX_HISTORY) {
                return 1;   
            }
        }
#endif
        switch (cmd) {
        case ID_HARDDISK_INSERT: 
            actionHarddiskInsert(i); 
            return 0;
        case ID_HARDDISK_INSERTCDROM:
            actionHarddiskInsertCdrom(i); 
            return 0;
        case ID_HARDDISK_INSERTNEW:
            actionHarddiskInsertNew(i); 
            return 0;
        case ID_HARDDISK_INSERTPHYSICAL:
            physicalDiskInsert(i);
            return 0;
        case ID_HARDDISK_INSERTDIR:
            actionHarddiskInsertDir(i);
            return 0;
        case ID_HARDDISK_REMOVE:
            actionHarddiskRemove(i);
            return 0;
        case ID_NOWINDHD_INSERT:
            pProperties->media.disks[i].type = 1;
            actionHarddiskInsert(i); 
            return 0;
        case ID_NOWINDDD_INSERT:
            pProperties->media.disks[i].type = 0;
            actionHarddiskInsert(i); 
            return 0;

        }
        
    }

    switch (command) {
    case ID_FILE_TAPE_POSITION:             actionCasSetPosition();         return 0;
    case ID_FILE_TAPE_REWIND:               actionCasRewind();              return 0;
    case ID_FILE_TAPE_INSERT:               actionCasInsert();              return 0;
    case ID_FILE_TAPE_INSERTNEW:            actionCasInsertNew();           return 0;
    case ID_FILE_TAPE_REMOVE:               actionCasRemove();              return 0;
    case ID_FILE_TAPE_READONLY:             actionCasToggleReadonly();      return 0;
    case ID_FILE_TAPE_AUTOREWNIND:          actionToggleCasAutoRewind();    return 0;
    case ID_FILE_TAPE_SAVEMONITOR:          actionToggleCasSaveMonitor();   return 0;
    case ID_FILE_TAPE_SAVE:                 actionCasSave();                return 0;
    case ID_HARDDISK_REMOVEALL:             actionHarddiskRemoveAll();      return 0;
    }

    // Parse other Menu Items

    i = command - ID_TOOLPLUGINS;
    if (i >= 0 && i < 50) {
        toolInfoShowTool(toolInfoGet(i));
        archUpdateMenu(0);
    }

    
    i = command - ID_VIDEO_CONNECTORS;
    if (i >= 0 && i < 16) {
        int suspended = emulatorSuspend();

        if (videoManagerGetActive() == i) {
            videoManagerSetActive(-1);
        }
        else {
            videoManagerSetActive(i);
        }
        if (suspended) emulatorResume();
        return 1;
    }

    i = command - ID_VIDEOIN_CONNECTORS;
    if (i >= 0 && i < 16) {
        videoInSetActive(i);
        return 1;
    }
    
    if (command == ID_ETH_ACCEPT_OTHERS) {
        pProperties->ports.Eth.acceptOtherDevices = !pProperties->ports.Eth.acceptOtherDevices;
        return 1;
    }
    i = command - ID_ETH_INTERFACE;
    if (i >= 0 && i < 16) {
        ethIfSetActive(i);
        return 1;
    }
    

    i = command - ID_CTRLPORT1_BASE;
    if (i >= 0 && i < 16) {
        int suspended = emulatorSuspend();

        joystickPortSetType(0, i);
        if (suspended) emulatorResume();
        return 1;
    }

    i = command - ID_CTRLPORT2_BASE;
    if (i >= 0 && i < 16) {
        int suspended = emulatorSuspend();

        joystickPortSetType(1, i);
        if (suspended) emulatorResume();
        return 1;
    }

    switch (command) {
    case ID_NOWIND_ENABLEDOS2:
        pProperties->nowind.enableDos2 = !pProperties->nowind.enableDos2;
        return 1;
    case ID_NOWIND_ENABLEPHANTOMDRIVES:
        pProperties->nowind.enablePhantomDrives = !pProperties->nowind.enablePhantomDrives;
        return 1;
    case ID_NOWIND_ENABLEOTHERDISKROMS:
        pProperties->nowind.enableOtherDiskRoms = !pProperties->nowind.enableOtherDiskRoms;
        return 1;
    case ID_VIDEO_AUTODETECT:
        pProperties->video.detectActiveMonitor = !pProperties->video.detectActiveMonitor;
        boardSetVideoAutodetect(pProperties->video.detectActiveMonitor);
        return 1;
    case ID_FILE_PTRSCR:                    actionScreenCapture();          return 0;
    case ID_FILE_RECORD_VIDEO_START:        actionRecordVideoStart();       return 0;
    case ID_FILE_RECORD_VIDEO_STOP:         actionRecordVideoStop();        return 0;
    case ID_FILE_SAVE:                      actionSaveState();              return 0;
    case ID_FILE_LOAD:                      actionLoadState();              return 0;
    case ID_FILE_QSAVE:                     actionQuickSaveState();         return 0;
    case ID_FILE_QLOAD:                     actionQuickLoadState();         return 0;
    case ID_FILE_LOGWAV:                    actionToggleWaveCapture();      return 0;
    case ID_FILE_VIDEOCAPLOAD:              actionVideoCaptureLoad();       return 0;
    case ID_FILE_VIDEOCAPPLAY:              actionVideoCapturePlay();       return 0;
    case ID_FILE_VIDEOCAPREC:               actionVideoCaptureRec();        return 0;
    case ID_FILE_VIDEOCAPSTOP:              actionVideoCaptureStop();       return 0;
    case ID_FILE_VIDEOCAPSAVE:              actionVideoCaptureSave();       return 0;
    case ID_FILE_EXIT:                      actionQuit();                   return 0;
    case ID_SIZE_X1:                        actionWindowSize1x();           return 0;
    case ID_SIZE_X2:                        actionWindowSize2x();           return 0;
    case ID_SIZE_X3:                        actionWindowSize3x();           return 0;
    case ID_SIZE_X4:                        actionWindowSize4x();           return 0;
    case ID_SIZE_X5:                        actionWindowSize5x();           return 0;
    case ID_SIZE_X6:                        actionWindowSize6x();           return 0;
    case ID_SIZE_X7:                        actionWindowSize7x();           return 0;
    case ID_SIZE_X8:                        actionWindowSize8x();           return 0;
    case ID_SIZE_MINIMIZED:                 actionWindowSizeMinimized();    return 0;
    case ID_SIZE_FULLSCREEN:                actionWindowSizeFullscreen();   return 0;
    case ID_RUN_RUN:                        actionEmuRunPause();            return 0;
    case ID_RUN_STOP:                       actionEmuStop();                return 0;
    case ID_RUN_RESET:                      actionEmuResetHard();           return 0;
    case ID_RUN_SOFTRESET:                  actionEmuResetSoft();           return 0;
    case ID_RUN_CLEANRESET:                 actionEmuResetClean();          return 0;
    case ID_FILE_PRINTER_FORMFEED:          actionPrinterForceFormFeed();   return 0;
    case ID_OPTIONS_EMULATION:              actionPropShowEmulation();      return 0;
    case ID_OPTIONS_VIDEO:                  actionPropShowVideo();          return 0;
    case ID_OPTIONS_AUDIO:                  actionPropShowAudio();          return 0;
    case ID_OPTIONS_MIDI:                   actionPropShowMidi();           return 0;
    case ID_OPTIONS_SETTINGS:               actionPropShowSettings();       return 0;
    case ID_OPTIONS_DISK:                   actionPropShowDisk();           return 0;
    case ID_OPTIONS_APEARANCE:              actionPropShowApearance();      return 0;
    case ID_OPTIONS_CAPTURE:                actionPropShowCapture();        return 0;
    case ID_OPTIONS_PORTS:                  actionPropShowPorts();          return 0;
    case ID_OPTIONS_EFFECTS:				actionPropShowEffects();        return 0;
    case ID_OPTIONS_LANGUAGE:               actionOptionsShowLanguage();    return 0;
    case ID_TOOLS_MACHINEEDITOR:            actionToolsShowMachineEditor(); return 0;
    case ID_TOOLS_SHORTCUTSEDITOR:          actionToolsShowShorcutEditor(); return 0;
    case ID_TOOLS_KEYBOARDEDITOR:           actionToolsShowKeyboardEditor();return 0;
    case ID_TOOLS_MIXER:                    actionToolsShowMixer();         return 0;
    case ID_TOOLS_MIXER_DETAILED:           detailedMixerShow();            return 0;
    case ID_TOOLS_AUDIO_VIEWER:             audioViewerShow();              return 0;
    case ID_TOOLS_VDP_VIEWER:               vdpViewerShow();                return 0;
    case ID_TOOLS_CONTROL_DECK:
        if (controlDeckIsOpen()) controlDeckClose();
        else                     controlDeckShow();
        return 0;
    case ID_TOOLS_LOADMEMORY:               showLoadMemoryDlg(getMainHwnd()); return 0;
    case ID_TOOLS_AGENT_OFF:
        setAgentControl(pProperties, CTRL_GATE_OFF);
        return 1;
    case ID_TOOLS_AGENT_READONLY:
        setAgentControl(pProperties, CTRL_GATE_READONLY);
        return 1;
    case ID_TOOLS_AGENT_FULL:
        setAgentControl(pProperties, CTRL_GATE_FULL);
        return 1;
    case ID_TOOLS_AGENT_ACTIVITY:
        activityPanelShow();
        return 0;
    case ID_HELP_HELP:                      actionHelpShowHelp();           return 0;
    case ID_HELP_ABOUT:                     actionHelpShowAbout();          return 0;
    }
    return 0;
}

void menuPostRunCommand(MenuRunCommand command)
{
    static const int ids[] = { ID_RUN_RUN, ID_RUN_STOP, ID_RUN_RESET, ID_RUN_SOFTRESET, ID_RUN_CLEANRESET };
    if ((unsigned)command < sizeof(ids) / sizeof(ids[0])) {
        PostMessage(getMainHwnd(), WM_COMMAND, MAKEWPARAM(ids[command], 0), 0);
    }
}