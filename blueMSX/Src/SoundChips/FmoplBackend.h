/*****************************************************************************
**
** Fmopl-backed Y8950 backend (original blueMSX backend).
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
#ifndef FMOPL_BACKEND_H
#define FMOPL_BACKEND_H

#include "Y8950BackendBase.h"

extern "C" {
#include "AudioMixer.h"
#include "Board.h"
#include "Fmopl.h"
}

class FmoplBackend : public Y8950BackendBase
{
public:
    /* ref is forwarded to OPLCreate so Fmopl can pass it back to
    ** y8950GetNoteOn / y8950TimerSet / y8950TimerStart (those callbacks
    ** route to the host Y8950 struct that owns the ykIo + this
    ** backend). */
    FmoplBackend(void* ref);
    virtual ~FmoplBackend();

    virtual void   reset();
    virtual void   setSampleRate(UInt32 rate);
    virtual Int32* updateBuffer(UInt32 count);

    virtual void   writeIo(int port, UInt8 value);
    virtual UInt8  readIo(int port);
    virtual UInt8  peekIo(int port);
    virtual UInt8  readReg(int reg);

    virtual void   saveState();
    virtual void   loadState();

    virtual const UInt8* getAdpcmRam(UInt32* size_out);
    virtual void   copyAdpcmRamFrom(const UInt8* src, UInt32 len);

    virtual void   onTimerOverflow(int timer_idx);
    virtual bool   irqPending();

    virtual bool   setVoices(struct MixerVoices* voices, bool active);
    virtual float  readOperators(struct SoundFmState& fm, struct SoundAdpcmState& pcm) const;

private:
    void        syncAdpcm();
    void        restartCursor();
    void        armEos();
    static void onEosTimer(void* ref, UInt32 time);
    UInt32      callRate() const;

    void*       hostRef;       /* opaque Y8950 host pointer used by Fmopl callbacks */
    FM_OPL*     opl;
    UInt32      rate;          /* mixer sample rate */
    /* Resampling state (chip-rate -> output-rate, linear) */
    Int32       off;
    Int32       s1, s2;
    Int32       buffer[AUDIO_MONO_BUFFER_SIZE];
    BoardTimer* eosTimer;
    /* ADPCM position the CPU sees, kept in emulated time; the chip's own
    ** position follows the rendered audio. */
    UInt32      curAddr, curStep;
    UInt8       curFlag;
    UInt32      curBase;       /* board time the cursor is up to */
    UInt32      curRem;        /* board cycles left over, times callRate() */
};

#endif
