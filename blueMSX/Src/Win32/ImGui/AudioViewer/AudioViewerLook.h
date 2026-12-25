/*****************************************************************************
**
** Sizes, times and colours of the Audio Viewer.
** Copyright (C) 2026 Hesoten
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
#ifndef AUDIO_VIEWER_LOOK_H
#define AUDIO_VIEWER_LOOK_H

#include "imgui.h"
#include "Sound/ChipInfo.h"
#include "Sound/SoundColours.h"
#include "Sound/SoundText.h"

/* What decides how the Audio Viewer looks, but for the text and what it has as the Detailed Mixer. Sizes are px at 96 DPI
** before SIZE, times are seconds. */
namespace sound {
namespace look {

constexpr float SIZE = 1.04f;           /* of every size here but hairlines, at a zoom of 100 % */
constexpr float HAIRLINE = 1.3f;        /* a hairline is the scale divided by this, rounded, at least 1 px */
constexpr int   WINDOW_WIDTH = 640, WINDOW_HEIGHT = 752;    /* px at 96 DPI */

/* ---- window and panels ---- */
constexpr float GAP = PANEL_GAP / SIZE, PANEL_HEAD = HEADING_HEIGHT / SIZE, PANEL_ROUND = PANEL_CORNER / SIZE, COLUMN_MIN = 540;
constexpr float PANEL_PAD = 6;
constexpr float TILE_GAP = 5, TILE_HEAD = 18, TILE_PAD = 5, TILE_PAD_TOP = 2, TILE_ROUND = 5, SOURCES_GAP = 4;
constexpr float WELL_HEIGHT = 50, WELL_ROUND = 2;
constexpr float NARROW_PANEL = 430;       /* a panel this wide or less puts three tiles in a row */
constexpr float LAMP = 6;
constexpr float IDLE_ALPHA = 0.42f;

/* ---- waves of the PSG and the SCC: the present one in front, the earlier ones receding up and to the right ---- */
constexpr float TRAIL_TIME = 0.8f;      /* how long an earlier wave is shown */
constexpr float TRAIL_RATE = 15;        /* waves kept a second */
constexpr int   TRAIL_MAX = 16;         /* above TRAIL_TIME * TRAIL_RATE */
constexpr int   TRAIL_FINE = 41;        /* an earlier wave of more points is drawn with a third of them */
constexpr float TRAIL_STRENGTH = 0.58f, TRAIL_FADE = 1.3f;
constexpr float TRAIL_SHRINK = 0.62f;   /* size of the oldest wave */
constexpr float TRAIL_RISE = 15;        /* how far it stands above the front one */
constexpr float TRAIL_VANISH = 1.12f;   /* where the earlier waves would shrink to a point, in well widths */
constexpr float WAVE_HEIGHT = 18;       /* half the height of a full wave */
constexpr float WAVE_LEFT = 2, WAVE_RIGHT = 15, WAVE_FOOT = 2;
constexpr float ENVELOPE_WAVE_HZ = 20;  /* an envelope repeating this fast is drawn as the wave */

/* ---- SCC ---- */
constexpr float SCC_GREY = 0.44f;       /* strength of the wave in the registers */
constexpr float SCC_LINK = 0.75f;       /* strength of the bracket under channels 4 and 5 */
constexpr float SCC_COOL = 0.5f;        /* a rewritten step glows this long */
constexpr int   SCC_GLOW_CHANGE = 12;   /* the least change of a value, of 256, that glows */
constexpr float SCC_GLOW_TIRE = 0.5f;   /* a step rewritten again within about this time glows less */
constexpr float SCC_GLOW_BACK = 0.54f, SCC_GLOW_FRONT = 1.08f;

/* ---- noise and envelope of the PSG ---- */
constexpr float NOISE_TIME = 0.004f;    /* of the noise across a well; with a tone, one period of that instead */
constexpr float NOISE_RATE = 15;        /* pictures of the noise a second: at every frame it only flickers */
constexpr float NOISE_DENSE = 0.33f;     /* strength where pulses are narrower than the line */
constexpr float ENV_DOT_RADIUS = 2.6f;
constexpr float ENV_DOT_MAX_HZ = 15;    /* sweeps a second a dot can still follow */
constexpr float SCALE_INSET = 5;

/* ---- keyboard ---- */
constexpr float KEYS_HEIGHT = 48, KEYS_STRIP = 12, KEYS_OCTAVE_MIN = 35;
constexpr int   KEYS_OCTAVES_MAX = 8, KEYS_LOWEST = 24;
constexpr float KEY_BLACK_LENGTH = 0.62f, KEY_BLACK_WIDTH = 0.6f;
constexpr float KEY_LEVEL_MIN = 0.8f;   /* strength of the quietest sounding key against the loudest */
constexpr float KEY_LEVEL_FULL = 0.6f;  /* the level that counts as loudest */
constexpr float KEY_RELEASE = 0.07f;    /* a released key is dark after this */
constexpr float KEY_RELEASE_FROM = 0.45f;   /* its strength as it is released */
constexpr float KEY_REPEAT_RISE = 0.2f; /* a level that rises this much at once is the same key struck again */
constexpr float KEY_REPEAT_DIP = 0.04f, KEY_REPEAT_FROM = 0.35f;    /* it then starts this weak for this long */
constexpr float KEYS_STAY = 3;          /* narrow keyboards moved up for a note go back this long after the last such one */
constexpr float KEY_DETUNE_CENTS = 10;  /* from here on a tick shows the offset */

/* ---- FM ---- */
constexpr float FM_DIAGRAM_HEIGHT = 32, FM_ENVELOPE_HEIGHT = 26, FM_WAVE_MIN = 40, FM_WAVE_GAP = 6;
constexpr float FM_DIAGRAM_WIDTH = 100, FM_DIAGRAM_MIN = 68, FM_DIAGRAM_SHARE = 0.6f;  /* beside a wave: part of a tile, within the two */
constexpr float FM_BOX_WIDTH = 36, FM_BOX_NARROW = 21, FM_BOX_HEIGHT = 16, FM_METER_WIDTH = 4;
constexpr float FM_LINK = 10, FM_LINK_MIN = 5;      /* between two boxes, less only where four stand in a row without the room */
constexpr float FM_BOX_LETTERED = 26;   /* a box this wide has its name beside the wave */
constexpr float FM_FEEDBACK_THIN = 0.6f, FM_FEEDBACK_STEP = 0.3f;   /* width of the feedback's loop, and more for each step */
constexpr float FM_SPAN = 1.2f, FM_KEY_OFF = 0.6f;  /* an envelope's curve: its whole length, and where the key is let go */
constexpr float FM_ATTACK = 0.12f, FM_DECAY = 0.4f, FM_RELEASE = 0.5f;  /* its parts at the slowest rate */
constexpr float FM_FLASH = 0.08f;       /* a struck pad shines this long, however short the sound */
constexpr float FM_QUIET_DB = 40;       /* a modulator this weak does not change the note */
constexpr float FM_RESTING = 0.45f;     /* strength of a silent channel's picture */
constexpr float FM_DOT_RADIUS = 2.8f, FM_SILENT = 0.004f;   /* the last is an amplitude */
/* Box fill: a heard operator's at silence, what full level adds to it, and a modulator's at full strength. */
constexpr float FM_HEARD_FILL = 0.12f, FM_HEARD_LEVEL = 0.5f, FM_MODULATOR_FILL = 0.3f;
constexpr float FOUR_DIAGRAM_HEIGHT = 52, FOUR_WAVE_HEIGHT = 34;    /* tiles of four operators */
constexpr float SMALL_DIAGRAM_HEIGHT = 24, SMALL_ENVELOPE_HEIGHT = 26, SMALL_WAVE_HEIGHT = 36;
constexpr float PAIR_WIDE = 140, PAIR_DIAGRAM_WIDTH = 106;   /* a tile this wide puts a pair's envelopes beside its diagram */
constexpr float GROUP_LABEL = 16, PAD_HEIGHT = 26, PAD_STRENGTH = 0.85f;

/* ---- samples ---- */
constexpr float MEMORY_ROW = 17, MEMORY_BAR = 10, MEMORY_GAP = 3, MEMORY_NAME = 32;
constexpr float SAMPLE_HEIGHT = 34, WAVE_SAMPLE_HEIGHT = 40, CELL_HEIGHT = 42;
constexpr float SAMPLE_AGAIN = 0.25f;   /* a sample struck again is read again after this, as its memory may have changed */
constexpr unsigned SAMPLE_LONG = 32768; /* bytes; a longer one waits that long after the last one read too */

/* ---- the output, and the waves of chips shown as a whole ---- */
constexpr float OUTPUT_HEIGHT = 41, OUTPUT_GAP = 1.5f, OUTPUT_METER = 84, OUTPUT_LAMP_HEIGHT = 8;
constexpr float OUTPUT_FULL = 0.25f;    /* of full scale: drawn at full height, as music seldom goes higher */
constexpr float OUTPUT_CURVE = 0.6f;    /* power of the peak that gives the height */
constexpr int   OUTPUT_BEHIND = 140;    /* alpha of the wave of R behind that of L, when they are drawn over each other */
constexpr float OUTPUT_WAVE_MIN = 60;   /* narrower than this the meter goes, then the name */
constexpr float CAPTURE_TIME = 0.008f;  /* seconds across a tile, for a channel played as samples */
constexpr float CAPTURE_SILENT = 0.02f; /* of a voice's full volume: below it a channel played as samples is silent */
constexpr float CHIP_WAVE_HEIGHT = 44;
constexpr float CHIP_FULL = 2;          /* a chip's output of this is drawn at full height: the mixer turns it down a lot */

/* ---- spectrum ---- */
constexpr float SPECTRUM_HEIGHT = 62, SPECTRUM_SCALE = 13;
constexpr float SPECTRUM_LOW = 40, SPECTRUM_HIGH = 20000;   /* Hz at the ends */
constexpr float SPECTRUM_FINE_TO = 300, SPECTRUM_COARSE_FROM = 500;     /* Hz; in between the fine and the quick measurement mix */
constexpr float SPECTRUM_FLOOR = -54, SPECTRUM_TOP = -22;   /* dB below a sine of full scale: what loud songs reach */
constexpr float SPECTRUM_TILT = 1;      /* dB an octave added upwards from 1 kHz, on top of the 3 that bars of equal pitch width give */
constexpr float SPECTRUM_RISE = 28, SPECTRUM_FALL = 1.5f;   /* a second */
constexpr float SPECTRUM_HOLD = 0.45f, SPECTRUM_PEAK_FALL = 0.7f;
constexpr float SPECTRUM_WIDE = 480, SPECTRUM_MIDDLE = 350; /* from here on 48 and 36 bars, else 28 */
constexpr float SPECTRUM_STRENGTH = 0.85f;

/* ---- PAN of a channel ---- */
constexpr float PAN_DOT_RADIUS = 2.5f, PAN_INSET = 8, PAN_FROM_BOTTOM = 3;

}

}

#endif
