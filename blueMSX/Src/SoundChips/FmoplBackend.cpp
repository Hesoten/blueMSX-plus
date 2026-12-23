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
#include "FmoplBackend.h"
extern "C" {
#include "SaveState.h"
#include "SoundState.h"
extern void* cur_chip;  /* Fmopl.c global: cached active chip pointer */
void OPL_STATUS_SET(FM_OPL* OPL, int flag);
}
#include <cstring>

#define FREQUENCY  3579545
#define SAMPLERATE (FREQUENCY / 72)

FmoplBackend::FmoplBackend(void* ref)
    : hostRef(ref), opl(NULL), rate(SAMPLERATE),
      off(0), s1(0), s2(0), eosTimer(NULL),
      curAddr(0), curStep(0), curFlag(0), curBase(boardSystemTime()), curRem(0)
{
    memset(buffer, 0, sizeof(buffer));
    /* hostRef is forwarded so fmopl's y8950GetNoteOn sees the host. */
    opl = OPLCreate(OPL_TYPE_Y8950, FREQUENCY, SAMPLERATE, 256, hostRef);
    OPLSetOversampling(opl, boardGetY8950Oversampling());
    OPLResetChip(opl);
    /* arrivedFlag then marks a sample that played to its end, unlike eos,
    ** which a reset or a bad address also sets. */
    opl->deltat->flagMask = 0x10;
    eosTimer = boardTimerCreate(onEosTimer, this);
    restartCursor();
}

FmoplBackend::~FmoplBackend()
{
    if (eosTimer) boardTimerDestroy(eosTimer);
    if (opl) OPLDestroy(opl);
}

/* Y8950UpdateOne calls per second, as updateBuffer makes them. */
UInt32 FmoplBackend::callRate() const
{
    return SAMPLERATE > rate ? SAMPLERATE : rate;
}

void FmoplBackend::restartCursor()
{
    YM_DELTAT* d = opl->deltat;
    curAddr = d->now_addr;
    curStep = d->now_step;
    curFlag = d->flag;
}

/* Steps the CPU-side ADPCM position as YM_DELTAT_ADPCM_CALC would for the
** calls due by now, so the end of a sample follows emulated time. */
void FmoplBackend::syncAdpcm()
{
    YM_DELTAT* d = opl->deltat;
    UInt32 now = boardSystemTime();
    UInt64 total = (UInt64)(now - curBase) * callRate() + curRem;
    UInt64 n = total / boardFrequency();
    curRem  = (UInt32)(total % boardFrequency());
    curBase = now;

    while (n > 0 && curFlag && d->step != 0) {
        UInt64 step = d->step;
        UInt64 s    = curStep + n * step;
        UInt64 last = (UInt64)d->end << 1;
        UInt64 m    = curAddr > last ? 1 : last + 2 - curAddr;
        if ((s >> 16) < m) {
            curAddr += (UInt32)(s >> 16);
            curStep  = (UInt32)(s & 0xffff);
            break;
        }
        UInt64 c = ((m << 16) - curStep + step - 1) / step;
        curStep  = (UInt32)((curStep + c * step) & 0xffff);
        curAddr += (UInt32)(m - 1);
        n -= c;
        if (d->portstate & 0x10) {
            curAddr = (d->start << 1) + 1;
            d->eos  = 0;
        }
        else {
            curFlag = 0;
            d->eos  = 1;
            OPL_STATUS_SET(opl, 0x10);
        }
    }
}

/* Wakes at the end of the sample, and at least once a second while it plays
** so the 32-bit board time never wraps unseen. */
void FmoplBackend::armEos()
{
    YM_DELTAT* d = opl->deltat;
    boardTimerRemove(eosTimer);
    if (!curFlag || d->step == 0) return;
    UInt64 ticks = boardFrequency();
    if (!(d->portstate & 0x10)) {
        UInt64 step = d->step;
        UInt64 last = (UInt64)d->end << 1;
        UInt64 m    = curAddr > last ? 1 : last + 2 - curAddr;
        UInt64 c    = ((m << 16) - curStep + step - 1) / step;
        if (c <= (UInt64)callRate() * 2) {
            UInt64 t = (c * boardFrequency() - curRem + callRate() - 1) / callRate();
            if (t < ticks) ticks = t;
        }
    }
    boardTimerAdd(eosTimer, curBase + (UInt32)ticks);
}

void FmoplBackend::onEosTimer(void* ref, UInt32 /*time*/)
{
    FmoplBackend* self = (FmoplBackend*)ref;
    self->syncAdpcm();
    self->armEos();
}

