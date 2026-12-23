/*****************************************************************************
** $Source: /cvsroot/bluemsx/blueMSX/Src/Emulator/CommandLine.c,v $
**
** $Revision: 1.35 $
**
** $Date: 2008/08/31 06:13:13 $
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
#include "CommandLine.h"
#include "RomTypeList.h"
#include "TokenExtract.h"
#include "IsFileExtension.h"
#include "MediaDb.h"
#include "ziphelper.h"
#include "Machine.h"
#include "Casette.h"
#include "Disk.h"
#include "FileHistory.h"
#include "LaunchFile.h"
#include "Emulator.h"
#include "Actions.h"
#include "StrcmpNoCase.h"
#include "AppConfig.h"
#include "ArchDialog.h"
#include "ArchFile.h"
#include "SaveState.h"
#include "GameReader.h"
#include "DiskFormat.h"
#include "Language.h"
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#if defined(_WIN32) || defined(WIN32)
#include <windows.h>
#endif

/* The SRAM cartridges (MEGA-SCSI, ESE-RAM, ESE-SCC, WAVE-SCSI) are only ever
** named by their short string, so match on that as well. */
static RomType romTypeFromShortString(const char* name) {
    int i;

    for (i = ROM_STANDARD; i <= ROM_MAXROMID; i++) {
        const char* shortName = romTypeToShortString((RomType)i);
        if (shortName != NULL && strcmpnocase(shortName, "UNKNOWN") != 0 &&
            strcmpnocase(shortName, name) == 0) {
            return (RomType)i;
        }
    }

    return ROM_UNKNOWN;
}

static RomType romNameToType(char* name) {
    RomType romType = ROM_UNKNOWN;

    if (name == NULL) {
        return ROM_UNKNOWN;
    }

    romType = mediaDbStringToType(name);

    if (romType == ROM_UNKNOWN) {
        romType = romTypeFromShortString(name);
    }

    if (romType == ROM_UNKNOWN) {
        romType = atoi(name);
        if (romType < ROM_STANDARD || romType > ROM_MAXROMID) {
            romType = ROM_UNKNOWN;
        }
    }

    return romType;
}

static int isRomFileType(char* filename, char* inZip) {
    inZip[0] = 0;

    if (isFileExtension(filename, ".zip")) {
        int count;
        char* fileList;

        fileList = zipGetFileList(filename, ".rom", &count);
        if (fileList) {
            strcpy(inZip, fileList);
            free(fileList);
            return 1;
        }

        fileList = zipGetFileList(filename, ".ri", &count);
        if (fileList) {
            strcpy(inZip, fileList);
            free(fileList);
            return 1;
        }

        fileList = zipGetFileList(filename, ".mx1", &count);
        if (fileList) {
            strcpy(inZip, fileList);
            free(fileList);
            return 1;
        }

        fileList = zipGetFileList(filename, ".mx2", &count);
        if (fileList) {
            strcpy(inZip, fileList);
            free(fileList);
            return 1;
        }

        fileList = zipGetFileList(filename, ".sms", &count);
        if (fileList) {
            strcpy(inZip, fileList);
            free(fileList);
            return 1;
        }

        fileList = zipGetFileList(filename, ".col", &count);
        if (fileList) {
            strcpy(inZip, fileList);
            free(fileList);
            return 1;
        }

        fileList = zipGetFileList(filename, ".sg", &count);
        if (fileList) {
            strcpy(inZip, fileList);
            free(fileList);
            return 1;
        }

        fileList = zipGetFileList(filename, ".sc", &count);
        if (fileList) {
            strcpy(inZip, fileList);
            free(fileList);
            return 1;
        }

        return 0;
    }

    return isFileExtension(filename, ".rom") ||
           isFileExtension(filename, ".ri")  ||
           isFileExtension(filename, ".mx1") ||
           isFileExtension(filename, ".mx2") ||
           isFileExtension(filename, ".sms") ||
           isFileExtension(filename, ".col") ||
           isFileExtension(filename, ".sg") ||
           isFileExtension(filename, ".sc");
}

/* /rom1 and /rom2 take a file of any extension, its mapper guessed from the
** contents unless /romtype1 or /romtype2 names one; a zip still has to hold
** an entry with a ROM extension. */
static int isRomArgument(char* filename, char* inZip) {
    if (isFileExtension(filename, ".zip")) {
        return isRomFileType(filename, inZip);
    }
    inZip[0] = 0;
    return 1;
}

static int isDskFileType(char* filename, char* inZip) {
    inZip[0] = 0;

    if (isFileExtension(filename, ".zip")) {
        int count;
        char* fileList;

        fileList = zipGetFileList(filename, ".dsk", &count);
        if (fileList) {
            strcpy(inZip, fileList);
            free(fileList);
            return 1;
        }

        fileList = zipGetFileList(filename, ".di1", &count);
        if (fileList) {
            strcpy(inZip, fileList);
            free(fileList);
            return 1;
        }

        fileList = zipGetFileList(filename, ".di2", &count);
        if (fileList) {
            strcpy(inZip, fileList);
            free(fileList);
            return 1;
        }

        fileList = zipGetFileList(filename, ".360", &count);
        if (fileList) {
            strcpy(inZip, fileList);
            free(fileList);
            return 1;
        }

        fileList = zipGetFileList(filename, ".720", &count);
        if (fileList) {
            strcpy(inZip, fileList);
            free(fileList);
            return 1;
        }

        fileList = zipGetFileList(filename, ".sf7", &count);
        if (fileList) {
            strcpy(inZip, fileList);
            free(fileList);
            return 1;
        }

        return 0;
    }

    return isFileExtension(filename, ".dsk") ||
           isFileExtension(filename, ".di1") ||
           isFileExtension(filename, ".di2") ||
           isFileExtension(filename, ".360") ||
           isFileExtension(filename, ".720") ||
           isFileExtension(filename, ".Sf7");
}

static int isCasFileType(char* filename, char* inZip) {
    inZip[0] = 0;

    if (isFileExtension(filename, ".zip")) {
        int count;
        char* fileList;

        fileList = zipGetFileList(filename, ".cas", &count);
        if (fileList == NULL) {
            fileList = zipGetFileList(filename, ".tsx", &count);
        }
        if (fileList == NULL) {
            fileList = zipGetFileList(filename, ".wav", &count);
        }
        if (fileList) {
            strcpy(inZip, fileList);
            free(fileList);
            return 1;
        }
        return 0;
    }

    return isFileExtension(filename, ".cas") || isFileExtension(filename, ".tsx") ||
           isFileExtension(filename, ".wav");
}

/* A directory named like a zip file is left to the zip handling, which refuses it. */
static int isDirPath(const char* path) {
    return !isFileExtension(path, ".zip") && diskIsDirPath(path);
}

/* Drops the separators after a directory name, but not the one that names a root. */
static void trimDirPath(char* path) {
    size_t len = strlen(path);

    while (len > 1 && (path[len - 1] == '\\' || path[len - 1] == '/') && path[len - 2] != ':') {
        path[--len] = 0;
    }
}

/* The working directory changes later on, so a directory is kept by its full
** path; path holds PROP_MAXPATH bytes. Zero when it cannot be made. */
static int makeFullDirPath(char* path) {
#if defined(_WIN32) || defined(WIN32)
    wchar_t given[1024];
    wchar_t full[1024];
    char utf8[PROP_MAXPATH];
    DWORD length;

    if (MultiByteToWideChar(CP_UTF8, 0, path, -1, given, 1024) == 0) {
        return 0;
    }
    length = GetFullPathNameW(given, 1024, full, NULL);
    if (length == 0 || length >= 1024 ||
        WideCharToMultiByte(CP_UTF8, 0, full, -1, utf8, sizeof(utf8), NULL, NULL) == 0) {
        return 0;
    }
    trimDirPath(utf8);
    strcpy(path, utf8);
#endif
    return 1;
}

static int dirFormatFromName(const char* name) {
    if (strlen(name) > 8) return 0;
    if (strcmpnocase(name, "msxdos1") == 0) return DiskFormatMsxDos1;
    if (strcmpnocase(name, "msxdos2") == 0) return DiskFormatMsxDos2;
    if (strcmpnocase(name, "nextor")  == 0) return DiskFormatNextor;
    return 0;
}

