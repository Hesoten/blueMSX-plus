/*****************************************************************************
**
** Theme host of the web build.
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
/* Replaces Win32Bitmap.c, Win32Menu.c and the window of Win32.c. A theme page is drawn into a
** bitmap in memory, and the page copies its changed part to a canvas. Menus, dialogs and files
** are requested from the page with webEvent. */
#include <dirent.h>
#include <fnmatch.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <emscripten.h>
#include "MsxTypes.h"
#include "Actions.h"
#include "ArchBitmap.h"
#include "ArchDialog.h"
#include "ArchFile.h"
#include "ArchGlob.h"
#include "ArchInput.h"
#include "ArchMenu.h"
#include "ArchNotifications.h"
#include "ArchText.h"
#include "AudioMixer.h"
#include "Board.h"
#include "Emulator.h"
#include "InputEvent.h"
#include "Properties.h"
#include "Resource.h"
#include "Theme.h"
#include "ThemeLoader.h"
#include "VideoRender.h"
#include "Web.h"

ThemeCollection* themeClassicCreate(void);
ThemeCollection* themeClassicCreateDark(void);

#define MENU_HEIGHT 24      /* pixels of a theme at twice the MSX size */

EM_JS(void, webEvent, (const char* name, int a, int b), {
    Module["event"]?.(UTF8ToString(name), a, b);
});

/* ---- bitmaps ------------------------------------------------------------ */

struct ArchBitmap {
    int     width;
    int     height;
    UInt32* pixels;         /* RGBA bytes */
};

/* surface is the bitmap of the shown page and the only valid dc. dirty is the area changed since
** webThemeDraw. */
static ArchBitmap* surface;
static struct { int x0, y0, x1, y1; } dirty;

int archRGB(int r, int g, int b) { return (r & 255) | (g & 255) << 8 | (b & 255) << 16; }

ArchBitmap* archBitmapCreate(int width, int height)
{
    ArchBitmap* bm;
    int i;

    if (width <= 0 || height <= 0 || width > 8192 || height > 8192) {
        return NULL;
    }
    bm = malloc(sizeof(ArchBitmap));
    bm->width  = width;
    bm->height = height;
    bm->pixels = malloc((size_t)width * height * sizeof(UInt32));
    if (bm->pixels == NULL) {
        free(bm);
        return NULL;
    }
    for (i = 0; i < width * height; i++) bm->pixels[i] = 0xff000000u;
    return bm;
}

void archBitmapDestroy(ArchBitmap* bm)
{
    if (bm != NULL) {
        free(bm->pixels);
        free(bm);
    }
}

int archBitmapGetWidth(ArchBitmap* bm)  { return bm != NULL ? bm->width : 0; }
int archBitmapGetHeight(ArchBitmap* bm) { return bm != NULL ? bm->height : 0; }

static unsigned get16(const UInt8* p) { return p[0] | p[1] << 8; }
static UInt32   get32(const UInt8* p) { return get16(p) | (UInt32)get16(p + 2) << 16; }

/* Reads an uncompressed Windows bitmap with 1, 4, 8, 24 or 32 bits per pixel. Returns NULL for
** other data. */
static ArchBitmap* readBmp(const UInt8* data, long size)
{
    ArchBitmap* bm;
    const UInt8* palette;
    UInt32 offset, header;
    long stride;
    int width, height, bits, colors, x, y;

    if (size < 54 || data[0] != 'B' || data[1] != 'M' || get32(data + 14) < 40 || get32(data + 30) != 0) {
        return NULL;
    }
    offset  = get32(data + 10);
    header  = get32(data + 14);
    width   = (int)get32(data + 18);
    height  = (int)get32(data + 22);
    bits    = get16(data + 28);
    colors  = (int)get32(data + 46);
    palette = data + 14 + header;
    if (bits != 1 && bits != 4 && bits != 8 && bits != 24 && bits != 32) {
        return NULL;
    }
    if (bits <= 8 && (colors <= 0 || colors > 1 << bits)) {
        colors = 1 << bits;
    }
    bm = archBitmapCreate(width, abs(height));
    if (bm == NULL) {
        return NULL;
    }
    stride = ((long)width * bits + 31) / 32 * 4;
    if (header > (UInt32)size || offset > (UInt32)size || stride * bm->height > size - (long)offset ||
        (bits <= 8 && 14 + (long)header + colors * 4 > size)) {
        archBitmapDestroy(bm);
        return NULL;
    }
    for (y = 0; y < bm->height; y++) {
        const UInt8* row = data + offset + stride * (height > 0 ? height - 1 - y : y);
        UInt32* out = bm->pixels + y * width;
        for (x = 0; x < width; x++) {
            const UInt8* p;
            if (bits > 8) {
                p = row + x * (bits / 8);
            }
            else {
                int shift = 8 - bits - x * bits % 8;
                int index = row[x * bits / 8] >> shift & ((1 << bits) - 1);
                p = palette + (index < colors ? index : 0) * 4;
            }
            out[x] = 0xff000000u | p[0] << 16 | p[1] << 8 | p[2];
        }
    }
    return bm;
}