void FmoplBackend::reset()
{
    boardTimerRemove(eosTimer);
    OPLResetChip(opl);
    off = 0;
    s1  = 0;
    s2  = 0;
    restartCursor();
    curBase = boardSystemTime();
    curRem  = 0;
}

void FmoplBackend::setSampleRate(UInt32 newRate)
{
    syncAdpcm();
    rate = newRate;
    armEos();
}

float FmoplBackend::readOperators(SoundFmState& fm, SoundAdpcmState& pcm) const
{
    pcm.size = (UInt32)opl->deltat->memory_size;
    return OPLReadState(opl, &fm, &pcm);
}

bool FmoplBackend::setVoices(struct MixerVoices* v, bool active)
{
    opl->voices = active ? v : NULL;
    if (opl->voices != NULL) {
        /* Levels are summed as outd / 1024; the output is that * 9 / 10. */
        opl->voices->scale = 0.9f;
    }
    return true;
}

Int32* FmoplBackend::updateBuffer(UInt32 count)
{
    if (opl->voices != NULL) {
        /* Rhythm mode takes FM 7-9; without it the rhythm voices are idle. */
        opl->voices->idle = (opl->rythm & 0x20) ? 0x1C0u : 0x3E00u;
    }
    /* The CPU sees the end of a sample when the cursor gets there. */
    YM_DELTAT* d = opl->deltat;
    UInt8 eos     = d->eos;
    UInt8 arrived = d->arrivedFlag;
    for (UInt32 i = 0; i < count; i++) {
        if (SAMPLERATE > rate) {
            off -= SAMPLERATE - (Int32)rate;
            s1 = s2;
            s2 = Y8950UpdateOne(opl);
            if (off < 0) {
                off += (Int32)rate;
                s1 = s2;
                s2 = Y8950UpdateOne(opl);
            }
            buffer[i] = (s1 * (off / 256) + s2 * (((Int32)SAMPLERATE - off) / 256)) / (SAMPLERATE / 256);
        }
        else {
            buffer[i] = Y8950UpdateOne(opl);
        }
    }
    d->eos         = eos;
    d->arrivedFlag = arrived;
    return buffer;
}

void FmoplBackend::writeIo(int port, UInt8 value)
{
    UInt8 reg = opl->address;
    bool adpcmReg = (port & 1) && reg >= 0x07 && reg <= 0x12;
    if (adpcmReg || ((port & 1) && reg == 0x04)) syncAdpcm();
    OPLWrite(opl, port, value);
    if (adpcmReg) {
        if (reg == 0x07 && (value & 0x81)) restartCursor();
        armEos();
    }
}

UInt8 FmoplBackend::readIo(int port)
{
    if (!(port & 1) || opl->address == 0x0f) syncAdpcm();
    return (UInt8)OPLRead(opl, port);
}

UInt8 FmoplBackend::peekIo(int port)
{
    return (UInt8)OPLPeek(opl, port);
}

UInt8 FmoplBackend::readReg(int reg)
{
    return (UInt8)opl->regs[reg];
}

/* fmopl_host = resampler state only (chip + timer live elsewhere). */
void FmoplBackend::saveState()
{
    YM_DELTAT* d = opl->deltat;
    SaveState* state = saveStateOpenForWrite("fmopl_host");
    saveStateSet(state, "off",  off);
    saveStateSet(state, "s1",   s1);
    saveStateSet(state, "s2",   s2);
    saveStateClose(state);

    /* The audio's ADPCM position; the chip sections hold the one the CPU sees,
    ** which older builds also read. */
    state = saveStateOpenForWrite("fmopl_adpcm");
    saveStateSet(state, "au_valid",    1);
    saveStateSet(state, "au_now_addr", d->now_addr);
    saveStateSet(state, "au_now_step", d->now_step);
    saveStateSet(state, "au_flag",     d->flag);
    saveStateSet(state, "cur_rem",     curRem);
    saveStateSet(state, "cur_base",    curBase);
    saveStateClose(state);

    UInt32 auAddr  = d->now_addr;
    UInt32 auStep  = d->now_step;
    UInt8  auFlag  = d->flag;
    UInt8  arrived = d->arrivedFlag;
    d->now_addr    = curAddr;
    d->now_step    = curStep;
    d->flag        = curFlag;
    d->arrivedFlag = 0;

    Y8950SaveState(opl);
    YM_DELTAT_ADPCM_SaveState(d);

    d->now_addr    = auAddr;
    d->now_step    = auStep;
    d->flag        = auFlag;
    d->arrivedFlag = arrived;
}