int emuNormalizeOneArg(const char* cmdLine, char* out, int outSize) {
    const char* rest;
    int len;

    if (outSize < 3 || 0 != strncmp(cmdLine, "/onearg ", 8)) {
        return 0;
    }

    rest = cmdLine + 8;
    while (*rest == ' ' || *rest == '\t') rest++;

    len = (int)strlen(rest);
    if (len > outSize - 3) {
        len = outSize - 3;
    }
    memcpy(out, rest, len);
    out[len] = 0;

    while (len > 0 && (out[len - 1] == ' ' || out[len - 1] == '\t'
                    || out[len - 1] == '\r' || out[len - 1] == '\n')) {
        out[--len] = 0;
    }

    /* The shell hands over "%1" already quoted and a typed path bare, so strip
    ** whatever is there before putting exactly one pair back on. */
    if (len >= 2 && out[0] == '\"' && out[len - 1] == '\"') {
        memmove(out, out + 1, len - 2);
        len -= 2;
        out[len] = 0;
    }

    memmove(out + 1, out, len + 1);
    out[0] = '\"';
    out[len + 1] = '\"';
    out[len + 2] = 0;

    return 1;
}

int emuArgMatches(const char* arg, const char* value) {
    if (arg[0] != '/' && arg[0] != '-') {
        return 0;
    }

    /* The GNU style --name counts too, so the habit from other tools does not
    ** turn an option into an unknown one. */
    if (arg[0] == '-' && arg[1] == '-') {
        arg++;
    }

    return strcmpnocase(arg + 1, value) == 0;
}

/* extractToken hands back up to 511 characters and the fields it is copied
** into are no larger, so an overlong argument has to truncate here. */
static void copyArg(char* dest, int destSize, const char* src) {
    int len = (int)strlen(src);
    if (len > destSize - 1) {
        len = destSize - 1;
    }
    memcpy(dest, src, len);
    dest[len] = 0;
}

/* One entry per option. value is the placeholder for the token that has to
** follow, and group heads the run of entries that behave alike. */
typedef struct {
    const char* name;
    const char* value;
    const char* help;
    const char* group;
} CmdLineOption;

static const CmdLineOption cmdLineOptions[] = {
    { "help",          NULL,      "Show this list and exit",
      "Show information and exit. The emulator does not start:"                       },
    { "h",             NULL,      NULL                                               },
    { "?",             NULL,      NULL                                               },
    { "listmachines",  NULL,      "List the machines that can be booted"             },
    { "listthemes",    NULL,      "List the themes that can be chosen"               },
    { "listspecials",  NULL,      "List the built-in cartridges"                     },
    { "listromtypes",  NULL,      "List the mappers for a cartridge image"         },
    { "rom1",          "<file>",  "Insert a cartridge image in slot 1",
      "Load media at start. What is loaded is recorded in the history file,\r\n"
      "  the same as when it is chosen from the menu:"                                 },
    { "romtype1",      "<type>",  "Mapper of the /rom1 file; see /listromtypes"      },
    { "rom1zip",       "<name>",  "File inside the /rom1 zip, if it holds several"   },
    { "special1",      "<name>",  "Built-in cartridge in slot 1; see /listspecials"  },
    { "rom2",          "<file>",  "Insert a cartridge image in slot 2"               },
    { "romtype2",      "<type>",  "Mapper of the /rom2 file; see /listromtypes"      },
    { "rom2zip",       "<name>",  "File inside the /rom2 zip, if it holds several"   },
    { "special2",      "<name>",  "Built-in cartridge in slot 2; see /listspecials"  },
    { "diskA",         "<file>",  "Insert a diskette image or a directory in drive A" },
    { "diskAzip",      "<name>",  "File inside the /diskA zip, if it holds several"  },
    { "diskAformat",   "<format>", "/diskA directory format: msxdos1 msxdos2 nextor" },
    { "diskAwriteback", NULL,     "With /hidden, write the MSX's /diskA changes"     },
    { "diskB",         "<file>",  "Insert a diskette image or a directory in drive B" },
    { "diskBzip",      "<name>",  "File inside the /diskB zip, if it holds several"  },
    { "diskBformat",   "<format>", "/diskB directory format: msxdos1 msxdos2 nextor" },
    { "diskBwriteback", NULL,     "With /hidden, write the MSX's /diskB changes"     },
    { "cas",           "<file>",  "Insert a cassette image"                          },
    { "caszip",        "<name>",  "File inside the /cas zip, if it holds several"    },
    { "hd1",           "<file>",  "Image or directory for the first hard disk drive" },
    { "hd1format",     "<format>", "/hd1 directory format; as /diskAformat"          },
    { "hd1writeback",  NULL,      "With /hidden, write the MSX's /hd1 changes"       },
    { "hd2",           "<file>",  "Image or directory for the second hard disk drive" },
    { "hd2format",     "<format>", "/hd2 directory format; as /diskAformat"          },
    { "hd2writeback",  NULL,      "With /hidden, write the MSX's /hd2 changes"       },
    { "ide1primary",   "<file>",  "Old name of /hd1"                                 },
    { "ide1secondary", "<file>",  "Old name of /hd2"                                 },
    { "state",         "<file>",  "Resume from a saved state instead of booting"     },
    { "scc",           NULL,      "Insert an SCC cartridge in a free slot"           },
    { "sccplus",       NULL,      "Insert an SCC-I cartridge in a free slot"         },
    { "fmpac",         NULL,      "Insert an FM-PAC cartridge in a free slot"        },
    { "pac",           NULL,      "Insert a PAC cartridge in a free slot"            },
    { "extram",        "<kB>",    "External RAM: 16 32 48 64 512 1024 2048 4096"     },
    /* No help text: the shell writes this one, nobody types it. */
    { "onearg",        "<file>",  NULL                                               },
    { "machine",       "<name>",  "Machine to boot; see /listmachines",
      "Override a setting for this run only. Not written to the settings\r\n"
      "  file unless you save the settings from the settings dialog:"                 },
    { "theme",         "<name>",  "Theme to start with; see /listthemes (None: the screen only)" },
    { "language",      "<name>",  "Language to start with"                           },
    { "fullscreen",    NULL,      "Start in full screen"                             },
    { "nofullscreen",  NULL,      "Start windowed, overriding the settings file"     },
    { "windowsize",    "<1-8>",   "Window scale to start at"                         },
    { "windowpos",     "<x,y>",   "Position of the top left corner of the window"    },
    { "menu",          "<always|hover|hidden>",
                                  "Menu bar of the None theme in a window"           },
    { "speed",         "<pct>",   "Emulation speed, 10 to 1000 percent of normal"    },
    { "vdpspeed",      "<pct>",   "VDP command engine timing, 0 to 100 percent"      },
    { "mute",          NULL,      "Start with the sound muted"                       },
    { "hidden",        NULL,      "Run without a window, sound or dialogs"           },
    { "topmost",       NULL,      "Keep the window above other windows"              },
    { "title",         "<text>",  "Window caption to show instead of the usual one"  },
    { "msxmusic",      "<on|off>","Enable or disable MSX-MUSIC (YM2413)"             },
    { "msxaudio",      "<on|off>","Enable or disable MSX-AUDIO (Y8950)"              },
    { "moonsound",     "<on|off>","Enable or disable MoonSound (OPL4)"               },
    { "agentcontrol",  "<off|read|full>",
                                  "Let a debugging tool connect over the local socket" },
    { "paused",        NULL,      "Pause the machine as soon as it has started"     },
    { "exitafter",     "<frames>","Quit after that many emulated frames"            },
    { "screenshot",    "<file>",  "Write a screenshot when /exitafter quits"        },
    { "debugger",      NULL,      "Open the debugger after the emulator starts",
      "File locations and other options:"                                             },
    { "rootdir",       "<dir>",   "Directory for the settings and everything written" },
    { "machinedir",    "<dir>",   "Directory the machine definitions are read from"  },
    { "inifile",       "<file>",  "Settings file to use instead of bluemsx.ini"      },
    { "reset",         NULL,      "Reset the settings file and start with it"        },
    { "resetregs",     NULL,      "Reset the settings file and exit without starting" },
    { NULL,            NULL,      NULL                                               }
};