/* Writes the real path of name to path, or returns 0. Themes use backslashes and do not match the
** upper and lower case of the file names. */
static int findFile(const char* name, char* path, int size)
{
    char want[512];
    char* part;
    char* next;

    snprintf(want, sizeof(want), "%s", name);
    for (part = want; *part != 0; part++) {
        if (*part == '\\') *part = '/';
    }
    path[0] = 0;
    if (want[0] == '/') {
        snprintf(path, size, "/");
    }
    for (part = strtok_r(want, "/", &next); part != NULL; part = strtok_r(NULL, "/", &next)) {
        DIR* dir = opendir(path[0] ? path : ".");
        struct dirent* e;
        int found = 0;
        if (dir == NULL) {
            return 0;
        }
        while (!found && (e = readdir(dir)) != NULL) {
            if (strcasecmp(e->d_name, part) == 0) {
                int length = strlen(path);
                snprintf(path + length, size - length, "%s%s", length > 0 && path[length - 1] != '/' ? "/" : "", e->d_name);
                found = 1;
            }
        }
        closedir(dir);
        if (!found) {
            return 0;
        }
    }
    return 1;
}

ArchBitmap* archBitmapCreateFromFile(const char* filename)
{
    char path[512];
    ArchBitmap* bm = NULL;
    UInt8* data;
    long size;
    FILE* f;

    if (!findFile(filename, path, sizeof(path)) || (f = fopen(path, "rb")) == NULL) {
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    fseek(f, 0, SEEK_SET);
    data = malloc(size > 0 ? size : 1);
    if (data != NULL && fread(data, 1, size, f) == (size_t)size) {
        bm = readBmp(data, size);
    }
    free(data);
    fclose(f);
    return bm;
}

/* Loads a bitmap of the built-in themes. The table matches the resources in blueMSX.rc. */
ArchBitmap* archBitmapCreateFromId(int id)
{
    static const struct { short light, dark; const char* name; } files[] = {
#define PAIR(id, name) { IDB_CLASSIC_##id, IDB_CLASSIC_##id##_DARK, name }
        PAIR(BG, "background"), PAIR(BGSMALL, "backgroundsmall"), PAIR(FONT, "font"), PAIR(FONT2, "font2"),
        PAIR(DISKA, "ledDiskA"), PAIR(DISKB, "ledDiskB"), PAIR(CAS, "ledCas"), PAIR(CAPS, "ledCaps"),
        PAIR(KANA, "ledKana"), PAIR(FS, "ledFs"), PAIR(AS, "ledAs"), PAIR(FPS, "fpsUnit"), PAIR(FREQ, "freqUnit"),
        PAIR(RESET, "buttonReset"), PAIR(PLAY, "buttonPlay"), PAIR(PAUSE, "buttonPause"), PAIR(STOP, "buttonStop"),
        PAIR(CART1, "buttonCart1"), PAIR(CART2, "buttonCart2"), PAIR(BTDISKA, "buttonDiskA"), PAIR(BTDISKB, "buttonDiskB"),
        PAIR(BTCAS, "buttonCas"), PAIR(BTSIZE, "buttonSize"), PAIR(BTOPTIONS, "buttonOptions"), PAIR(BTHELP, "buttonHelp"),
#undef PAIR
    };
    char path[64];
    int i;

    for (i = 0; i < (int)(sizeof(files) / sizeof(files[0])); i++) {
        if (id == files[i].light || id == files[i].dark) {
            snprintf(path, sizeof(path), "/classic%s/%s.bmp", id == files[i].dark ? "_dark" : "", files[i].name);
            return archBitmapCreateFromFile(path);
        }
    }
    return NULL;
}

ArchBitmap* archBitmapCreateScaledCopy(ArchBitmap* src, int dstWidth, int dstHeight)
{
    ArchBitmap* dst = src != NULL ? archBitmapCreate(dstWidth, dstHeight) : NULL;
    int x, y;

    for (y = 0; dst != NULL && y < dstHeight; y++) {
        const UInt32* row = src->pixels + (Int64)y * src->height / dstHeight * src->width;
        for (x = 0; x < dstWidth; x++) {
            dst->pixels[y * dstWidth + x] = row[(Int64)x * src->width / dstWidth];
        }
    }
    return dst;
}

/* The page scales complete themes, so no smoothing is needed here. */
ArchBitmap* archBitmapCreateScaledCopySmooth(ArchBitmap* src, int dstWidth, int dstHeight)
{
    return archBitmapCreateScaledCopy(src, dstWidth, dstHeight);
}

void archBitmapCopy(ArchBitmap* dst, int xDest, int yDest, ArchBitmap* src, int xSrc, int ySrc, int width, int height)
{
    int y;

    if (dst == NULL || src == NULL) {
        return;
    }
    if (xDest < 0) { xSrc -= xDest; width  += xDest; xDest = 0; }
    if (yDest < 0) { ySrc -= yDest; height += yDest; yDest = 0; }
    if (xSrc < 0)  { xDest -= xSrc; width  += xSrc;  xSrc = 0; }
    if (ySrc < 0)  { yDest -= ySrc; height += ySrc;  ySrc = 0; }
    width  = min(width,  min(dst->width  - xDest, src->width  - xSrc));
    height = min(height, min(dst->height - yDest, src->height - ySrc));
    if (width <= 0 || height <= 0) {
        return;
    }
    for (y = 0; y < height; y++) {
        memcpy(dst->pixels + (yDest + y) * dst->width + xDest, src->pixels + (ySrc + y) * src->width + xSrc, width * sizeof(UInt32));
    }
    if (dst == surface) {
        dirty.x0 = min(dirty.x0, xDest);
        dirty.y0 = min(dirty.y0, yDest);
        dirty.x1 = max(dirty.x1, xDest + width);
        dirty.y1 = max(dirty.y1, yDest + height);
    }
}

void archBitmapDraw(ArchBitmap* bm, void* dcDest, int xDest, int yDest, int xSrc, int ySrc, int width, int height)
{
    archBitmapCopy(dcDest, xDest, yDest, bm, xSrc, ySrc, width, height);
}

void archBitmapDrawMark(void* dcDest, int x, int y, int width, int height, int clipX, int clipY, int clipWidth, int clipHeight)
{
    ArchBitmap* mark = dcDest != NULL ? archBitmapCreate(1, 1) : NULL;
    int px, py;

    if (mark == NULL) {
        return;
    }
    for (py = 0; py < height; py++) {
        for (px = 0; px < width; px++) {
            int edge = px == 0 || py == 0 || px == width - 1 || py == height - 1;
            if ((px == 0 || px == width - 1) && (py == 0 || py == height - 1)) continue;
            if (x + px < clipX || y + py < clipY || x + px >= clipX + clipWidth || y + py >= clipY + clipHeight) continue;
            mark->pixels[0] = 0xff000000u | (edge ? archRGB(150, 70, 0) : archRGB(255, 140, 26));
            archBitmapCopy(dcDest, x + px, y + py, mark, 0, 0, 1, 1);
        }
    }
    archBitmapDestroy(mark);
}

/* ---- text ---------------------------------------------------------------- */

/* Used only for text without a bitmap font in the theme. The page draws it over the theme. */
struct ArchText { int height, color, right; };

EM_JS(void, themeText, (int x, int y, int width, int height, int color, int right, const char* text), {
    Module["themeText"]?.(x, y, width, height, color, right, UTF8ToString(text));
});

ArchText* archTextCreate(int height, int color, int rightAligned)
{
    ArchText* text = malloc(sizeof(ArchText));
    text->height = height;
    text->color  = color;
    text->right  = rightAligned;
    return text;
}

void archTextDestroy(ArchText* text) { free(text); }

void archTextDraw(ArchText* text, void* dcDest, int xDest, int yDest, int width, int height, char* string)
{
    if (dcDest == surface) {
        themeText(xDest, yDest, width, text->height, text->color, text->right, string);
    }
}

/* The theme fonts use Windows-1252, which matches Unicode except for 80 to 9F. */
int archTextToFontCodes(const char* utf8, char* codes, int size)
{
    const UInt8* p = (const UInt8*)utf8;
    int length = 0;
    int whole  = 1;

    size = min(size, 129);
    while (*p != 0 && length < size - 1) {
        int c = *p++;
        if (c >= 0x80) {
            int more = c >= 0xf0 ? 3 : c >= 0xe0 ? 2 : 1;
            c &= 0x3f >> more;
            while (more-- > 0 && (*p & 0xc0) == 0x80) c = c << 6 | (*p++ & 0x3f);
            if (c < 0xa0 || c > 0xff) {
                c = '?';
                whole = 0;
            }
        }
        codes[length++] = (char)c;
    }
    codes[length] = 0;
    return whole;
}

/* ---- shown theme --------------------------------------------------------- */

static ThemeCollection** themes;
static ThemeCollection*  shown;
static ThemePage*        page;

int archMenuStripHeight(void)      { return MENU_HEIGHT; }
void archSetDpiOverride(unsigned dpi) {}

static Theme* mainTheme(void)
{
    return shown == NULL ? NULL : shown->zoom[2] != NULL ? shown->zoom[2] : shown->zoom[1];
}

static void showPage(void)
{
    Theme* theme = mainTheme();
    ThemePage* now = theme != NULL ? themeGetCurrentPage(theme) : NULL;

    if (now == page) {
        return;
    }
    if (page != NULL) {
        themePageSetActive(page, NULL, 0);
    }
    page = now;
    archBitmapDestroy(surface);
    surface = page != NULL ? archBitmapCreate(page->width, page->height) : NULL;
    if (surface != NULL) {
        themePageSetActive(page, surface, 1);
        themePageUpdate(page, surface);
        themePageDraw(page, surface, NULL);
        dirty.x0 = dirty.y0 = 0;
        dirty.x1 = page->width;
        dirty.y1 = page->height;
    }
    webEvent("themePage", theme != NULL ? themeGetCurrentPageIndex(theme) : 0, 0);
}

/* Returns one line per available theme: its name, a tab and its folder. */
EMSCRIPTEN_KEEPALIVE const char* webThemes(void)
{
    static char text[16384];
    int length = 0;
    int i;

    if (themes == NULL) {
        ThemeCollection* builtin[3] = { themeClassicCreate(), themeClassicCreateDark(), NULL };
        themes = createThemeList(builtin);
    }
    for (i = 0; themes[i] != NULL && length < (int)sizeof(text) - 400; i++) {
        length += snprintf(text + length, 400, "%s\t%s\n", themes[i]->name, themes[i]->path);
    }
    return text;
}

/* Shows a page of the named theme, or no theme when the name is unknown. Returns non-zero when a
** theme is shown. */
EMSCRIPTEN_KEEPALIVE int webThemeShow(const char* name, int pageIndex)
{
    Theme* theme;
    int index;

    webThemes();
    index = getThemeListIndex(themes, name, 0);
    shown = index >= 0 && themeCollectionEnsureLoaded(themes[index]) ? themes[index] : NULL;
    theme = mainTheme();
    if (theme != NULL && pageIndex >= 0 && pageIndex < themeGetPageCount(theme)) {
        theme->currentPage = pageIndex;
    }
    showPage();
    return surface != NULL;
}

/* Returns the layout of the shown page: size [0-1], MSX screen x y w h [2-5], menu bar x y w
** [6-8], its background, focus and text colors [9-11], its height [12], the number of outline
** corners [13] and their x y pairs from [16]. */
EMSCRIPTEN_KEEPALIVE const int* webThemeLayout(void)
{
    static int out[16 + 2 * 512];
    int i;

    if (surface == NULL) {
        return NULL;
    }
    out[0]  = page->width;
    out[1]  = page->height;
    out[2]  = page->emuWinX;
    out[3]  = page->emuWinY;
    out[4]  = page->emuWinW;
    out[5]  = page->emuWinH;
    out[6]  = page->menu.x;
    out[7]  = page->menu.y;
    out[8]  = page->menu.width;
    out[9]  = (int)page->menu.color;
    out[10] = (int)page->menu.focusColor;
    out[11] = (int)page->menu.textColor;
    out[12] = MENU_HEIGHT;
    out[13] = min(page->clipPoint.count, 512);
    for (i = 0; i < out[13]; i++) {
        out[16 + i * 2]     = page->clipPoint.list[i].x;
        out[16 + i * 2 + 1] = page->clipPoint.list[i].y;
    }
    return out;
}

/* Updates the picture. Returns its changed part as x, y, width, height and RGBA pixels, or NULL
** when nothing changed. */
EMSCRIPTEN_KEEPALIVE const int* webThemeDraw(void)
{
    static int* out;
    static int  room;
    int width, height, y;

    if (surface == NULL) {
        return NULL;
    }
    themePageUpdate(page, surface);
    if (dirty.x1 <= dirty.x0) {
        return NULL;
    }
    width  = dirty.x1 - dirty.x0;
    height = dirty.y1 - dirty.y0;
    if (room < 4 + width * height) {
        room = 4 + width * height;
        out  = realloc(out, room * sizeof(int));
    }
    out[0] = dirty.x0;
    out[1] = dirty.y0;
    out[2] = width;
    out[3] = height;
    for (y = 0; y < height; y++) {
        memcpy(out + 4 + y * width, surface->pixels + (dirty.y0 + y) * surface->width + dirty.x0, width * sizeof(int));
    }
    dirty.x0 = dirty.y0 = 1 << 30;
    dirty.x1 = dirty.y1 = 0;
    return out;
}

/* Handles the pointer at x, y of the shown page. button is -1 for a move, 0 for a release and 1
** for a press. Returns the value of the slider under the pointer, or "". */
EMSCRIPTEN_KEEPALIVE const char* webThemePointer(int x, int y, int button)
{
    const char* text;

    if (surface == NULL) {
        return "";
    }
    if (button < 0)  themePageMouseMove(page, surface, x, y);
    if (button == 1) themePageMouseButtonDown(page, surface, x, y);
    if (button == 0) themePageMouseButtonUp(page, surface, x, y);
    webRunState();
    text = surface != NULL ? themePageHoverSliderText(page, x, y) : NULL;
    return text != NULL ? text : "";
}

void archThemeUpdate(Theme* theme)
{
    if (theme == mainTheme()) {
        showPage();
    }
}

void archThemeSetNext(void) { webEvent("nextTheme", 0, 0); }

/* Separate theme windows are not supported. */
void* archWindowCreate(Theme* theme, int childWindow)  { return NULL; }
void  archWindowApplyOwnership(void* window)           {}
void  archWindowStartMove(void)                        {}
void  archWindowMove(void)                             {}
void  archWindowEndMove(void)                          {}

static int byName(const struct dirent** a, const struct dirent** b) { return strcasecmp((*a)->d_name, (*b)->d_name); }

/* Only the last part of the pattern can have wildcards. The paths are sorted, because the last
** of several database files with the same hash is used. */
ArchGlob* archGlob(const char* pattern, int flags)
{
    ArchGlob* glob = calloc(1, sizeof(ArchGlob));
    const char* name = strrchr(pattern, '/');
    int type = (flags & ARCH_GLOB_DIRS) ? DT_DIR : DT_REG;
    struct dirent** found;
    char folder[256];
    int count, i;

    if (name == NULL) {
        return glob;
    }
    snprintf(folder, sizeof(folder), "%.*s", (int)(name - pattern), pattern);
    count = scandir(folder, &found, NULL, byName);
    if (count < 0) {
        return glob;
    }
    glob->pathVector = calloc(128, sizeof(char*));
    for (i = 0; i < count; i++) {
        const char* leaf = found[i]->d_name;
        if (glob->count < 100 && found[i]->d_type == type && leaf[0] != '.' &&
            fnmatch(name + 1, leaf, FNM_NOESCAPE | FNM_PERIOD | FNM_CASEFOLD) == 0) {
            char path[512];
            snprintf(path, sizeof(path), "%s/%s", folder, leaf);
            glob->pathVector[glob->count++] = strdup(path);
        }
        free(found[i]);
    }
    free(found);
    return glob;
}

void archGlobFree(ArchGlob* glob)
{
    int i;

    for (i = 0; i < glob->count; i++) free(glob->pathVector[i]);
    free(glob->pathVector);
    free(glob);
}

/* ---- requests of theme buttons to the page ------------------------------- */

#define MENU(name, id) void archShowMenu##name(int x, int y) { webEvent("menu." id, x, y); }
MENU(SpecialCart1, "special1") MENU(SpecialCart2, "special2") MENU(Reset, "reset") MENU(Help, "help") MENU(Run, "run")
MENU(File, "file") MENU(Cart1, "cart1") MENU(Cart2, "cart2") MENU(Harddisk, "harddisk") MENU(DiskA, "diskA") MENU(DiskB, "diskB")
MENU(Cassette, "cassette") MENU(Printer, "printer") MENU(Zoom, "zoom") MENU(Options, "options") MENU(Tools, "tools")
MENU(JoyPort1, "joy1") MENU(JoyPort2, "joy2")

void archUpdateMenu(int show) {}

void archShowPropertiesDialog(PropPage p)  { webEvent("settings", p, 0); }
void archShowLanguageDialog(void)          { webEvent("language", 0, 0); }
void archShowHelpDialog(void)              { webEvent("help", 0, 0); }
void archShowAboutDialog(void)             { webEvent("help", 0, 0); }
void archShowCassettePosDialog(void)       { webEvent("tapePosition", 0, 0); }
void archShowShortcutsEditor(void)         { webEvent("missing", 0, 0); }
void archShowKeyboardEditor(void)          { webEvent("missing", 0, 0); }
void archShowMixer(void)                   { webEvent("mixer", 0, 0); }
void archShowDebugger(void)                { webEvent("missing", 0, 0); }
void archShowTrainer(void)                 { webEvent("missing", 0, 0); }
void archShowMachineEditor(void)           { webEvent("machines", 0, 0); }
void archShowDirDiskSkippedDialog(int a, int b, int c) {}
void archMaximizeWindow(void)              { webEvent("fullscreen", 0, 0); }
void archMinimizeWindow(void)              {}
void archMinimizeMainWindow(void)          {}
void archCloseWindow(void)                 {}
void archQuit(void)                        {}
void archUpdateWindow(void)                { webEvent("fullscreen", 0, 0); }
void archUpdateEmuDisplayConfig(void)      { webEvent("values", 0, 0); }

/* The page opens the file later, so these return NULL as if the user had canceled. */
char* archFilenameGetOpenRom(Properties* p, int slot, RomType* type)         { webEvent("openCart", slot, 0); return NULL; }
char* archFilenameGetOpenDisk(Properties* p, int drive, int create)          { webEvent("openDisk", drive, create); return NULL; }
char* archFilenameGetOpenHarddisk(Properties* p, int drive, int create)      { webEvent("menu.harddisk", 0, 0); return NULL; }
char* archFilenameGetOpenCas(Properties* p)                                  { webEvent("openTape", 0, 0); return NULL; }
char* archFilenameGetNewCas(Properties* p)                                   { webEvent("newTape", 0, 0); return NULL; }
char* archFilenameGetSaveCas(Properties* p, int* type)                       { webEvent("saveTape", 0, 0); return NULL; }
char* archFilenameGetOpenState(Properties* p)                                { webEvent("states", 0, 0); return NULL; }
char* archFilenameGetOpenCapture(Properties* p)                              { webEvent("missing", 0, 0); return NULL; }
char* archFilenameGetSaveState(Properties* p)                                { webEvent("states", 0, 0); return NULL; }
char* archFilenameGetSaveCapture(Properties* p, const char* title, const char* dir, const char* name, const char* ext, const char* label)
{
    return NULL;
}
void* archScreenCapture(ScreenCaptureType type, int* size, int onlyBmp)      { webEvent("screenshot", 0, 0); return NULL; }
/* The page stores the save states. */
void __wrap_actionQuickSaveState(void)                                       { webEvent("quickSave", 0, 0); }
void __wrap_actionQuickLoadState(void)                                       { webEvent("quickLoad", 0, 0); }
void archScreenCaptureAs(void)                                               { webEvent("screenshot", 0, 0); }
void archRecordVideoStart(const char* name)                                  { webEvent("missing", 0, 0); }
void archRecordVideoStop(void)                                               {}
int  archRecordVideoIsActive(void)                                           { return 0; }
void archVideoCaptureSave(void)                                              { webEvent("missing", 0, 0); }
void archCaptureToastSaved(const char* path)                                 {}
void archCaptureToastInfo(const char* message)                               {}
void archReplaySaveFailure(const char* name)                                 {}
void archReplayMissing(const char* name)                                     { webEvent("missing", 0, 0); }
void archDiskQuickChangeNotify(void)                                         {}
void archForceFormFeed(void)                                                 {}

/* There is no keyboard editor, so no theme key is ever selected or configured. */
void  archKeyboardSetSelectedKey(int keyCode)  {}
char* archGetSelectedKey(void)                 { return ""; }
char* archGetMappedKey(void)                   { return ""; }
int   archKeyboardIsKeyConfigured(int keyCode) { return 0; }
int   archKeyboardIsKeySelected(int keyCode)   { return 0; }
char* archKeyconfigSelectedKeyTitle(void)      { return ""; }
char* archKeyconfigMappedToTitle(void)         { return ""; }
char* archKeyconfigMappingSchemeTitle(void)    { return ""; }

/* ---- media --------------------------------------------------------------- */

/* The linker option --wrap redirects these functions here to report an eject by a theme button. */
void __real_updateExtendedRomName(int slot, char* name, char* zip);
void __real_updateExtendedDiskName(int drive, char* name, char* zip);
void __real_updateExtendedCasName(int deck, char* name, char* zip);

void __wrap_updateExtendedRomName(int slot, char* name, char* zip)
{
    __real_updateExtendedRomName(slot, name, zip);
    if (name[0] == 0) webEvent("ejectCart", slot, 0);
}
void __wrap_updateExtendedDiskName(int drive, char* name, char* zip)
{
    __real_updateExtendedDiskName(drive, name, zip);
    if (name[0] == 0 && drive < 2) webEvent("ejectDisk", drive, 0);
}
void __wrap_updateExtendedCasName(int deck, char* name, char* zip)
{
    __real_updateExtendedCasName(deck, name, zip);
    if (name[0] == 0 && deck == 0) webEvent("ejectTape", 0, 0);
}
int   insertCartridge(Properties* p, int d, const char* n, const char* z, RomType t, int start)    { return 0; }
int   insertDiskette(Properties* p, int d, const char* n, const char* z, int start)                { return 0; }
int   insertCassette(Properties* p, int d, const char* n, const char* z, int start)                { return 0; }

/* Plugin windows, the Windows timers and stopping a step back are not supported. */
void* archObjectCreate(char* id, void* window, int x, int y, int width, int height, LONG_PTR a, LONG_PTR b) { return NULL; }
void  archObjectDestroy(char* id, void* object)                                                             {}
unsigned long long int rdtsc_get_timer(int timer)                                                           { return 0; }
int   emulatorBackStepStopSoon(void)                                                                        { return 0; }