void FmoplBackend::loadState()
{
    YM_DELTAT* d = opl->deltat;
    UInt32 now = boardSystemTime();
    int    auValid = 0;
    UInt32 auAddr = 0, auStep = 0, auFlag = 0;
    UInt32 rem = 0, base = now;

    /* Reset resampler state so a mid-session load starts clean. */
    off = 0;
    s1  = 0;
    s2  = 0;

    SaveState* state = saveStateOpenForRead("fmopl_host");
    if (!saveStateIsEmpty(state)) {
        off  = saveStateGet(state, "off",  0);
        s1   = saveStateGet(state, "s1",   0);
        s2   = saveStateGet(state, "s2",   0);
    }
    saveStateClose(state);

    state = saveStateOpenForRead("fmopl_adpcm");
    auValid = saveStateGet(state, "au_valid", 0);
    if (auValid) {
        auAddr = saveStateGet(state, "au_now_addr", 0);
        auStep = saveStateGet(state, "au_now_step", 0);
        auFlag = saveStateGet(state, "au_flag",     0);
        rem    = saveStateGet(state, "cur_rem",     0);
        base   = saveStateGet(state, "cur_base",    now);
    }
    saveStateClose(state);

    /* Y8950LoadState / YM_DELTAT_ADPCM_LoadState detect empty sections
    ** internally and leave the chip at ctor state; pre-probing would
    ** desync the SaveState per-name index counter. */
    int loadedChip = Y8950LoadState(opl);
    YM_DELTAT_ADPCM_LoadState(d);
    loadHadOwnState_ = (loadedChip != 0);

    /* States saved by earlier builds after a machine restart can hold a step
    ** slowed by the oversampling, so it is derived from delta again; a step
    ** of 0 means a reset since the last delta write and stays. */
    if (d->step != 0) {
        d->step = (UINT32)((DoubleT)(d->delta * (1 << (YM_DELTAT_SHIFT - 16))) * d->freqbase);
        d->volume_w_step = (INT32)((DoubleT)d->volume * d->step / (1 << YM_DELTAT_SHIFT));
    }

    if (loadedChip) {
        /* Recover save's oversampling from FN_TABLE[256] (=262144/osc)
        ** so chip rate matches the loaded tables -- ctor races
        ** boardSetY8950Oversampling and may have set the wrong rate. */
        if (opl->FN_TABLE[256] > 0) {
            int saveOsc = (int)(262144u / opl->FN_TABLE[256]);
            if (saveOsc < 1) saveOsc = 1;
            if (saveOsc != opl->rate / opl->baseRate) {
                OPLSetOversampling(opl, saveOsc);
            }
        }
    }

    /* Fmopl caches per-chip statics keyed by `cur_chip == OPL`. */
    cur_chip = NULL;

    /* Old states hold flagMask 0. The timer is not saved, and a rewind
    ** has also dropped it. */
    d->flagMask = 0x10;
    restartCursor();
    if (auValid) {
        d->now_addr = auAddr;
        d->now_step = auStep;
        d->flag     = (UInt8)auFlag;
    }
    /* An older build rendered this end but had not raised its EOS yet. */
    bool arrived = (d->arrivedFlag & 0x10) != 0;
    d->arrivedFlag = 0;

    if (rem >= boardFrequency()) rem = 0;
    curBase = base;
    curRem  = rem;
    if (arrived) OPL_STATUS_SET(opl, 0x10);
    syncAdpcm();
    armEos();
}

const UInt8* FmoplBackend::getAdpcmRam(UInt32* size_out)
{
    if (size_out) *size_out = (UInt32)opl->deltat->memory_size;
    return (const UInt8*)opl->deltat->memory;
}

void FmoplBackend::copyAdpcmRamFrom(const UInt8* src, UInt32 len)
{
    /* RAM lives in the dispatcher's y8950_adpcm_ram section. */
    if (!src || !opl || !opl->deltat || !opl->deltat->memory) return;
    UInt32 cap = (UInt32)opl->deltat->memory_size;
    if (cap == 0) return;
    if (len > cap) len = cap;
    memcpy(opl->deltat->memory, src, len);
}

void FmoplBackend::onTimerOverflow(int timer_idx)
{
    (void)OPLTimerOver(opl, timer_idx);
}

bool FmoplBackend::irqPending()
{
    return (opl->status & 0x80) != 0;
}