/* Anything that does not fit is dropped rather than truncated mid line. */
static void helpAppend(char* out, int size, const char* text) {
    int used = (int)strlen(out);

    if (used + (int)strlen(text) < size - 1) {
        strcat(out, text);
    }
}

int emuCommandLineGetHelpText(char* out, int size) {
    const CmdLineOption* opt;
    char line[256];

    if (out == NULL || size <= 0) {
        return 0;
    }

    out[0] = 0;
    helpAppend(out, size,
        "blueMSX+ command line options\r\n"
        "\r\n"
        "Usage:\r\n"
        "\r\n"
        "  blueMSX+ <file>\r\n"
        "      Open one media file. This is the form used for a double\r\n"
        "      clicked file. If an instance is already running, the file is\r\n"
        "      opened in that instance instead of starting a new one.\r\n"
        "\r\n"
        "  blueMSX+ /resetregs [/rootdir <dir>] [/inifile <file>]\r\n"
        "      Write the built in settings to the settings file and exit. No\r\n"
        "      other option is allowed, because the emulator does not start.\r\n"
        "\r\n"
        "  blueMSX+ [<option> ...]\r\n"
        "      Start the emulator with the options below. A new instance is\r\n"
        "      always started, even if one is already running.\r\n"
        "\r\n"
        "  Options may be written /name, -name or --name, in any case. /help\r\n"
        "  is also -h and /?. Quote names that contain spaces (machine, theme,\r\n"
        "  language and cartridge names do). /rootdir, /machinedir and\r\n"
        "  /inifile take a path relative to the current directory; all other\r\n"
        "  paths are relative to the install directory.\r\n"
        "\r\n"
        "  /hd1 and /hd2 are the first two drives of the hard disk interface\r\n"
        "  in cartridge slot 1, not of a built-in one. A directory path is taken\r\n"
        "  from the install directory when it is not a full one. What the MSX\r\n"
        "  changes in a directory is written to it on eject, power off and exit\r\n"
        "  after a question; files that are replaced or deleted move to\r\n"
        "  .blueMSX-trash inside it. With /hidden nothing asks: the changes\r\n"
        "  are written only to the directories whose writeback option is given\r\n"
        "  and dropped from the others.\r\n");

    for (opt = cmdLineOptions; opt->name != NULL; opt++) {
        if (opt->help == NULL) {
            continue;
        }
        if (opt->group != NULL) {
            sprintf(line, "\r\n  %s\r\n\r\n", opt->group);
            helpAppend(out, size, line);
        }
        sprintf(line, "  /%-14s %-9s %s\r\n", opt->name,
                opt->value != NULL ? opt->value : "", opt->help);
        helpAppend(out, size, line);
    }
    helpAppend(out, size, "\r\n");

    return (int)strlen(out);
}

static const CmdLineOption* findOption(const char* argument) {
    const CmdLineOption* opt;

    for (opt = cmdLineOptions; opt->name != NULL; opt++) {
        if (emuArgMatches(argument, opt->name)) {
            return opt;
        }
    }

    return NULL;
}

/* A setting the line replaced for this run only, and what the file had before. */
typedef struct {
    int*  intField;
    char* strField;
    int   savedInt;
    char  savedStr[CMDLINE_MAXOVERRIDE];
} CmdLineOverride;

/* Room for every option that can replace a setting, with margin. */
static CmdLineOverride overrides[32];
static int overrideCount = 0;

static CmdLineOverride* newOverride(void) {
    if (overrideCount >= (int)(sizeof(overrides) / sizeof(overrides[0]))) {
        return NULL;
    }
    return &overrides[overrideCount++];
}

/* The field is left alone when the override cannot be recorded, or the value
** would stay in the settings file after restore. */
void emuCommandLineOverrideInt(int* field, int value) {
    CmdLineOverride* ovr = newOverride();

    if (ovr == NULL) {
        return;
    }
    ovr->intField = field;
    ovr->strField = NULL;
    ovr->savedInt = *field;
    *field = value;
}

void emuCommandLineOverrideString(char* field, const char* previous) {
    CmdLineOverride* ovr = newOverride();

    if (ovr != NULL) {
        ovr->intField = NULL;
        ovr->strField = field;
        copyArg(ovr->savedStr, sizeof(ovr->savedStr), previous);
    }
}

void emuCommandLineRestoreOverrides(void) {
    int i;

    /* The order is reversed, because two options can land on one setting:
    ** undoing them in the order they were applied would leave the first value
    ** in place. */
    for (i = overrideCount - 1; i >= 0; i--) {
        CmdLineOverride* ovr = &overrides[i];
        if (ovr->intField != NULL) {
            *ovr->intField = ovr->savedInt;
        }
        if (ovr->strField != NULL) {
            strcpy(ovr->strField, ovr->savedStr);
        }
    }
}

void emuCommandLineDropOverrides(void) {
    overrideCount = 0;
}

int emuCommandLineSavedInt(const int* field, int* saved) {
    int i;

    /* The first one holds the value from before the command line. */
    for (i = 0; i < overrideCount; i++) {
        if (overrides[i].intField == field) {
            *saved = overrides[i].savedInt;
            return 1;
        }
    }
    return 0;
}

void emuCommandLineDropOverridesExcept(const int* keep) {
    int i;
    int kept = 0;

    for (i = 0; i < overrideCount; i++) {
        if (keep != NULL && overrides[i].intField == keep) {
            overrides[kept++] = overrides[i];
        }
    }
    overrideCount = kept;
}

static char cmdLineError[640];

static void errAppend(const char* text) {
    int len = (int)strlen(cmdLineError);
    int add = (int)strlen(text);

    if (add > (int)sizeof(cmdLineError) - 1 - len) {
        add = (int)sizeof(cmdLineError) - 1 - len;
    }
    memcpy(cmdLineError + len, text, add);
    cmdLineError[len + add] = 0;
}

/* Always returns 0 so a rejecting branch can be a single return statement. */
static int argError(const char* option, const char* reason, const char* detail) {
    cmdLineError[0] = 0;
    if (option != NULL) {
        errAppend(option);
        errAppend(": ");
    }
    errAppend(reason);
    if (detail != NULL) {
        errAppend(" ");
        errAppend(detail);
    }
    return 0;
}

/* A refusal insertCartridge has already told the user about is not told again;
** the empty message only ends the run. */
static int cartError(const char* option, const char* path) {
    if (launchFileAnswered()) {
        cmdLineError[0] = 0;
        return 0;
    }
    return argError(option, "cannot insert", path);
}

const char* emuCommandLineGetError(void) {
    return cmdLineError;
}

const char* emuFirstOtherArgument(char* cmdLine, const char* const* allowed) {
    static char offending[512];
    char* argument;
    int i;
    int j;

    for (i = 0; (argument = extractToken(cmdLine, i)) != NULL; i++) {
        const CmdLineOption* opt = findOption(argument);
        int permitted = 0;

        for (j = 0; opt != NULL && allowed[j] != NULL; j++) {
            if (emuArgMatches(argument, allowed[j])) {
                permitted = 1;
            }
        }
        if (!permitted) {
            copyArg(offending, sizeof(offending), argument);
            return offending;
        }
        if (opt->value != NULL) {
            i++;
        }
    }

    return NULL;
}

/* Whether any token after the first names a real option. A leading dash will
** not do as the test: "Aleste 2 - Gaiden.rom" is a path. */
static int lineHasOption(char* line) {
    char* argument;
    int i;

    for (i = 1; (argument = extractToken(line, i)) != NULL; i++) {
        if (findOption(argument) != NULL) {
            return 1;
        }
    }

    return 0;
}


int emuCheckHelpArgument(char* cmdLine) {
    return emuCheckFlagArgument(cmdLine, "help") ||
           emuCheckFlagArgument(cmdLine, "h") ||
           emuCheckFlagArgument(cmdLine, "?");
}

int emuCheckFlagArgument(char* cmdLine, const char* name) {
    char* argument;
    int i;

    for (i = 0; (argument = extractToken(cmdLine, i)) != NULL; i++) {
        if (emuArgMatches(argument, name)) {
            return 1;
        }
    }

    return 0;
}

char* emuCheckValueArgument(char* cmdLine, const char* name) {
    char* argument;
    int i;

    for (i = 0; (argument = extractToken(cmdLine, i)) != NULL; i++) {
        if (emuArgMatches(argument, name)) {
            return extractToken(cmdLine, i + 1);
        }
    }

    return NULL;
}

int emuCheckResetArgument(char* cmdLine) {
    int i;
    int answer = 0;
    char*   argument;

    /* The whole line is scanned rather than stopping at the first of the two:
    ** a line carrying both /reset and /resetregs means /resetregs. */
    for (i = 0; (argument = extractToken(cmdLine, i)) != NULL; i++) {
        if (emuArgMatches(argument, "reset") && answer == 0) {
            answer = 1;
        }
        if (emuArgMatches(argument, "resetregs")) {
            return 2;
        }
    }

    return answer;
}



static RomType extRamType(int kilobytes) {
    switch (kilobytes) {
    case 16:   return ROM_EXTRAM16KB;
    case 32:   return ROM_EXTRAM32KB;
    case 48:   return ROM_EXTRAM48KB;
    case 64:   return ROM_EXTRAM64KB;
    case 512:  return ROM_EXTRAM512KB;
    case 1024: return ROM_EXTRAM1MB;
    case 2048: return ROM_EXTRAM2MB;
    case 4096: return ROM_EXTRAM4MB;
    }

    return ROM_UNKNOWN;
}

static int onOffValue(const char* text) {
    if (strcmpnocase(text, "on") == 0 || strcmpnocase(text, "1") == 0 ||
        strcmpnocase(text, "yes") == 0) {
        return 1;
    }
    if (strcmpnocase(text, "off") == 0 || strcmpnocase(text, "0") == 0 ||
        strcmpnocase(text, "no") == 0) {
        return 0;
    }
    return -1;
}

static int settingError(const char* name, const char* reason) {
    char option[64];

    option[0] = '/';
    copyArg(option + 1, sizeof(option) - 1, name);
    return argError(option, reason, NULL);
}

/* The token has to be a whole signed number and nothing else. atoi cannot tell
** a written 0 from a word. */
static int parseIntToken(const char* token, int* value) {
    char* end;
    long parsed;

    if (token == NULL || token[0] == 0) {
        return 0;
    }
    errno = 0;
    parsed = strtol(token, &end, 10);
    /* errno is checked as well as the text, because strtol answers LONG_MAX
    ** for a number too big to hold. */
    if (*end != 0 || errno != 0) {
        return 0;
    }
    *value = (int)parsed;
    return 1;
}

static int rangeArgument(char* cmdLine, const char* name, int lo, int hi,
                         int* field, int scaleToLog) {
    char* argument = emuCheckValueArgument(cmdLine, name);
    int value;

    if (argument == NULL) {
        if (emuCheckFlagArgument(cmdLine, name)) {
            return settingError(name, "needs a number");
        }
        return 1;
    }

    if (!parseIntToken(argument, &value)) {
        return settingError(name, "needs a number");
    }
    if (value < lo || value > hi) {
        return settingError(name, "is out of range");
    }

    emuCommandLineOverrideInt(field, scaleToLog ? emulatorPercentToLogFrequency(value) : value);
    return 1;
}

static int chipArgument(char* cmdLine, const char* name, int* field) {
    char* argument = emuCheckValueArgument(cmdLine, name);
    int value;

    if (argument == NULL) {
        if (emuCheckFlagArgument(cmdLine, name)) {
            return settingError(name, "needs on or off");
        }
        return 1;
    }

    value = onOffValue(argument);
    if (value < 0) {
        return settingError(name, "wants on or off");
    }

    emuCommandLineOverrideInt(field, value);
    return 1;
}

static int menuBarArgument(char* cmdLine, Properties* properties) {
    char* argument = emuCheckValueArgument(cmdLine, "menu");

    if (argument == NULL) {
        if (emuCheckFlagArgument(cmdLine, "menu")) {
            return settingError("menu", "needs always, hover or hidden");
        }
        return 1;
    }

    if (strcmpnocase(argument, "always") == 0) {
        emuCommandLineOverrideInt(&properties->settings.menuBarMode, P_MENUBAR_ALWAYS);
    }
    else if (strcmpnocase(argument, "hover") == 0) {
        emuCommandLineOverrideInt(&properties->settings.menuBarMode, P_MENUBAR_HOVER);
    }
    else if (strcmpnocase(argument, "hidden") == 0) {
        emuCommandLineOverrideInt(&properties->settings.menuBarMode, P_MENUBAR_HIDDEN);
    }
    else {
        return settingError("menu", "wants always, hover or hidden");
    }
    return 1;
}

/* Only checked here; the window reads the text once it is created. */
static int titleArgument(char* cmdLine) {
    char* argument = emuCheckValueArgument(cmdLine, "title");

    if (emuCheckFlagArgument(cmdLine, "title") && (argument == NULL || argument[0] == 0)) {
        return settingError("title", "needs a text");
    }
    return 1;
}

static int agentControlArgument(char* cmdLine, Properties* properties) {
    char* argument = emuCheckValueArgument(cmdLine, "agentcontrol");

    if (argument == NULL) {
        if (emuCheckFlagArgument(cmdLine, "agentcontrol")) {
            return settingError("agentcontrol", "needs off, read or full");
        }
        return 1;
    }

    if (strcmpnocase(argument, "off") == 0) {
        emuCommandLineOverrideInt(&properties->emulation.agentControl, 0);
    }
    else if (strcmpnocase(argument, "read") == 0) {
        emuCommandLineOverrideInt(&properties->emulation.agentControl, 1);
    }
    else if (strcmpnocase(argument, "full") == 0) {
        emuCommandLineOverrideInt(&properties->emulation.agentControl, 2);
    }
    else {
        return settingError("agentcontrol", "wants off, read or full");
    }
    return 1;
}

/* Only checked here; the emulator reads both values once it is running. */
static int exitAfterArgument(char* cmdLine) {
    char* argument = emuCheckValueArgument(cmdLine, "exitafter");
    int   exitAfter = argument != NULL;
    int   frames;

    if (argument == NULL && emuCheckFlagArgument(cmdLine, "exitafter")) {
        return settingError("exitafter", "needs a number of frames");
    }
    if (argument != NULL && (!parseIntToken(argument, &frames) || frames < 1)) {
        return settingError("exitafter", "wants a number of frames, 1 or more");
    }

    argument = emuCheckValueArgument(cmdLine, "screenshot");
    if ((argument == NULL && emuCheckFlagArgument(cmdLine, "screenshot")) ||
        (argument != NULL && (argument[0] == '/' || argument[0] == '-'))) {
        return settingError("screenshot", "needs a file name");
    }
    if (argument != NULL && !exitAfter) {
        return settingError("screenshot", "only works with /exitafter");
    }
    return 1;
}

/* The scale is 1 based on the command line and 0 based in the property, so
** this cannot go through rangeArgument. */
static int windowSizeArgument(char* cmdLine, Properties* properties) {
    char* argument = emuCheckValueArgument(cmdLine, "windowsize");
    int scale;

    if (argument == NULL) {
        if (emuCheckFlagArgument(cmdLine, "windowsize")) {
            return settingError("windowsize", "needs a scale of 1 to 8");
        }
        return 1;
    }

    if (!parseIntToken(argument, &scale) || scale < 1 || scale > 8) {
        return settingError("windowsize", "wants a scale of 1 to 8");
    }

    emuCommandLineOverrideInt(&properties->video.windowSize, P_VIDEO_SIZEX1 + scale - 1);
    return 1;
}

static int windowPosArgument(char* cmdLine, Properties* properties) {
    char* argument = emuCheckValueArgument(cmdLine, "windowpos");
    const char* comma;
    char first[32];
    int length;
    int x;
    int y;

    if (argument == NULL) {
        if (emuCheckFlagArgument(cmdLine, "windowpos")) {
            return settingError("windowpos", "wants <x>,<y>");
        }
        return 1;
    }

    comma = strchr(argument, ',');
    if (comma == NULL) {
        return settingError("windowpos", "wants <x>,<y>");
    }

    /* The first number ends at the comma rather than at the end of the token,
    ** so it has to be cut out before it can be read on its own. */
    length = (int)(comma - argument);
    if (length >= (int)sizeof(first)) {
        return settingError("windowpos", "wants <x>,<y>");
    }
    memcpy(first, argument, length);
    first[length] = 0;

    if (!parseIntToken(first, &x) || !parseIntToken(comma + 1, &y)) {
        return settingError("windowpos", "wants <x>,<y>");
    }

    emuCommandLineOverrideInt(&properties->video.windowX, x);
    emuCommandLineOverrideInt(&properties->video.windowY, y);
    return 1;
}

int emuCheckSettingArguments(Properties* properties, char* cmdLine) {
    if (!rangeArgument(cmdLine, "speed", 10, 1000, &properties->emulation.speed, 1)) {
        return 0;
    }
    if (!rangeArgument(cmdLine, "vdpspeed", 0, 100, &properties->emulation.vdpCmdSpeed, 0)) {
        return 0;
    }
    if (!chipArgument(cmdLine, "msxmusic", &properties->sound.chip.enableYM2413) ||
        !chipArgument(cmdLine, "msxaudio", &properties->sound.chip.enableY8950) ||
        !chipArgument(cmdLine, "moonsound", &properties->sound.chip.enableMoonsound)) {
        return 0;
    }

    if (emuCheckFlagArgument(cmdLine, "mute")) {
        emuCommandLineOverrideInt(&properties->sound.masterEnable, 0);
    }

    if (emuCheckFlagArgument(cmdLine, "fullscreen")) {
        emuCommandLineOverrideInt(&properties->video.windowSize, P_VIDEO_SIZEFULLSCREEN);
    }
    if (!windowSizeArgument(cmdLine, properties)) {
        return 0;
    }
    /* This runs after the size, so a line that says both ends up windowed. */
    if (emuCheckFlagArgument(cmdLine, "nofullscreen") &&
        properties->video.windowSize == P_VIDEO_SIZEFULLSCREEN) {
        emuCommandLineOverrideInt(&properties->video.windowSize, P_VIDEO_SIZEX2);
    }
    if (!windowPosArgument(cmdLine, properties)) {
        return 0;
    }
    if (!menuBarArgument(cmdLine, properties)) {
        return 0;
    }
    if (!titleArgument(cmdLine)) {
        return 0;
    }
    if (!agentControlArgument(cmdLine, properties)) {
        return 0;
    }
    if (!exitAfterArgument(cmdLine)) {
        return 0;
    }

    return 1;
}

/* The machine is a setting like any other, so /machine lasts for this run
** only. */
static void overrideMachineName(Properties* properties, const char* machineName) {
    char previous[CMDLINE_MAXOVERRIDE];

    if (!strlen(machineName)) {
        return;
    }
    copyArg(previous, sizeof(previous), properties->emulation.machineName);
    strcpy(properties->emulation.machineName, machineName);
    emuCommandLineOverrideString(properties->emulation.machineName, previous);
}

/* Decides the format before the insert. */
static int prepareDirDrive(Properties* properties, int drive, const char* path, int format) {
    if (format == 0) {
        format = drive < MAX_FDC_COUNT ? DiskFormatMsxDos2 : DiskFormatNextor;
    }
    properties->media.disks[drive].dirFormat = format;
#if defined(_WIN32) || defined(WIN32)
    if (!diskPrepareDir(drive, path, format)) {
        return 0;
    }
#endif
    return 1;
}

/* Without /hidden every change is asked about, so the option would do nothing. */
static int checkWriteBack(const char* option, const char* mediaOption, int given, int isDir, const char* path, char* cmdLine) {
    char text[64];

    if (!given) {
        return 1;
    }
    if (!emuCheckFlagArgument(cmdLine, "hidden")) {
        return argError(option, "only works with /hidden", NULL);
    }
    if (!*path) {
        snprintf(text, sizeof(text), "describes the directory in %s", mediaOption);
        return argError(option, text, NULL);
    }
    if (!isDir) {
        return argError(option, "only applies to a directory:", path);
    }
    return 1;
}

static int launchBareFile(Properties* properties, char* fileName) {
    int i;
    int launched;

    if (*fileName == '\"') fileName++;
    if (*fileName == 0) {
        return argError(NULL, "Empty file name", NULL);
    }

    /* This name is checked before the slots below are emptied, because the
    ** media options check theirs. */
    if (!archFileExists(fileName)) {
        return argError(NULL, "No such file:", fileName);
    }
    if (isDirPath(fileName)) {
        return argError(NULL, "Is a directory; give it to /diskA or /hd1:", fileName);
    }

    for (i = 0; i < PROP_MAX_CARTS; i++) {
        properties->media.carts[i].fileName[0] = 0;
        properties->media.carts[i].fileNameInZip[0] = 0;
        properties->media.carts[i].type = ROM_UNKNOWN;
        updateExtendedRomName(i, properties->media.carts[i].fileName, properties->media.carts[i].fileNameInZip);
    }

    for (i = 0; i < PROP_MAX_DISKS; i++) {
        properties->media.disks[i].fileName[0] = 0;
        properties->media.disks[i].fileNameInZip[0] = 0;
        updateExtendedDiskName(i, properties->media.disks[i].fileName, properties->media.disks[i].fileNameInZip);
    }

    /* Only a plain refusal is reported: -1 means the user was asked and
    ** declined, and saying so again over the dialog would read as a fault.
    ** An unattended run asks no one, so its -1 is a refusal already reported. */
    launched = tryLaunchUnknownFile(properties, fileName, 1);
    if (launched == 0 || (launched < 0 && archUnattended())) {
        return argError(NULL, "Cannot open:", fileName);
    }

    return 1;
}

/* The insert takes the entry name as it stands and reports success even when
** the zip holds no such entry. Checked after the whole line, because the file
** options refill these while they read a zip. */
static int checkZipEntry(char* cmdLine, const char* name, const char* entry,
                         const char* fileOption, const char* fileName) {
    char option[64];
    char* typed = emuCheckValueArgument(cmdLine, name);

    /* The value as typed is tested, because the matching file option may
    ** already have refilled the field. */
    if (typed == NULL || typed[0] == 0) {
        return 1;
    }

    option[0] = '/';
    copyArg(option + 1, sizeof(option) - 1, name);

    if (fileName[0] == 0) {
        return argError(option, "names an entry in the zip given with", fileOption);
    }
    if (!isFileExtension((char*)fileName, ".zip")) {
        return argError(option, "only applies to a zip file:", fileName);
    }
    /* A * followed by a three character extension stands for the name of the
    ** zip itself, so a shorter entry would index before the start of it. */
    if ((entry[0] == '*' && strlen(entry) < 4) || !zipFileExists(fileName, entry)) {
        return argError(option, "no such entry in the zip:", entry);
    }

    return 1;
}

static int emuStartWithArguments(Properties* properties, char* commandLine, char *gamedir) {
    int i;
    char    cmdLine[CMDLINE_MAXLEN];
    char*   argument;
    char    rom1[512] = "";
    char    rom2[512] = "";
    char    rom1zip[256] = "";
    char    rom2zip[256] = "";
    RomType romType1  = ROM_UNKNOWN;
    RomType romType2  = ROM_UNKNOWN;
    char    machineName[64] = "";
    char    diskA[512] = "";
    char    diskB[512] = "";
    char    diskAzip[256] = "";
    char    diskBzip[256] = "";
    char    hd1[512] = "";
    char    hd2[512] = "";
    char    cas[512] = "";
    char    caszip[256] = "";
    char    stateFile[512] = "";
    char    bareFile[512] = "";
    RomType builtins[PROP_MAX_CARTS];
    int     builtinCount = 0;
    RomType specialType1 = ROM_UNKNOWN;
    RomType specialType2 = ROM_UNKNOWN;
    int     romTypeGiven1 = 0;
    int     romTypeGiven2 = 0;
    int     dirA = 0, dirB = 0, dirP = 0, dirS = 0;
    int     writeA = 0, writeB = 0, writeP = 0, writeS = 0;
    int     formatA = 0, formatB = 0, formatP = 0, formatS = 0;
#ifdef WII
    int     startEmu = 1; // always start
#else
    int     startEmu = 0;
#endif

    cmdLine[0] = 0;

    /* The path is quoted so a name with spaces stays one token. A drive letter
    ** is not the test: a UNC or relative path has none. */
    if (commandLine[0] != 0 && commandLine[0] != '/' && commandLine[0] != '-' &&
        commandLine[0] != '\"' && !lineHasOption(commandLine)) {
        int len;
        cmdLine[0] = '\"';
        cmdLine[1] = 0;
        strncat(cmdLine, commandLine, sizeof(cmdLine) - 4);
        len = (int)strlen(cmdLine);
        while (len > 1 && (cmdLine[len - 1] == ' ' || cmdLine[len - 1] == '\t')) {
            cmdLine[--len] = 0;
        }
        cmdLine[len] = '\"';
        cmdLine[len + 1] = 0;
    }
    else {
        strncat(cmdLine, commandLine, sizeof(cmdLine) - 1);
    }

    // If one argument, assume it is a rom or disk to run
    if (!extractToken(cmdLine, 1)) {
        argument = extractToken(cmdLine, 0);

        /* The dash forms are options too, so a line that is only -mute is not
        ** a file. */
        if (argument && *argument != '/' && *argument != '-') {
            return launchBareFile(properties, argument);
        }
    }

    // If more than one argument, check arguments,
    // set configuration and then run

    for (i = 0; (argument = extractToken(cmdLine, i)) != NULL; i++) {
        const CmdLineOption* opt;
        RomType builtin = ROM_UNKNOWN;
        char option[64];

        if (argument[0] != '/' && argument[0] != '-') {
            if (bareFile[0]) {
                return argError(NULL, "More than one file to open:", argument);
            }
            copyArg(bareFile, sizeof(bareFile), argument);
            startEmu = 1;
            continue;
        }
        /* The name is kept because the branches below overwrite argument with
        ** the value, and an error about the value has to name its option. */
        copyArg(option, sizeof(option), argument);

        if (emuArgMatches(argument, "rom1")) {
            argument = extractTokenEx(cmdLine, ++i, gamedir);
            if (argument == NULL) return argError(option, "needs a file name", NULL);
            if (!archFileExists(argument)) return argError(option, "no such file:", argument);
            if (isDirPath(argument)) return argError(option, "is a directory:", argument);
            if (!isRomArgument(argument, rom1zip)) return argError(option, "no ROM image in the zip:", argument);
            copyArg(rom1, sizeof(rom1), argument);
            startEmu = 1;
            continue;
        }
        if (emuArgMatches(argument, "rom1zip")) {
            argument = extractToken(cmdLine, ++i);
            if (argument == NULL) return argError(option, "needs an entry name", NULL);
            copyArg(rom1zip, sizeof(rom1zip), argument);
            continue;
        }
        if (emuArgMatches(argument, "romtype1")) {
            argument = extractToken(cmdLine, ++i);
            if (argument == NULL) return argError(option, "needs a mapper name", NULL);
            romType1 = romNameToType(argument);
            /* A cartridge name or an unused number resolves too, so the type
            ** has to be a mapper that reads the image. */
            if (romTypeListMapperCategory(romType1) == ROMCAT_NONE) return argError(option, "unknown mapper:", argument);
            romTypeGiven1 = 1;
            startEmu = 1;
            continue;
        }
        if (emuArgMatches(argument, "rom2")) {
            argument = extractTokenEx(cmdLine, ++i, gamedir);
            if (argument == NULL) return argError(option, "needs a file name", NULL);
            if (!archFileExists(argument)) return argError(option, "no such file:", argument);
            if (isDirPath(argument)) return argError(option, "is a directory:", argument);
            if (!isRomArgument(argument, rom2zip)) return argError(option, "no ROM image in the zip:", argument);
            copyArg(rom2, sizeof(rom2), argument);
            startEmu = 1;
            continue;
        }
        if (emuArgMatches(argument, "rom2zip")) {
            argument = extractToken(cmdLine, ++i);
            if (argument == NULL) return argError(option, "needs an entry name", NULL);
            copyArg(rom2zip, sizeof(rom2zip), argument);
            continue;
        }
        if (emuArgMatches(argument, "romtype2")) {
            argument = extractToken(cmdLine, ++i);
            if (argument == NULL) return argError(option, "needs a mapper name", NULL);
            romType2 = romNameToType(argument);
            if (romTypeListMapperCategory(romType2) == ROMCAT_NONE) return argError(option, "unknown mapper:", argument);
            romTypeGiven2 = 1;
            startEmu = 1;
            continue;
        }
        if (emuArgMatches(argument, "diskA")) {
            argument = extractTokenEx(cmdLine, ++i, gamedir);
            if (argument == NULL) return argError(option, "needs a file name", NULL);
            trimDirPath(argument);
            dirA = isDirPath(argument);
            if (dirA) {
                if (!makeFullDirPath(argument)) return argError(option, "cannot read the directory:", argument);
                diskAzip[0] = 0;
            }
            else {
                if (!archFileExists(argument)) return argError(option, "no such file or directory:", argument);
                if (!isDskFileType(argument, diskAzip)) return argError(option, "not a disk image or a directory:", argument);
            }
            copyArg(diskA, sizeof(diskA), argument);
            startEmu = 1;
            continue;
        }
        if (emuArgMatches(argument, "diskAzip")) {
            argument = extractToken(cmdLine, ++i);
            if (argument == NULL) return argError(option, "needs an entry name", NULL);
            copyArg(diskAzip, sizeof(diskAzip), argument);
            continue;
        }
        if (emuArgMatches(argument, "diskB")) {
            argument = extractTokenEx(cmdLine, ++i, gamedir);
            if (argument == NULL) return argError(option, "needs a file name", NULL);
            trimDirPath(argument);
            dirB = isDirPath(argument);
            if (dirB) {
                if (!makeFullDirPath(argument)) return argError(option, "cannot read the directory:", argument);
                diskBzip[0] = 0;
            }
            else {
                if (!archFileExists(argument)) return argError(option, "no such file or directory:", argument);
                if (!isDskFileType(argument, diskBzip)) return argError(option, "not a disk image or a directory:", argument);
            }
            copyArg(diskB, sizeof(diskB), argument);
            startEmu = 1;
            continue;
        }
        if (emuArgMatches(argument, "diskBzip")) {
            argument = extractToken(cmdLine, ++i);
            if (argument == NULL) return argError(option, "needs an entry name", NULL);
            copyArg(diskBzip, sizeof(diskBzip), argument);
            continue;
        }
        if (emuArgMatches(argument, "cas")) {
            argument = extractTokenEx(cmdLine, ++i, gamedir);
            if (argument == NULL) return argError(option, "needs a file name", NULL);
            if (!isCasFileType(argument, caszip)) return argError(option, "not a cassette image:", argument);
            if (!archFileExists(argument)) return argError(option, "no such file:", argument);
            copyArg(cas, sizeof(cas), argument);
            startEmu = 1;
            continue;
        }
        if (emuArgMatches(argument, "caszip")) {
            argument = extractToken(cmdLine, ++i);
            if (argument == NULL) return argError(option, "needs an entry name", NULL);
            copyArg(caszip, sizeof(caszip), argument);
            continue;
        }
        if (emuArgMatches(argument, "hd1") || emuArgMatches(argument, "ide1primary")) {
            argument = extractToken(cmdLine, ++i);
            if (argument == NULL) return argError(option, "needs a file name", NULL);
            trimDirPath(argument);
            dirP = isDirPath(argument);
            if (dirP) {
                if (!makeFullDirPath(argument)) return argError(option, "cannot read the directory:", argument);
            }
            /* /ide1primary and /ide1secondary start without the check, for old scripts. */
            else if (emuArgMatches(option, "hd1") && !archFileExists(argument)) {
                return argError(option, "no such file or directory:", argument);
            }
            copyArg(hd1, sizeof(hd1), argument);
            startEmu = 1;
            continue;
        }
        if (emuArgMatches(argument, "hd2") || emuArgMatches(argument, "ide1secondary")) {
            argument = extractToken(cmdLine, ++i);
            if (argument == NULL) return argError(option, "needs a file name", NULL);
            trimDirPath(argument);
            dirS = isDirPath(argument);
            if (dirS) {
                if (!makeFullDirPath(argument)) return argError(option, "cannot read the directory:", argument);
            }
            else if (emuArgMatches(option, "hd2") && !archFileExists(argument)) {
                return argError(option, "no such file or directory:", argument);
            }
            copyArg(hd2, sizeof(hd2), argument);
            startEmu = 1;
            continue;
        }
        if (emuArgMatches(argument, "diskAformat") || emuArgMatches(argument, "diskBformat") ||
            emuArgMatches(argument, "hd1format") || emuArgMatches(argument, "hd2format")) {
            int* format = emuArgMatches(argument, "diskAformat") ? &formatA :
                          emuArgMatches(argument, "diskBformat") ? &formatB :
                          emuArgMatches(argument, "hd1format") ? &formatP : &formatS;

            argument = extractToken(cmdLine, ++i);
            if (argument == NULL) return argError(option, "needs a format name", NULL);
            *format = dirFormatFromName(argument);
            if (*format == 0) return argError(option, "unknown format (msxdos1, msxdos2 or nextor):", argument);
            startEmu = 1;
            continue;
        }
        if (emuArgMatches(argument, "diskAwriteback")) { writeA = 1; startEmu = 1; continue; }
        if (emuArgMatches(argument, "diskBwriteback")) { writeB = 1; startEmu = 1; continue; }
        if (emuArgMatches(argument, "hd1writeback"))   { writeP = 1; startEmu = 1; continue; }
        if (emuArgMatches(argument, "hd2writeback"))   { writeS = 1; startEmu = 1; continue; }
        if (emuArgMatches(argument, "special1") || emuArgMatches(argument, "special2")) {
            int slot2 = emuArgMatches(argument, "special2");
            RomType special;
            argument = extractToken(cmdLine, ++i);
            if (argument == NULL) return argError(option, "needs a cartridge name", NULL);
            special = romNameToType(argument);
            /* A mapper name resolves too, so the cartridge has to be one that
            ** exists without a file of its own. /listspecials prints the set. */
            if (special == ROM_UNKNOWN || romTypeListCartName(special) == NULL) {
                /* Quoting is mentioned because half of what /listspecials
                ** prints has a space. */
                return argError(option, "no built-in cartridge is called (quote a name with spaces):", argument);
            }
            if (slot2) { specialType2 = special; } else { specialType1 = special; }
            startEmu = 1;
            continue;
        }
        if (emuArgMatches(argument, "state")) {
            argument = extractTokenEx(cmdLine, ++i, gamedir);
            if (argument == NULL) return argError(option, "needs a file name", NULL);
            if (!archFileExists(argument)) return argError(option, "no such file:", argument);
            if (!saveStateFileIsState(argument)) {
                return argError(option, "not a saved state:", argument);
            }
            /* The name is copied out, because emulatorStart is reached long
            ** after this token buffer has been handed to somebody else. */
            copyArg(stateFile, sizeof(stateFile), argument);
            startEmu = 1;
            continue;
        }
        if (emuArgMatches(argument, "extram")) {
            argument = extractToken(cmdLine, ++i);
            if (argument == NULL) return argError(option, "needs a size in kB", NULL);
            builtin = extRamType(atoi(argument));
            if (builtin == ROM_UNKNOWN) return argError(option, "no such size:", argument);
        }
        else if (emuArgMatches(argument, "scc"))     { builtin = ROM_SCC;     }
        else if (emuArgMatches(argument, "sccplus")) { builtin = ROM_SCCPLUS; }
        else if (emuArgMatches(argument, "fmpac"))   { builtin = ROM_FMPAC;   }
        else if (emuArgMatches(argument, "pac"))     { builtin = ROM_PAC;     }

        if (builtin != ROM_UNKNOWN) {
            /* This is left until the whole line is read, because which slot is
            ** free depends on what the rest of it names. */
            if (builtinCount >= (int)(sizeof(builtins) / sizeof(builtins[0]))) {
                return argError(option, "no cartridge slot left", NULL);
            }
            builtins[builtinCount++] = builtin;
            startEmu = 1;
            continue;
        }

        if (emuArgMatches(argument, "machine")) {
            argument = extractToken(cmdLine, ++i);
            if (argument == NULL) return argError(option, "needs a machine name", NULL);
            copyArg(machineName, sizeof(machineName), argument);
            /* machineIsValid with the roms unchecked separates a machine whose
            ** dumps are missing from an unknown name. */
            if (!machineIsValid(machineName, 1)) {
                if (machineIsValid(machineName, 0)) {
                    return argError(option, "rom files are not installed for:", machineName);
                }
                if (machineDiagnose(machineName) == MACHINE_LOAD_MACHINES_DIR_MISSING) {
                    return argError(option, "the Machines folder was not found:", machineGetDirectory());
                }
                return argError(option, "unknown machine:", machineName);
            }
            startEmu = 1;
            continue;
        }
        /* Options another pass reads (/language, /theme, ...) are stepped over
        ** here, or their value would be taken for an option of its own. */
        opt = findOption(argument);
        if (opt == NULL) {
            return argError(NULL, "Unknown option:", argument);
        }
        if (opt->value != NULL && extractToken(cmdLine, ++i) == NULL) {
            return argError(option, "needs a value", NULL);
        }
        /* A line that has to quit by itself needs a machine to count frames on. */
        if (strcmp(opt->name, "exitafter") == 0) {
            startEmu = 1;
        }
    }

    /* Only the settled values are meaningful: one of these can be written
    ** before its file option clears and refills it. */
    if (!checkZipEntry(cmdLine, "rom1zip",  rom1zip,  "/rom1",  rom1)  ||
        !checkZipEntry(cmdLine, "rom2zip",  rom2zip,  "/rom2",  rom2)  ||
        !checkZipEntry(cmdLine, "diskAzip", diskAzip, "/diskA", diskA) ||
        !checkZipEntry(cmdLine, "diskBzip", diskBzip, "/diskB", diskB) ||
        !checkZipEntry(cmdLine, "caszip",   caszip,   "/cas",   cas)) {
        return 0;
    }

    if (!startEmu) {
        return 1;
    }

    /* It clears the slots and starts the emulator itself, so it cannot share
    ** the line with an option that puts something in one. */
    if (bareFile[0]) {
        if (strlen(rom1) || strlen(rom2) || strlen(diskA) || strlen(diskB) ||
            strlen(cas) || strlen(hd1) || strlen(hd2) || builtinCount ||
            strlen(stateFile) || romTypeGiven1 || romTypeGiven2 ||
            formatA || formatB || formatP || formatS ||
            writeA || writeB || writeP || writeS ||
            specialType1 != ROM_UNKNOWN || specialType2 != ROM_UNKNOWN) {
            return argError(NULL, "Cannot be combined with the other media:", bareFile);
        }
        overrideMachineName(properties, machineName);
        return launchBareFile(properties, bareFile);
    }

    if (formatA && !*diskA) return argError("/diskAformat", "describes the directory in /diskA", NULL);
    if (formatA && !dirA) return argError("/diskAformat", "only applies to a directory:", diskA);
    if (formatB && !*diskB) return argError("/diskBformat", "describes the directory in /diskB", NULL);
    if (formatB && !dirB) return argError("/diskBformat", "only applies to a directory:", diskB);
    if (formatP && !*hd1) return argError("/hd1format", "describes the directory in /hd1", NULL);
    if (formatP && !dirP) return argError("/hd1format", "only applies to a directory:", hd1);
    if (formatS && !*hd2) return argError("/hd2format", "describes the directory in /hd2", NULL);
    if (formatS && !dirS) return argError("/hd2format", "only applies to a directory:", hd2);
    if (!checkWriteBack("/diskAwriteback", "/diskA", writeA, dirA, diskA, cmdLine) ||
        !checkWriteBack("/diskBwriteback", "/diskB", writeB, dirB, diskB, cmdLine) ||
        !checkWriteBack("/hd1writeback", "/hd1", writeP, dirP, hd1, cmdLine) ||
        !checkWriteBack("/hd2writeback", "/hd2", writeS, dirS, hd2, cmdLine)) {
        return 0;
    }

    for (i = 0; i < PROP_MAX_CARTS; i++) {
        properties->media.carts[i].fileName[0] = 0;
        properties->media.carts[i].fileNameInZip[0] = 0;
        properties->media.carts[i].type = ROM_UNKNOWN;
        updateExtendedRomName(i, properties->media.carts[i].fileName, properties->media.carts[i].fileNameInZip);
    }

    for (i = 0; i < PROP_MAX_DISKS; i++) {
        properties->media.disks[i].fileName[0] = 0;
        properties->media.disks[i].fileNameInZip[0] = 0;
        updateExtendedDiskName(i, properties->media.disks[i].fileName, properties->media.disks[i].fileNameInZip);
    }

    for (i = 0; i < PROP_MAX_TAPES; i++) {
        properties->media.tapes[i].fileName[0] = 0;
        properties->media.tapes[i].fileNameInZip[0] = 0;
        updateExtendedCasName(i, properties->media.tapes[i].fileName, properties->media.tapes[i].fileNameInZip);
    }

    /* /special names a whole cartridge and /romtype only says how to read a
    ** file, so one slot cannot be given both. */
    if (specialType1 != ROM_UNKNOWN) {
        if (romTypeGiven1) return argError("/special1", "cannot be used with /romtype1", NULL);
        if (strlen(rom1))  return argError("/special1", "slot 1 already holds", rom1);
        romType1 = specialType1;
    }
    if (specialType2 != ROM_UNKNOWN) {
        if (romTypeGiven2) return argError("/special2", "cannot be used with /romtype2", NULL);
        if (strlen(rom2))  return argError("/special2", "slot 2 already holds", rom2);
        romType2 = specialType2;
    }

    {
        const char* machine = strlen(machineName) ? machineName : properties->emulation.machineName;
        CartTwin twin1 = romTypeListCartTwin(romType1, specialType1 != ROM_UNKNOWN, romType2,
                                             specialType2 != ROM_UNKNOWN, machine);
        CartTwin twin2 = romTypeListCartTwin(romType2, specialType2 != ROM_UNKNOWN, romType1,
                                             specialType1 != ROM_UNKNOWN, machine);
        if (twin1 != CART_TWIN_NONE || twin2 != CART_TWIN_NONE) {
            CartTwin twin = twin1 != CART_TWIN_NONE ? twin1 : twin2;
            char text[1024];
            RomType romType = twin1 != CART_TWIN_NONE ? romType1 : romType2;
            snprintf(text, sizeof(text), romTypeListCartTwinText(romType, twin), romTypeToString(romType));
            return argError(twin1 != CART_TWIN_NONE ? (specialType1 != ROM_UNKNOWN ? "/special1" : "/romtype1")
                                                    : (specialType2 != ROM_UNKNOWN ? "/special2" : "/romtype2"), text, NULL);
        }
    }

    if (romTypeGiven1 && !strlen(rom1)) {
        return argError("/romtype1", "describes the file in /rom1; for a built-in cartridge use /special1", NULL);
    }
    if (romTypeGiven2 && !strlen(rom2)) {
        return argError("/romtype2", "describes the file in /rom2; for a built-in cartridge use /special2", NULL);
    }

    /* The cartridges named by the line go into whichever slot it did not spell
    ** out. */
    for (i = 0; i < builtinCount; i++) {
        if (!strlen(rom1) && romType1 == ROM_UNKNOWN) {
            romType1 = builtins[i];
        }
        else if (!strlen(rom2) && romType2 == ROM_UNKNOWN) {
            romType2 = builtins[i];
        }
        else {
            return argError(NULL, "No free cartridge slot for", romTypeListCartName(builtins[i]));
        }
    }

    if (!strlen(rom1)) {
        const char* name = romTypeListCartName(romType1);
        if (name != NULL) copyArg(rom1, sizeof(rom1), name);
    }

    if (!strlen(rom2)) {
        const char* name = romTypeListCartName(romType2);
        if (name != NULL) copyArg(rom2, sizeof(rom2), name);
    }

    if (properties->cassette.rewindAfterInsert) tapeRewindNextInsert();

    /* Asked slot by slot, so the slot named is the first one the readers to
    ** hand cannot cover. */
    {
        int grNth = 0;

        if (romType1 == ROM_GAMEREADER && gameReaderAvailability(++grNth) != GAMEREADER_AVAILABLE) {
            return argError("/special1", "the MSX Game Reader is not available; check "
                            "MSXGr.dll and that the reader is connected", NULL);
        }
        if (romType2 == ROM_GAMEREADER && gameReaderAvailability(++grNth) != GAMEREADER_AVAILABLE) {
            return argError("/special2", "the MSX Game Reader is not available; check "
                            "MSXGr.dll and that the reader is connected", NULL);
        }
    }

    /* A cartridge is judged against the machine that will run it. */
    overrideMachineName(properties, machineName);

    if (strlen(rom1)  && !insertCartridge(properties, 0, rom1, *rom1zip ? rom1zip : NULL, romType1, -1)) return cartError("/rom1", rom1);
    if (strlen(rom2)  && !insertCartridge(properties, 1, rom2, *rom2zip ? rom2zip : NULL, romType2, -1)) return cartError("/rom2", rom2);
    if (dirA && !prepareDirDrive(properties, 0, diskA, formatA)) return argError("/diskA", "cannot read the directory:", diskA);
    if (dirB && !prepareDirDrive(properties, 1, diskB, formatB)) return argError("/diskB", "cannot read the directory:", diskB);
    if (dirP && !prepareDirDrive(properties, diskGetHdDriveId(0, 0), hd1, formatP)) return argError("/hd1", "cannot read the directory:", hd1);
    if (dirS && !prepareDirDrive(properties, diskGetHdDriveId(0, 1), hd2, formatS)) return argError("/hd2", "cannot read the directory:", hd2);
    if (strlen(diskA) && !insertDiskette(properties, 0, diskA, *diskAzip ? diskAzip : NULL, -1)) return argError("/diskA", "cannot insert", diskA);
    if (strlen(diskB) && !insertDiskette(properties, 1, diskB, *diskBzip ? diskBzip : NULL, -1)) return argError("/diskB", "cannot insert", diskB);
    if (strlen(hd1) && !insertDiskette(properties, diskGetHdDriveId(0, 0), hd1, NULL, -1)) return argError("/hd1", "cannot attach", hd1);
    if (strlen(hd2) && !insertDiskette(properties, diskGetHdDriveId(0, 1), hd2, NULL, -1)) return argError("/hd2", "cannot attach", hd2);
    if (dirA) diskNotifyDirSkipped(0);
    if (dirB) diskNotifyDirSkipped(1);
    if (dirP) diskNotifyDirSkipped(diskGetHdDriveId(0, 0));
    if (dirS) diskNotifyDirSkipped(diskGetHdDriveId(0, 1));
    actionDirSetUnattendedWrite(0, writeA);
    actionDirSetUnattendedWrite(1, writeB);
    actionDirSetUnattendedWrite(diskGetHdDriveId(0, 0), writeP);
    actionDirSetUnattendedWrite(diskGetHdDriveId(0, 1), writeS);
    if (strlen(cas)   && !insertCassette(properties, 0, cas, *caszip ? caszip : NULL, -1)) return argError("/cas", "cannot insert", cas);

#ifdef WII
    if (!strlen(machineName)) strcpy(properties->emulation.machineName, "MSX2 - No Moonsound"); /* If not specified, use MSX2 without moonsound as default */
#endif

    emulatorStop();
    emulatorStart(strlen(stateFile) ? stateFile : NULL);
    actionDirStateNotice();

    return 1;
}

int emuTryStartWithArguments(Properties* properties, char* cmdLine, char *gamedir) {
    cmdLineError[0] = 0;

    if (cmdLine == NULL || *cmdLine == 0) {
        if (appConfigGetInt("autostart", 0) != 0) {
            emulatorStop();
            emulatorStart(properties->filehistory.quicksave);
            actionDirStateNotice();
        }
        return 0;
    }

    if (*cmdLine) {
        char args[CMDLINE_MAXLEN];
        int success;
        if (emuNormalizeOneArg(cmdLine, args, sizeof(args))) {
            success = emuStartWithArguments(properties, args, gamedir);
        }
        else {
            success = emuStartWithArguments(properties, cmdLine, gamedir);
        }
        if (!success) {
            return -1;
        }
    }

    return 1;
}
