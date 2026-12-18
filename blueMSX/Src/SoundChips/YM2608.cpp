/*****************************************************************************
**
** YM2608 (OPNA) sound chip on top of ymfm.
** Copyright (C) 2026 madscient
**
** Modified 2026 by Hesoten for blueMSX+ fork.
** See https://github.com/Hesoten/blueMSX-plus for change history.
**
** The chip itself is ymfm (BSD-3-Clause, Aaron Giles), at the version its
** ymfm/README.md names. This file only connects it to the board and mixer.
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
#include "YM2608.h"
#include "ymfm/ymfm_opn.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <vector>
extern "C" {
#include "Board.h"
#include "AY8910.h"
#include "SaveState.h"
#include "SoundState.h"
}

#define RHYTHM_ROM_SIZE 0x2000

/* What each stream is multiplied by before the mixer, which divides by 4096
** after a channel volume of at most 1024 and clamps the sum to 16 bits:
** FM with ADPCM-A and ADPCM-B, and the three SSG voices. */
#define FM_GAIN         16
#define SSG_GAIN        6

/* FM 1-6, ADPCM-A's six rhythm sounds, ADPCM-B; then the SSG's three. */
static const char* const fmVoiceNames[13] = {
    "1", "2", "3", "4", "5", "6", "BD", "SD", "TOP", "HH", "TOM", "RIM", "ADPCM"
};
static const UInt8 fmVoiceGroups[13] = {
    MIXER_VOICE_FM, MIXER_VOICE_FM, MIXER_VOICE_FM, MIXER_VOICE_FM, MIXER_VOICE_FM, MIXER_VOICE_FM,
    MIXER_VOICE_RHYTHM, MIXER_VOICE_RHYTHM, MIXER_VOICE_RHYTHM,
    MIXER_VOICE_RHYTHM, MIXER_VOICE_RHYTHM, MIXER_VOICE_RHYTHM, MIXER_VOICE_ADPCM
};
static const char* const ssgVoiceNames[3] = { "A", "B", "C" };
static const UInt8 ssgVoiceGroups[3] = { MIXER_VOICE_TONE, MIXER_VOICE_TONE, MIXER_VOICE_TONE };

/* The windowed sinc of the rate conversion: how many zero crossings it
** reaches to each side, counted at the lower of the two rates, and into how
** many steps a mixer sample period is divided to tell where a mixer sample
** falls between two chip samples. Coefficients carry 14 bits, so that a
** 16-bit sample times the sum of their magnitudes stays within 32 bits. */
#define SINC_ZERO_CROSSINGS 12
#define SINC_STEPS          1024
#define SINC_COEF_BITS      14

/* ymfm's saved state carries no mark of its layout, so the state says which
** one it holds. Layout 1, which a state without the mark has, keeps the
** ADPCM-B channel in nine values of which seven mean something else now. */
#define CHIP_STATE_LAYOUT   2

/* The ADPCM-B copies beside the one the CPU sees read the memory as it
** does, through the host, and never write it. */
class Ym2608ListenBus : public ymfm::ymfm_interface {
public:
    Ym2608ListenBus(ymfm::ymfm_interface& host) : host(host) {}

    uint8_t ymfm_external_read(ymfm::access_class type, uint32_t address) override
    {
        return host.ymfm_external_read(type, address);
    }
    void ymfm_external_write(ymfm::access_class type, uint32_t address, uint8_t data) override {}

private:
    ymfm::ymfm_interface& host;
};

/* ym2608::generate() brings FM+ADPCM and the SSG to one common rate by
** repeating and averaging samples. Its protected members let the two parts
** be clocked apart, each at the rate the chip produces it at, without
** changing ymfm. */
class Ym2608Chip : public ymfm::ym2608 {
public:
    Ym2608Chip(ymfm::ymfm_interface& intf, ymfm::ymfm_interface& listenBus) :
        ymfm::ym2608(intf), heard(listenBus), probe(listenBus),
        heardFirst(0), heardCount(0), heardHasPending(false) {}

    /* clock_fm_and_adpcm() with the heard ADPCM-B in place of m_adpcm_b,
    ** which the CPU sees and which runs on board time instead. Keep the
    ** two in step when ymfm changes. voices: NULL, or the 13 to sum apart. */
    void clockFm(Int16* sample, MixerVoices* voices, bool active, bool metered)
    {
        uint32_t fmmask = ymfm::bitfield(m_irq_enable, 7) ? 0x3f : 0x07;
        uint8_t ended = heard.status() & ymfm::adpcm_b_channel::STATUS_EOS;
        uint32_t envCounter;

        feedHeard();
        envCounter = m_fm.clock(fm_engine::ALL_CHANNELS);
        if (ymfm::bitfield(envCounter, 0, 2) == 0) {
            m_adpcm_a.clock(ymfm::bitfield(envCounter, 2) ? 0x0f : 0x3f);
        }
        heard.clock();
        if (voices == NULL) {
            m_fm.output(m_last_fm.clear(), 1, 32767, fmmask);
            m_adpcm_a.output(m_last_fm, 0x3f);
            heard.output(m_last_fm, 1);
        }
        else {
            sumVoices(fmmask, voices, active, metered);
        }
        m_last_fm.clamp16();

        sample[0] = (Int16)m_last_fm.data[0];
        sample[1] = (Int16)m_last_fm.data[1];

        /* Fed by the CPU, the heard copy runs dry when the CPU side has not
        ** taken the next byte yet, as below 100 % speed; it goes on from
        ** where the CPU side is. */
        if (!ended && (heard.status() & ymfm::adpcm_b_channel::STATUS_EOS) != 0 && !heard.regs().external()) {
            followAdpcmB();
        }
    }

    /* The sides FM 1-6, ADPCM-A 1-6 and ADPCM-B go out on, from their output bits. */
    void voiceSides(MixerVoices* voices)
    {
        int v;

        for (v = 0; v < 6; v++) {
            uint32_t fm = m_fm.regs().channel_offset(v), a = ymfm::adpcm_a_registers::channel_offset(v);
            mixerVoiceSides(voices, v, m_fm.regs().ch_output_0(fm) ? 4096 : 0, m_fm.regs().ch_output_1(fm) ? 4096 : 0);
            mixerVoiceSides(voices, 6 + v, m_adpcm_a.regs().ch_pan_left(a) ? 4096 : 0, m_adpcm_a.regs().ch_pan_right(a) ? 4096 : 0);
        }
        mixerVoiceSides(voices, 12, heard.regs().pan_left() ? 4096 : 0, heard.regs().pan_right() ? 4096 : 0);
    }

    /* The same sum one voice at a time, each with its gain: FM 1-6, ADPCM-A
    ** 1-6, ADPCM-B. Every part only adds into the output and a channel
    ** clamps only itself, so at unity gain the total is unchanged. */
    void sumVoices(uint32_t fmmask, MixerVoices* voices, bool active, bool metered)
    {
        int v;

        m_last_fm.clear();
        for (v = 0; v < 13; v++) {
            fm_engine::output_data part;

            part.clear();
            if (v < 6) {
                m_fm.output(part, 1, 32767, fmmask & (1u << v));
            }
            else if (v < 12) {
                m_adpcm_a.output(part, 1u << (v - 6));
            }
            else {
                heard.output(part, 1);
            }
            if (active) {
                part.data[0] = (int32_t)(((Int64)part.data[0] * voices->gain[v]) >> 12);
                part.data[1] = (int32_t)(((Int64)part.data[1] * voices->gain[v]) >> 12);
            }
            if (metered) {
                /* A voice goes out at one level to each side it is panned to. */
                mixerMeterVoice(voices, v, part.data[0] != 0 ? part.data[0] : part.data[1]);
            }
            m_last_fm.data[0] += part.data[0];
            m_last_fm.data[1] += part.data[1];
        }
        if (metered) {
            voices->samples++;
        }
    }

    /* For the tool windows: all but the counted keys. sampleHz: FM samples a second. */
    void readFm(SoundFmState& out, double sampleHz)
    {
        static const UInt8 stages[8] = { SOUND_DECAY, SOUND_ATTACK, SOUND_DECAY, SOUND_SUSTAIN, SOUND_RELEASE, SOUND_RELEASE };
        const auto& regs = m_fm.regs();

        out.channels     = 6;
        out.drums        = 6;
        out.panned       = 1;
        out.opm          = 1;
        out.rhythm       = 1;
        out.sampledDrums = 1;
        for (int i = 0; i < 6; i++) {
            auto*           from = m_fm.debug_channel(i);
            SoundFmChannel& c    = out.ch[i];
            uint32_t at = from->choffs(), freq = regs.ch_block_freq(at);
            bool     left = regs.ch_output_0(at) != 0, right = regs.ch_output_1(at) != 0;

            c.operators  = 4;
            c.fnum       = freq & 0x7ff;
            c.block      = (UInt8)(freq >> 11);
            c.hz         = (float)((double)(c.fnum << c.block) / 2 * sampleHz / (1 << 20));
            c.connection = (UInt8)regs.ch_algorithm(at);
            c.feedback   = (UInt8)regs.ch_feedback(at);
            c.pan        = left && right ? 0 : left ? -100 : right ? 100 : SOUND_PAN_NONE;
            c.idle       = i >= 3 && !sixFmChannels();
            for (int n = 0; n < 4; n++) {
                auto*            slot  = from->debug_operator(n);
                SoundFmOperator& op    = c.op[n];
                uint32_t         r     = slot->opoffs(), level = slot->debug_eg_attenuation();

                if (slot->debug_ssg_inverted()) level = (0x200 - level) & 0x3ff;
                /* 0.09375 dB a step, 3 dB a step of the sustain level. */
                op.attack    = (UInt8)(regs.op_attack_rate(r) * 63 / 31);
                op.decay     = (UInt8)(regs.op_decay_rate(r) * 63 / 31);
                op.fall      = (UInt8)(regs.op_sustain_rate(r) * 63 / 31);
                op.release   = (UInt8)(regs.op_release_rate(r) * 4 + 2);
                op.sustainDb = regs.op_sustain_level(r) == 15 ? 93 : (UInt8)(3 * regs.op_sustain_level(r));
                op.twice     = regs.op_multiple(r) ? (UInt8)(2 * regs.op_multiple(r)) : 1;
                op.stage     = level < 0x3ff ? stages[slot->debug_eg_state() & 7] : SOUND_OFF;
                op.envelope  = (UInt16)(level * 3);
                op.total     = (UInt16)(regs.op_total_level(r) * 24);
            }
        }
    }

    /* ymfm keeps the position to itself; its saved state has it after the registers and four other values. */
    void readAdpcmB(SoundAdpcmState& out, double sampleHz)
    {
        const ymfm::adpcm_b_registers& regs = heard.regs();
        const size_t status = ymfm::adpcm_b_registers::REGISTERS, address = status + 16;
        int  shift = regs.rom_ram() || regs.dram_8bit() ? 5 : 2;
        bool left = regs.pan_left() != 0, right = regs.pan_right() != 0;

        saveAdpcmB(heard, heardState);
        out.start    = regs.start() << shift;
        out.stop     = (regs.end() << shift) + (1 << shift) - 1;
        out.position = heardState[address] | heardState[address + 1] << 8 | heardState[address + 2] << 16;
        out.hz       = (UInt16)(regs.delta_n() * sampleHz / 65536);
        out.volume   = (UInt8)regs.level();
        out.playing  = regs.execute() && !regs.record() && regs.external() && (heardState[status] & 0x10);
        out.fed      = regs.execute() && !regs.record() && !regs.external();
        out.pan      = left && right ? 0 : left ? -100 : right ? 100 : SOUND_PAN_NONE;
        out.panned   = 1;
    }

    void saveSsg(std::vector<uint8_t>& to)
    {
        ymfm::ymfm_saved_state saver(to, true);

        m_ssg.save_restore(saver);
    }

    bool sixFmChannels() const { return ymfm::bitfield(m_irq_enable, 7) != 0; }

    /* The three voices mixed into one as generate() mixes them, which
    ** also keeps their sum within 16 bits. voices: NULL, or A, B and C. */
    Int16 clockSsg(MixerVoices* voices, bool active, bool metered)
    {
        ymfm::ssg_engine::output_data out;
        int v;

        m_ssg.clock();
        m_ssg.output(out);
        for (v = 0; voices != NULL && v < 3; v++) {
            if (active) {
                out.data[v] = (int32_t)(((Int64)out.data[v] * voices->gain[v]) >> 12);
            }
            if (metered) {
                mixerMeterVoice(voices, v, out.data[v]);
            }
        }
        if (metered) {
            voices->samples++;
        }
        return (Int16)((out.data[0] + out.data[1] + out.data[2]) * 2 / 3);
    }

    UInt32 prescale() const { return m_fm.clock_prescale(); }

    /* The chip selects only 2, 3 or 6, but a damaged state can hold any
    ** value; 0 would leave the FM stream no clocks per sample. */
    void keepPrescaleValid()
    {
        UInt32 p = m_fm.clock_prescale();

        if (p != 2 && p != 3 && p != 6) {
            update_prescale(6);
        }
    }

    /* reset() puts the IRQ enable and flag control registers back but
    ** leaves the IRQ mask made from them, and the prescaler, as the program
    ** last set them. */
    void resetChip()
    {
        reset();
        update_prescale(6);
        m_fm.set_irq_mask(m_irq_enable & ~m_flag_control & 0x1f);
        heard.reset();
        dropHeardBytes();
    }

    /* ym2608's STATUS_ADPCM_B_* are private; these are their values. */
    static const uint8_t ADPCM_B_EOS     = 0x04;
    static const uint8_t ADPCM_B_BRDY    = 0x08;
    static const uint8_t ADPCM_B_PLAYING = 0x20;
    static const uint8_t ADPCM_B_FLAGS   = ADPCM_B_EOS | ADPCM_B_BRDY | ADPCM_B_PLAYING;

    /* The ADPCM-B flags, at the bits the upper status shows them in. */
    uint8_t adpcmBFlags()
    {
        uint8_t adpcm = m_adpcm_b.status();
        uint8_t flags = 0;

        if (adpcm & ymfm::adpcm_b_channel::STATUS_EOS)     flags |= ADPCM_B_EOS;
        if (adpcm & ymfm::adpcm_b_channel::STATUS_BRDY)    flags |= ADPCM_B_BRDY;
        /* The busy flag is the START bit of register 00h as last written;
        ** neither the end of the sample, the reset bit nor a flag reset
        ** clears it, where ymfm's playing flag stays up after 00h=01h. */
        if (m_adpcm_b.regs().execute())                    flags |= ADPCM_B_PLAYING;
        return flags;
    }

    /* ymfm brings the ADPCM-B flags into the status, and so to the IRQ
    ** line, only when the upper status is read; the chip raises the line
    ** when the flag comes up. This does the same as that read, for the
    ** ADPCM-B bits alone, so the timer flags stay as they were. */
    void updateAdpcmBStatus()
    {
        uint8_t set = adpcmBFlags() & ~(m_flag_control & 0x1f);

        m_fm.set_reset_status(set, ADPCM_B_FLAGS & ~set);
    }

    /* What reading the upper status returns, without writing the flags
    ** back into the chip as that read does. */
    uint8_t peekStatusHi()
    {
        uint8_t status = (m_fm.status() & ~ADPCM_B_FLAGS) | adpcmBFlags();

        status &= ~(m_flag_control & 0x1f);
        if (m_fm.intf().ymfm_is_busy()) {
            status |= fm_engine::STATUS_BUSY;
        }
        return status;
    }

    bool csmMode() { return m_fm.regs().csm() != 0; }

    /* One address latch serves both halves: data for the half it does not
    ** point into is dropped, and the rest goes to the register it holds. */
    bool upperAddress() const { return (m_address & 0x100) != 0; }
    uint8_t addressInHalf() const { return (uint8_t)m_address; }

    /* ymfm takes the CSM key-on back only when it next prepares the
    ** channels, which without a register write is up to 4096 samples
    ** later. Asking for that after the sample the key-on went into makes
    ** the key-on one sample long. */
    void releaseCsmKey() { m_fm.invalidate_caches(); }

    /* With the ROM bit of register 01h the chip addresses its ROM, not the
    ** sample RAM, and ymfm does not tell the two apart (ymfm issue #76). */
    bool adpcmBRom() { return m_adpcm_b.regs().rom_ram() != 0; }

    /* Puts the ADPCM-B channel back to where a reset leaves it: stopped,
    ** output at zero, no transfer under way. The registers keep their
    ** values; the engine can only be reset as a whole, so they are saved
    ** around it. */
    void restartAdpcmB()
    {
        std::vector<uint8_t> regs;
        ymfm::ymfm_saved_state saver(regs, true);
        ymfm::ymfm_saved_state loader(regs, false);

        m_adpcm_b.regs().save_restore(saver);
        m_adpcm_b.reset();
        m_adpcm_b.regs().save_restore(loader);
    }

    /* Clocks the ADPCM-B the CPU sees by one chip sample; a byte it takes
    ** from the CPU then goes on to the heard copy. */
    void clockAdpcmB()
    {
        bool waiting = (m_adpcm_b.status() & ymfm::adpcm_b_channel::STATUS_BRDY) == 0;

        m_adpcm_b.clock();
        if (waiting && (m_adpcm_b.status() & ymfm::adpcm_b_channel::STATUS_BRDY) != 0) {
            passToHeard((uint8_t)m_adpcm_b.regs().cpudata());
        }
    }

    /* Whether one more clock brings the ADPCM-B the CPU sees to where no
    ** clock changes it any more. */
    bool adpcmBSettles()
    {
        if (m_adpcm_b.regs().execute() == 0) {
            return true;
        }
        copyAdpcmB(probe);
        probe.clock();
        saveAdpcmB(probe, probeOnce);
        probe.clock();
        saveAdpcmB(probe, adpcmBCopy);
        return adpcmBCopy == probeOnce;
    }

    /* Chip samples until the ADPCM-B flags the CPU sees next change, found
    ** by clocking a copy; 0 if they do not within limit. */
    UInt32 adpcmBChangeIn(UInt32 limit)
    {
        uint8_t status = m_adpcm_b.status();
        UInt32 k;

        copyAdpcmB(probe);
        for (k = 1; k <= limit; k++) {
            probe.clock();
            if (probe.status() != status) {
                return k;
            }
        }
        return 0;
    }

    /* What write_data_hi() passes to m_adpcm_b goes to the heard copy too,
    ** but a data byte, which follows once the CPU side has taken it. */
    void writeHeard(uint8_t data)
    {
        uint8_t reg = (uint8_t)m_address;

        if (!upperAddress() || reg >= 0x10 || reg == 0x08) {
            return;
        }
        if (reg == 0x00) {
            dropHeardBytes();
        }
        heard.write(reg, data);
    }

    /* The heard copy goes on from where the ADPCM-B the CPU sees is. */
    void followAdpcmB()
    {
        copyAdpcmB(heard);
        heard.clear_status(ymfm::adpcm_b_channel::STATUS_EOS);
        dropHeardBytes();
        /* A byte written but not yet taken came along in the copy. */
        heardHasPending = (m_adpcm_b.status() & ymfm::adpcm_b_channel::STATUS_BRDY) == 0;
    }

private:
    static const UInt32 HEARD_BYTES = 64;

    void saveAdpcmB(ymfm::adpcm_b_engine& from, std::vector<uint8_t>& to)
    {
        ymfm::ymfm_saved_state saver(to, true);

        from.save_restore(saver);
    }

    void copyAdpcmB(ymfm::adpcm_b_engine& to)
    {
        ymfm::ymfm_saved_state loader(adpcmBCopy, false);

        saveAdpcmB(m_adpcm_b, adpcmBCopy);
        to.save_restore(loader);
    }

    void passToHeard(uint8_t data)
    {
        if (heardHasPending) {
            heardHasPending = false;
            return;
        }
        /* Further behind than the queue holds, as above 100 % speed or
        ** with the sound off, the heard copy skips ahead. */
        if (heardCount == HEARD_BYTES) {
            followAdpcmB();
            return;
        }
        heardBytes[(heardFirst + heardCount) % HEARD_BYTES] = data;
        heardCount++;
    }

    void feedHeard()
    {
        if (heardCount != 0 && (heard.status() & ymfm::adpcm_b_channel::STATUS_BRDY) != 0) {
            heard.write(0x08, heardBytes[heardFirst]);
            heardFirst = (heardFirst + 1) % HEARD_BYTES;
            heardCount--;
        }
    }

    void dropHeardBytes()
    {
        heardFirst      = 0;
        heardCount      = 0;
        heardHasPending = false;
    }

    /* The ADPCM-B that is heard, and a copy for looking ahead. */
    ymfm::adpcm_b_engine heard;
    ymfm::adpcm_b_engine probe;
    std::vector<uint8_t> adpcmBCopy;
    std::vector<uint8_t> probeOnce;
    std::vector<uint8_t> heardState;        /* for readAdpcmB */
    uint8_t heardBytes[HEARD_BYTES];
    UInt32  heardFirst;
    UInt32  heardCount;
    bool    heardHasPending;
};

/* Brings one stream from the rate the chip produces it at to the mixer
** rate: a windowed sinc, evaluated where each mixer sample falls between
** two chip samples. */
class RateConverter {
public:
    RateConverter(int channels) : channels(channels), ratio(0), taps(0), phases(0), pos(0), quiet(0) {}

    /* ratio is chip samples per mixer sample. What the converter held is
    ** dropped: it was taken at the rate before. */
    void configure(double newRatio)
    {
        if (newRatio != ratio) {
            ratio = newRatio;
            buildKernel();
        }
        history.assign(channels * 2 * taps, 0);
        pos   = 0;
        quiet = taps;
    }

    void put(const Int16* sample)
    {
        Int16 any = 0;
        int c;

        for (c = 0; c < channels; c++) {
            Int16* h = &history[c * 2 * taps];
            h[pos] = h[pos + taps] = sample[c];
            any |= sample[c];
        }
        if (++pos == taps) {
            pos = 0;
        }
        if (any != 0) {
            quiet = 0;
        }
        else if (quiet < taps) {
            quiet++;
        }
    }

    /* acc out of period tells how far the mixer sample lies past the
    ** newest chip sample. */
    void get(UInt32 acc, UInt32 period, Int32* sample) const
    {
        const Int16* coef = &kernel[(UInt32)((UInt64)acc * phases / period) * taps];
        int c;
        int k;

        for (c = 0; c < channels; c++) {
            const Int16* h = &history[c * 2 * taps + pos];
            Int32 sum = 0;

            if (quiet < taps) {
                for (k = 0; k < taps; k++) {
                    sum += h[k] * coef[k];
                }
            }
            sample[c] = (sum + (1 << (SINC_COEF_BITS - 1))) >> SINC_COEF_BITS;
        }
    }

    int getTaps() const { return taps; }

    /* The last taps samples of each channel, oldest first. */
    void save(std::vector<Int16>& samples) const
    {
        int c;

        samples.clear();
        for (c = 0; c < channels; c++) {
            const Int16* h = &history[c * 2 * taps + pos];
            samples.insert(samples.end(), h, h + taps);
        }
    }

    void load(const std::vector<Int16>& samples)
    {
        int c;
        int k;

        for (c = 0; c < channels; c++) {
            Int16* h = &history[c * 2 * taps];
            for (k = 0; k < taps; k++) {
                h[k] = h[k + taps] = samples[c * taps + k];
            }
        }
        pos   = 0;
        quiet = 0;
    }

private:
    void buildKernel()
    {
        const double PI = 3.14159265358979323846;
        double stretch = ratio > 1.0 ? ratio : 1.0;
        int half = (int)ceil(SINC_ZERO_CROSSINGS * stretch);
        std::vector<double> row;
        int p;
        int k;

        taps   = 2 * half;
        phases = (int)ceil(SINC_STEPS / stretch);
        row.resize(taps);
        kernel.resize(phases * taps);

        for (p = 0; p < phases; p++) {
            double total = 0;
            Int32 sum = 0;
            int peak = 0;

            for (k = 0; k < taps; k++) {
                /* chip samples from the mixer sample to tap k */
                double d = k - (half - 1) - (double)p / phases;
                double x = d / stretch;
                double window = 0.42 + 0.5 * cos(PI * d / half) + 0.08 * cos(2 * PI * d / half);

                row[k] = (x == 0 ? 1.0 : sin(PI * x) / (PI * x)) * window;
                total += row[k];
                if (row[k] > row[peak]) {
                    peak = k;
                }
            }
            /* Every row sums to exactly one, so that a constant level
            ** comes out constant wherever the mixer sample falls. */
            for (k = 0; k < taps; k++) {
                Int16 c = (Int16)floor(row[k] / total * (1 << SINC_COEF_BITS) + 0.5);
                kernel[p * taps + k] = c;
                sum += c;
            }
            kernel[p * taps + peak] += (Int16)((1 << SINC_COEF_BITS) - sum);
        }
    }

    int    channels;
    double ratio;
    int    taps;

    /* One row of taps coefficients for each place a mixer sample can take
    ** between two chip samples. */
    int    phases;
    std::vector<Int16> kernel;

    /* Every sample is stored twice, taps apart, so that the last taps of
    ** them always lie in a row starting at pos. */
    std::vector<Int16> history;
    int    pos;

    /* Zero samples in a row, up to taps: with nothing but zeros to weigh,
    ** the arithmetic is skipped. Only that is skipped; the chip is clocked all
    ** the same, as its envelopes and the heard ADPCM-B keep time with it. */
    int    quiet;
};

class Ym2608Host : public ymfm::ymfm_interface {
public:
    /* owner and listenBus are declared before chip so that they are set
    ** before the chip's constructor can use them. */
    Ym2608Host(YM2608* owner) : owner(owner), listenBus(*this), chip(*this, listenBus) {}

    void timerExpired(int tnum) { m_engine->engine_timer_expired(tnum); }

    void ymfm_set_timer(uint32_t tnum, int32_t duration_in_clocks) override;
    void ymfm_set_busy_end(uint32_t clocks) override;
    bool ymfm_is_busy() override;
    void ymfm_update_irq(bool asserted) override;
    uint8_t ymfm_external_read(ymfm::access_class type, uint32_t address) override;
    void ymfm_external_write(ymfm::access_class type, uint32_t address, uint8_t data) override;

    YM2608* owner;
    Ym2608ListenBus listenBus;
    Ym2608Chip chip;
};

struct YM2608 {
    YM2608() : fmVoices(NULL), ssgVoices(NULL), fm(2), ssg(1), keysDown(), keyOns(), drumOns(), pcmOns(0) {}

    Mixer*      mixer;
    Int32       fmHandle;
    Int32       ssgHandle;
    MixerVoices* fmVoices;      /* lent by the mixer; NULL leaves them alone */
    MixerVoices* ssgVoices;
    UInt32      clock;
    UInt32      irqMask;
    UInt32      sampleRate;

    Ym2608Host* host;

    BoardTimer* timer[2];
    UInt32      timerActive[2];
    UInt32      timerTimeout[2];
    UInt32      timerExpiring[2];
    UInt32      busyEnd;
    UInt32      irqAsserted;
    UInt32      csmPending;

    /* The ADPCM-B the CPU sees runs on board time: chip samples counted from
    ** adpcmBRef, adpcmBFrag the part of one already passed, in chip clocks
    ** times boardFrequency(). The one heard runs with the mixer. */
    BoardTimer* adpcmBTimer;
    UInt32      adpcmBRef;
    UInt32      adpcmBFrag;

    /* The two streams of the chip: FM with rhythm and ADPCM in stereo, and
    ** the SSG. Each has its own number of clocks per sample, which follows
    ** the prescaler, and its clock ticks against sampleRate times that
    ** number, so the ratio between chip and mixer samples stays exact.
    ** Each is a mixer channel of its own, with its own level: the chip
    ** leaves mixing the two to the board. */
    UInt32      prescale;
    UInt32      fmClocks;
    UInt32      ssgClocks;
    UInt32      fmAcc;
    UInt32      ssgAcc;
    RateConverter fm;
    RateConverter ssg;

    UInt8       rhythmRom[RHYTHM_ROM_SIZE];
    int         hasRhythmRom;
    UInt8*      adpcmRam;
    UInt32      adpcmRamSize;

    UInt8       address[2];
    UInt8       regs[2][256];

    /* For the tool windows: the SSG as the last update began, and presses of each key. */
    std::vector<uint8_t> ssgBefore;
    UInt8       keysDown[6], keyOns[6], drumOns[6], pcmOns;

    Int32       fmBuffer[AUDIO_STEREO_BUFFER_SIZE];
    Int32       ssgBuffer[AUDIO_MONO_BUFFER_SIZE];
};

static UInt32 clocksToBoardTime(YM2608* ym2608, UInt32 clocks)
{
    return (UInt32)((UInt64)clocks * boardFrequency() / ym2608->clock);
}

void Ym2608Host::ymfm_set_timer(uint32_t tnum, int32_t duration_in_clocks)
{
    YM2608* ym2608 = owner;

    if (duration_in_clocks < 0) {
        ym2608->timerActive[tnum] = 0;
        boardTimerRemove(ym2608->timer[tnum]);
        return;
    }
    /* A timer re-armed from its own expiry counts from the scheduled
    ** time, so a late callback does not stretch the period. */
    UInt32 base = ym2608->timerExpiring[tnum] ? ym2608->timerTimeout[tnum] : boardSystemTime();

    ym2608->timerActive[tnum]  = 1;
    ym2608->timerTimeout[tnum] = base + clocksToBoardTime(ym2608, duration_in_clocks);
    boardTimerAdd(ym2608->timer[tnum], ym2608->timerTimeout[tnum]);
}

void Ym2608Host::ymfm_set_busy_end(uint32_t clocks)
{
    owner->busyEnd = boardSystemTime() + clocksToBoardTime(owner, clocks);
}

/* ymfm stays busy for at most 32 clocks at prescaler 6; a longer remainder
** is a deadline that has wrapped, so it has already passed. */
static UInt32 busyLeft(YM2608* ym2608, UInt32 now)
{
    UInt32 left = ym2608->busyEnd - now;
    return left - 1 < clocksToBoardTime(ym2608, 32 * 6) ? left : 0;
}

bool Ym2608Host::ymfm_is_busy()
{
    return busyLeft(owner, boardSystemTime()) != 0;
}

void Ym2608Host::ymfm_update_irq(bool asserted)
{
    YM2608* ym2608 = owner;

    ym2608->irqAsserted = asserted ? 1 : 0;
    if (ym2608->irqMask == 0) {
        return;
    }
    if (asserted) {
        boardSetInt(ym2608->irqMask);
    }
    else {
        boardClearInt(ym2608->irqMask);
    }
}

uint8_t Ym2608Host::ymfm_external_read(ymfm::access_class type, uint32_t address)
{
    YM2608* ym2608 = owner;

    switch (type) {
    case ymfm::ACCESS_ADPCM_A:
        /* Nibbles 0 then 8 add and remove the smallest step, so the
        ** rhythm stays silent without the ROM. */
        if (!ym2608->hasRhythmRom) {
            return 0x08;
        }
        return ym2608->rhythmRom[address & (RHYTHM_ROM_SIZE - 1)];
    case ymfm::ACCESS_ADPCM_B:
        /* Makoto has no ADPCM ROM; nothing drives the bus. */
        if (chip.adpcmBRom() || address >= ym2608->adpcmRamSize) {
            return 0xff;
        }
        return ym2608->adpcmRam[address];
    default:
        return 0xff;
    }
}

void Ym2608Host::ymfm_external_write(ymfm::access_class type, uint32_t address, uint8_t data)
{
    YM2608* ym2608 = owner;

    if (type == ymfm::ACCESS_ADPCM_B && !chip.adpcmBRom() && address < ym2608->adpcmRamSize) {
        ym2608->adpcmRam[address] = data;
    }
}

static void onTimeout(YM2608* ym2608, int tnum)
{
    ym2608->timerActive[tnum] = 0;
    mixerSync(ym2608->mixer);
    ym2608->timerExpiring[tnum] = 1;
    ym2608->host->timerExpired(tnum);
    ym2608->timerExpiring[tnum] = 0;
    if (tnum == 0 && ym2608->host->chip.csmMode()) {
        ym2608->csmPending = 1;
    }
}

static void onTimeoutA(void* ref, UInt32 time) { onTimeout((YM2608*)ref, 0); }
static void onTimeoutB(void* ref, UInt32 time) { onTimeout((YM2608*)ref, 1); }

/* With no flag change in sight, the timer looks again after this many chip
** samples, so that board time never runs far ahead of the channel. */
#define ADPCM_B_LOOKAHEAD 1024

static void adpcmBAdvance(YM2608* ym2608, UInt32 now)
{
    Ym2608Chip& chip = ym2608->host->chip;
    UInt64 period = (UInt64)boardFrequency() * ym2608->fmClocks;
    UInt64 total  = (UInt64)(now - ym2608->adpcmBRef) * ym2608->clock + ym2608->adpcmBFrag;
    UInt64 n      = total / period;

    ym2608->adpcmBRef  = now;
    ym2608->adpcmBFrag = (UInt32)(total % period);

    if (n > 1 && chip.adpcmBSettles()) {
        n = 1;
    }
    while (n-- > 0) {
        chip.clockAdpcmB();
    }
    chip.updateAdpcmBStatus();
}

/* The timer goes off at the chip sample in which the flags next change. */
static void adpcmBSchedule(YM2608* ym2608)
{
    Ym2608Chip& chip = ym2608->host->chip;
    UInt32 now = boardSystemTime();
    UInt64 units;
    UInt32 when;
    UInt32 k;

    k = chip.adpcmBChangeIn(ADPCM_B_LOOKAHEAD);
    if (k == 0) {
        if (chip.adpcmBSettles()) {
            boardTimerRemove(ym2608->adpcmBTimer);
            return;
        }
        k = ADPCM_B_LOOKAHEAD;
    }
    units = (UInt64)k * boardFrequency() * ym2608->fmClocks - ym2608->adpcmBFrag;
    when  = ym2608->adpcmBRef + (UInt32)((units + ym2608->clock - 1) / ym2608->clock);
    if ((Int32)(when - now) <= 0) {
        when = now + 1;
    }
    boardTimerAdd(ym2608->adpcmBTimer, when);
}

static void onAdpcmBTimer(void* ref, UInt32 time)
{
    YM2608* ym2608 = (YM2608*)ref;

    adpcmBAdvance(ym2608, boardSystemTime());
    adpcmBSchedule(ym2608);
}

/* The chip produces an FM sample every 24 * prescaler clocks and an SSG
** sample every 32, 16 or 8 clocks at prescaler 6, 3 or 2 (ymfm_opn.h,
** "A note about prescaling and sample rates"). Both streams start over. */
static void setRates(YM2608* ym2608)
{
    UInt32 prescale = ym2608->host->chip.prescale();

    ym2608->prescale  = prescale;
    ym2608->fmClocks  = 24 * prescale;
    ym2608->ssgClocks = prescale == 6 ? 32 : prescale == 3 ? 16 : 8;
    ym2608->fmAcc     = 0;
    ym2608->ssgAcc    = 0;
    ym2608->fm.configure((double)ym2608->clock / ((double)ym2608->fmClocks * ym2608->sampleRate));
    ym2608->ssg.configure((double)ym2608->clock / ((double)ym2608->ssgClocks * ym2608->sampleRate));
}

static Int32* ym2608FmSync(void* ref, UInt32 count)
{
    YM2608* ym2608 = (YM2608*)ref;
    Ym2608Chip& chip = ym2608->host->chip;
    UInt32 period = ym2608->sampleRate * ym2608->fmClocks;
    MixerVoices* voices = mixerVoicesWanted(ym2608->fmVoices) ? ym2608->fmVoices : NULL;
    bool active  = voices != NULL && voices->active;
    bool metered = voices != NULL && voices->metering;
    UInt32 i;

    if (voices != NULL) {
        voices->idle = chip.sixFmChannels() ? 0 : 0x38;     /* FM 4-6 */
        chip.voiceSides(voices);
    }
    for (i = 0; i < count; i++) {
        Int16 sample[2];
        Int32 fm[2];

        ym2608->fmAcc += ym2608->clock;
        while (ym2608->fmAcc >= period) {
            ym2608->fmAcc -= period;
            chip.clockFm(sample, voices, active, metered);
            ym2608->fm.put(sample);
            if (ym2608->csmPending) {
                ym2608->csmPending = 0;
                chip.releaseCsmKey();
            }
        }
        ym2608->fm.get(ym2608->fmAcc, period, fm);

        ym2608->fmBuffer[2 * i + 0] = FM_GAIN * fm[0];
        ym2608->fmBuffer[2 * i + 1] = FM_GAIN * fm[1];
    }

    return ym2608->fmBuffer;
}

static UInt32 readFmState(void* ref, SoundChipState* dst)
{
    YM2608* ym2608 = (YM2608*)ref;
    double sampleHz = (double)ym2608->clock / ym2608->fmClocks;
    int i;

    ym2608->host->chip.readFm(dst->fm, sampleHz);
    ym2608->host->chip.readAdpcmB(dst->adpcm, sampleHz);
    for (i = 0; i < 6; i++) {
        dst->fm.ch[i].keyOns   = ym2608->keyOns[i];
        dst->fm.drum[i].keyOns = ym2608->drumOns[i];
    }
    dst->adpcm.size   = ym2608->adpcmRamSize;
    dst->adpcm.keyOns = ym2608->pcmOns;
    dst->adpcm.full   = 16384;
    dst->voiceFull    = 4084;
    return SOUND_PART_FM | SOUND_PART_ADPCM;
}

static UInt32 readMemory(void* ref, UInt32 address, UInt8* dst, UInt32 count)
{
    YM2608* ym2608 = (YM2608*)ref;
    return mixerCopyMemory(ym2608->adpcmRam, ym2608->adpcmRamSize, address, dst, count);
}

/* A value of 32 bits in a saved state of ymfm. */
static UInt32 savedAt(const std::vector<uint8_t>& saved, size_t at)
{
    return at + 4 <= saved.size() ? saved[at] | saved[at + 1] << 8 | saved[at + 2] << 16 | (UInt32)saved[at + 3] << 24 : 0;
}

/* The registers are what the last update used, the generators as they were before it. */
static UInt32 readSsgState(void* ref, SoundChipState* dst)
{
    /* The chip's outputs at each level, as ymfm has them. */
    static const Int16 amplitude[32] = {
        0, 32, 78, 141, 178, 222, 262, 306, 369, 441, 509, 585, 701, 836, 965, 1112,
        1334, 1595, 1853, 2146, 2576, 3081, 3576, 4135, 5000, 6006, 7023, 8155, 9963, 11976, 14132, 16382
    };
    YM2608* ym2608 = (YM2608*)ref;
    SoundPsgState* psg = &dst->psg;
    const std::vector<uint8_t>& saved = ym2608->ssgBefore;
    const size_t counts = ymfm::ssg_registers::REGISTERS;       /* 3 of the tones, then their 3 states */
    double perFrame = (double)ym2608->clock / ym2608->ssgClocks / ym2608->sampleRate;
    int i, noise, env;
    UInt32 step;

    memcpy(psg->regs, ym2608->regs[0], sizeof(psg->regs));
    for (i = 0; i < 3; i++) {
        psg->regs[2 * i + 1] &= 15;
    }
    psg->regs[6] &= 31;
    memcpy(psg->amplitude, amplitude, sizeof(psg->amplitude));
    psg->envShape   = psg->regs[13] & 8 ? psg->regs[13] & 15 : psg->regs[13] & 4 ? 15 : 9;
    psg->clock      = ym2608->clock / (2 * ym2608->ssgClocks);
    psg->noise.rule = SOUND_NOISE_OPN;
    for (i = 0; i < 3; i++) {
        int period = psg->regs[2 * i] | psg->regs[2 * i + 1] << 8;
        UInt32 count = savedAt(saved, counts + 4 * i);
        period = period > 0 ? period : 1;
        psg->tonePhase[i] = (savedAt(saved, counts + 12 + 4 * i) & 1) << 31;
        psg->tonePhase[i] += (UInt32)((count < (UInt32)period ? (double)count / period : 0) * 0x80000000u);
        psg->toneStep[i]  = (psg->regs[7] >> i) & 1 ? 0 : (UInt32)(Int64)(perFrame / period * 0x80000000u);
        psg->gain[i]      = 128;
    }
    noise = psg->regs[6] > 0 ? 2 * psg->regs[6] : 2;
    env   = psg->regs[11] | psg->regs[12] << 8;
    env   = env > 0 ? env : 1;
    step  = savedAt(saved, counts + 28);
    /* A shape that holds has done its one sweep from step 32 on. */
    psg->envPhase    = (psg->envShape & 1) && step >= 32 ? 0x10000000 : step << 23;
    psg->envStep     = (UInt32)(perFrame / env * (1 << 23));
    psg->noise.step  = (UInt32)(perFrame / noise * 0x10000000);
    psg->noise.phase = (UInt32)((double)(savedAt(saved, counts + 32) % noise) / noise * 0x10000000);
    psg->noise.shift = savedAt(saved, counts + 36);
    psg->noise.bit   = psg->noise.shift & 1;
    dst->voiceFull   = amplitude[31] / 2.0f;
    return SOUND_PART_PSG;
}

/* Counts the keys that go down with this write. */
static void countKeys(YM2608* ym2608, int hi, UInt8 reg, UInt8 value)
{
    int i;

    if (hi == 0 && reg == 0x28 && (value & 3) != 3) {
        i = (value & 3) + (value & 4 ? 3 : 0);
        if (value >> 4 & ~ym2608->keysDown[i]) ym2608->keyOns[i]++;
        ym2608->keysDown[i] = value >> 4;
    }
    for (i = 0; hi == 0 && reg == 0x10 && !(value & 0x80) && i < 6; i++) {
        ym2608->drumOns[i] += value >> i & 1;
    }
    if (hi == 1 && reg == 0x00 && (value & 0x81) == 0x80) {    /* each start plays it over */
        ym2608->pcmOns++;
    }
}

/* Before the write: an SSG channel made audible, an FM key on or level that is
** not mute, a rhythm key on, or an ADPCM-B start that is not a recording. */
static bool writeAudible(YM2608* ym2608, int hi, UInt8 reg, UInt8 value)
{
    if (hi == 0) {
        return ay8910WriteAudible(ym2608->regs[0], reg, value) ||
               (reg == 0x28 && (value & 0xf0)) ||
               (reg >= 0x40 && reg <= 0x4f && (value & 0x7f) != 0x7f) ||
               (reg == 0x10 && !(value & 0x80) && (value & 0x3f));
    }
    return (reg >= 0x40 && reg <= 0x4f && (value & 0x7f) != 0x7f) ||
           (reg == 0x00 && (value & 0xc0) == 0x80);
}

static Int32* ym2608SsgSync(void* ref, UInt32 count)
{
    YM2608* ym2608 = (YM2608*)ref;
    Ym2608Chip& chip = ym2608->host->chip;
    UInt32 period = ym2608->sampleRate * ym2608->ssgClocks;
    MixerVoices* voices = mixerVoicesWanted(ym2608->ssgVoices) ? ym2608->ssgVoices : NULL;
    bool active  = voices != NULL && voices->active;
    bool metered = voices != NULL && voices->metering;
    UInt32 i;

    if (metered) {
        chip.saveSsg(ym2608->ssgBefore);
    }
    for (i = 0; i < count; i++) {
        Int16 sample;
        Int32 ssg;

        ym2608->ssgAcc += ym2608->clock;
        while (ym2608->ssgAcc >= period) {
            ym2608->ssgAcc -= period;
            sample = chip.clockSsg(voices, active, metered);
            ym2608->ssg.put(&sample);
        }
        ym2608->ssg.get(ym2608->ssgAcc, period, &ssg);

        ym2608->ssgBuffer[i] = SSG_GAIN * ssg;
    }

    return ym2608->ssgBuffer;
}

static void ym2608SetSampleRate(void* ref, UInt32 rate)
{
    YM2608* ym2608 = (YM2608*)ref;

    ym2608->sampleRate = rate;
    setRates(ym2608);
}

extern "C" {

YM2608* ym2608Create(Mixer* mixer, UInt32 clock, UInt32 adpcmRamSize,
                     const UInt8* rhythmRom, int rhythmRomSize, UInt32 irqMask)
{
    YM2608* ym2608 = new YM2608;

    memset(ym2608->rhythmRom, 0, sizeof(ym2608->rhythmRom));
    ym2608->hasRhythmRom = rhythmRom != NULL && rhythmRomSize >= RHYTHM_ROM_SIZE;
    if (ym2608->hasRhythmRom) {
        memcpy(ym2608->rhythmRom, rhythmRom, RHYTHM_ROM_SIZE);
    }

    ym2608->mixer        = mixer;
    ym2608->clock        = clock;
    ym2608->irqMask      = irqMask;
    ym2608->adpcmRamSize = adpcmRamSize;
    ym2608->adpcmRam     = new UInt8[adpcmRamSize];
    memset(ym2608->adpcmRam, 0xff, adpcmRamSize);

    ym2608->timerExpiring[0] = 0;
    ym2608->timerExpiring[1] = 0;
    ym2608->timer[0] = boardTimerCreate(onTimeoutA, ym2608);
    ym2608->timer[1] = boardTimerCreate(onTimeoutB, ym2608);
    ym2608->adpcmBTimer = boardTimerCreate(onAdpcmBTimer, ym2608);

    ym2608->host = new Ym2608Host(ym2608);

    ym2608->sampleRate = mixerGetSampleRate(mixer);
    setRates(ym2608);
    /* The rate callback of the FM channel sets the rates of both streams. */
    mixerSetCreateName(mixer, "FM");
    ym2608->fmHandle  = mixerRegisterChannel(mixer, MIXER_CHANNEL_OPNA_FM, 1,
                                             ym2608FmSync, ym2608SetSampleRate, ym2608);
    mixerSetCreateName(mixer, "SSG");
    ym2608->ssgHandle = mixerRegisterChannel(mixer, MIXER_CHANNEL_OPNA_SSG, 0,
                                             ym2608SsgSync, NULL, ym2608);
    mixerSetCreateName(mixer, NULL);
    /* A voice sample reaches the mixer FM_GAIN and SSG_GAIN * 2 / 3 times larger. */
    ym2608->fmVoices  = mixerAttachVoices(mixer, ym2608->fmHandle, 13, fmVoiceNames, (float)FM_GAIN);
    ym2608->ssgVoices = mixerAttachVoices(mixer, ym2608->ssgHandle, 3, ssgVoiceNames, SSG_GAIN * 2 / 3.0f);
    mixerSetVoiceGroups(mixer, ym2608->fmHandle, fmVoiceGroups);
    mixerSetVoiceGroups(mixer, ym2608->ssgHandle, ssgVoiceGroups);
    mixerSetStateCallback(mixer, ym2608->fmHandle, readFmState);
    mixerSetMemoryCallback(mixer, ym2608->fmHandle, readMemory);
    mixerSetStateCallback(mixer, ym2608->ssgHandle, readSsgState);

    ym2608Reset(ym2608);

    return ym2608;
}

int ym2608HasRhythmRom(YM2608* ym2608)
{
    return ym2608->hasRhythmRom;
}

void ym2608Destroy(YM2608* ym2608)
{
    mixerUnregisterChannel(ym2608->mixer, ym2608->fmHandle);
    mixerUnregisterChannel(ym2608->mixer, ym2608->ssgHandle);

    boardTimerDestroy(ym2608->timer[0]);
    boardTimerDestroy(ym2608->timer[1]);
    boardTimerDestroy(ym2608->adpcmBTimer);
    if (ym2608->irqMask != 0) {
        boardClearInt(ym2608->irqMask);
    }

    delete ym2608->host;
    delete[] ym2608->adpcmRam;
    delete ym2608;
}

void ym2608Reset(YM2608* ym2608)
{
    int i;

    for (i = 0; i < 2; i++) {
        ym2608->timerActive[i] = 0;
        ym2608->timerTimeout[i] = 0;
        boardTimerRemove(ym2608->timer[i]);
    }
    ym2608->busyEnd     = boardSystemTime();
    ym2608->irqAsserted = 0;
    ym2608->csmPending  = 0;
    ym2608->address[0]  = 0;
    ym2608->address[1]  = 0;
    memset(ym2608->regs, 0, sizeof(ym2608->regs));
    memset(ym2608->keysDown, 0, sizeof(ym2608->keysDown));

    ym2608->host->chip.resetChip();
    setRates(ym2608);
    ym2608->adpcmBRef  = boardSystemTime();
    ym2608->adpcmBFrag = 0;
    boardTimerRemove(ym2608->adpcmBTimer);
}

UInt8 ym2608Read(YM2608* ym2608, int offset)
{
    UInt8 value;

    mixerSync(ym2608->mixer);
    adpcmBAdvance(ym2608, boardSystemTime());
    value = ym2608->host->chip.read(offset & 3);
    ym2608->host->chip.updateAdpcmBStatus();
    /* ymfm's read shows its own playing flag in place of the busy flag. */
    if ((offset & 3) == 2) {
        value = ym2608->host->chip.peekStatusHi();
    }
    return value;
}

/* The upper data is left out: reading it advances the ADPCM-B memory
** pointer. */
UInt8 ym2608Peek(YM2608* ym2608, int offset)
{
    Ym2608Chip& chip = ym2608->host->chip;

    switch (offset & 3) {
    case 0:
        return chip.read_status();
    case 1:
        return chip.read_data();
    case 2:
        return chip.peekStatusHi();
    default:
        return 0xff;
    }
}

void ym2608Write(YM2608* ym2608, int offset, UInt8 value)
{
    int hi = (offset >> 1) & 1;

    mixerSync(ym2608->mixer);
    adpcmBAdvance(ym2608, boardSystemTime());

    if (offset & 1) {
        if (ym2608->host->chip.upperAddress() == (hi != 0)) {
            if (writeAudible(ym2608, hi, ym2608->host->chip.addressInHalf(), value)) {
                boardEndBoost();
            }
            countKeys(ym2608, hi, ym2608->host->chip.addressInHalf(), value);
            ym2608->regs[hi][ym2608->host->chip.addressInHalf()] = value;
        }
    }
    else {
        ym2608->address[hi] = value;
    }
    ym2608->host->chip.write(offset & 3, value);
    ym2608->host->chip.updateAdpcmBStatus();

    if ((offset & 3) == 3 && ym2608->host->chip.upperAddress() &&
        ym2608->host->chip.addressInHalf() <= 0x10) {
        ym2608->host->chip.writeHeard(value);
        adpcmBSchedule(ym2608);
    }

    /* Selecting address 2Dh-2Fh changes the prescaler. */
    if (ym2608->host->chip.prescale() != ym2608->prescale) {
        setRates(ym2608);
        /* The next chip sample starts now, as the streams' do. */
        ym2608->adpcmBFrag = 0;
        adpcmBSchedule(ym2608);
    }
}

void ym2608SaveState(YM2608* ym2608)
{
    SaveState* state = saveStateOpenForWrite("ym2608");
    std::vector<uint8_t> chipState;
    std::vector<Int16> fmHistory;
    std::vector<Int16> ssgHistory;
    ymfm::ymfm_saved_state saver(chipState, true);
    UInt32 now = boardSystemTime();

    /* Brought up to now, so that a load hands the heard copy the point the
    ** sound had reached; a flag this changes, the timer due by now changes
    ** before the next instruction too. */
    adpcmBAdvance(ym2608, now);
    ym2608->host->chip.save_restore(saver);
    ym2608->fm.save(fmHistory);
    ym2608->ssg.save(ssgHistory);

    saveStateSet(state, "timerActiveA",  ym2608->timerActive[0]);
    saveStateSet(state, "timerTimeoutA", ym2608->timerTimeout[0]);
    saveStateSet(state, "timerActiveB",  ym2608->timerActive[1]);
    saveStateSet(state, "timerTimeoutB", ym2608->timerTimeout[1]);
    saveStateSet(state, "busyLeft",      busyLeft(ym2608, now));
    saveStateSet(state, "irqAsserted",   ym2608->irqAsserted);
    saveStateSet(state, "mixerRate",     ym2608->sampleRate);
    saveStateSet(state, "fmAcc",         ym2608->fmAcc);
    saveStateSet(state, "ssgAcc",        ym2608->ssgAcc);
    saveStateSet(state, "adpcmBFrag",    ym2608->adpcmBFrag);
    saveStateSet(state, "fmHistorySize", (UInt32)(fmHistory.size() * sizeof(Int16)));
    saveStateSetBuffer(state, "fmHistory", fmHistory.data(), (UInt32)(fmHistory.size() * sizeof(Int16)));
    saveStateSet(state, "ssgHistorySize", (UInt32)(ssgHistory.size() * sizeof(Int16)));
    saveStateSetBuffer(state, "ssgHistory", ssgHistory.data(), (UInt32)(ssgHistory.size() * sizeof(Int16)));
    saveStateSet(state, "address0",      ym2608->address[0]);
    saveStateSet(state, "address1",      ym2608->address[1]);
    saveStateSetBuffer(state, "regs", ym2608->regs, sizeof(ym2608->regs));
    saveStateSet(state, "adpcmRamSize",  ym2608->adpcmRamSize);
    saveStateSetBuffer(state, "adpcmRam", ym2608->adpcmRam, ym2608->adpcmRamSize);
    saveStateSet(state, "chipStateLayout", CHIP_STATE_LAYOUT);
    saveStateSet(state, "chipStateSize", (UInt32)chipState.size());
    saveStateSetBuffer(state, "chipState", chipState.data(), (UInt32)chipState.size());

    saveStateClose(state);
}

void ym2608LoadState(YM2608* ym2608)
{
    SaveState* state = saveStateOpenForRead("ym2608");
    std::vector<uint8_t> chipState;
    std::vector<Int16> fmHistory;
    std::vector<Int16> ssgHistory;
    UInt32 size;
    int i;

    if (saveStateIsEmpty(state)) {
        saveStateClose(state);
        return;
    }

    ym2608->timerActive[0]  =        saveStateGet(state, "timerActiveA",  0);
    ym2608->timerTimeout[0] =        saveStateGet(state, "timerTimeoutA", 0);
    ym2608->timerActive[1]  =        saveStateGet(state, "timerActiveB",  0);
    ym2608->timerTimeout[1] =        saveStateGet(state, "timerTimeoutB", 0);
    ym2608->busyEnd         =        boardSystemTime() + saveStateGet(state, "busyLeft", 0);
    ym2608->irqAsserted     =        saveStateGet(state, "irqAsserted",   0);
    /* A state saved between a CSM key-on and the sample it goes into does
    ** not say so; preparing the channels once more is harmless otherwise. */
    ym2608->csmPending      = 1;
    ym2608->address[0]      = (UInt8)saveStateGet(state, "address0",      0);
    ym2608->address[1]      = (UInt8)saveStateGet(state, "address1",      0);
    saveStateGetBuffer(state, "regs", ym2608->regs, sizeof(ym2608->regs));

    /* A state saved with a different RAM size keeps only what fits. */
    size = saveStateGet(state, "adpcmRamSize", 0);
    if (size > 0) {
        memset(ym2608->adpcmRam, 0xff, ym2608->adpcmRamSize);
        saveStateGetBuffer(state, "adpcmRam", ym2608->adpcmRam, ym2608->adpcmRamSize);
    }

    size = saveStateGet(state, "chipStateSize", 0);
    if (size > 0) {
        /* Sized as this build saves the chip; a shorter state leaves the
        ** rest as it is. */
        ymfm::ymfm_saved_state saver(chipState, true);
        ym2608->host->chip.save_restore(saver);
        saveStateGetBuffer(state, "chipState", chipState.data(), (UInt32)chipState.size());
        ymfm::ymfm_saved_state loader(chipState, false);
        ym2608->host->chip.save_restore(loader);
        ym2608->host->chip.keepPrescaleValid();

        /* The ADPCM-B channel is the one part whose values changed their
        ** meaning between the layouts, at the same size. Read as they are
        ** they leave its output and its address somewhere else, so the
        ** channel starts over; ADPCM-B that was playing is silent after
        ** the load, and everything else goes on. */
        if (saveStateGet(state, "chipStateLayout", 1) != CHIP_STATE_LAYOUT) {
            ym2608->host->chip.restartAdpcmB();
        }
    }

    /* The prescaler comes with the chip's state. The streams go on where
    ** they were only if they were taken at these very rates; a state from
    ** another mixer rate, or one that does not hold them, starts them over. */
    setRates(ym2608);
    /* A state without it, or with a value no save makes, starts a chip
    ** sample now. */
    ym2608->adpcmBRef  = boardSystemTime();
    ym2608->adpcmBFrag = saveStateGet(state, "adpcmBFrag", 0);
    if (ym2608->adpcmBFrag >= (UInt64)boardFrequency() * ym2608->fmClocks) {
        ym2608->adpcmBFrag = 0;
    }
    fmHistory.resize(2 * ym2608->fm.getTaps());
    ssgHistory.resize(ym2608->ssg.getTaps());
    if (saveStateGet(state, "mixerRate", 0) == ym2608->sampleRate &&
        saveStateGet(state, "fmHistorySize", 0) == fmHistory.size() * sizeof(Int16) &&
        saveStateGet(state, "ssgHistorySize", 0) == ssgHistory.size() * sizeof(Int16)) {
        ym2608->fmAcc  = saveStateGet(state, "fmAcc",  0);
        ym2608->ssgAcc = saveStateGet(state, "ssgAcc", 0);
        saveStateGetBuffer(state, "fmHistory", fmHistory.data(), (UInt32)(fmHistory.size() * sizeof(Int16)));
        saveStateGetBuffer(state, "ssgHistory", ssgHistory.data(), (UInt32)(ssgHistory.size() * sizeof(Int16)));
        ym2608->fm.load(fmHistory);
        ym2608->ssg.load(ssgHistory);
    }

    saveStateClose(state);

    for (i = 0; i < 2; i++) {
        boardTimerRemove(ym2608->timer[i]);
        if (ym2608->timerActive[i]) {
            boardTimerAdd(ym2608->timer[i], ym2608->timerTimeout[i]);
        }
    }
    ym2608->host->chip.followAdpcmB();
    adpcmBSchedule(ym2608);
    if (ym2608->irqMask != 0) {
        if (ym2608->irqAsserted) {
            boardSetInt(ym2608->irqMask);
        }
        else {
            boardClearInt(ym2608->irqMask);
        }
    }
}

void ym2608GetDebugInfo(YM2608* ym2608, DbgDevice* dbgDevice)
{
    static const char* bankName[2] = { "YM2608 (lower)", "YM2608 (upper)" };
    DbgRegisterBank* regBank;
    char name[8];
    int hi;
    int r;

    for (hi = 0; hi < 2; hi++) {
        regBank = dbgDeviceAddRegisterBank(dbgDevice, bankName[hi], 256);
        for (r = 0; r < 256; r++) {
            sprintf(name, "R%.2x", r);
            dbgRegisterBankAddRegister(regBank, r, name, 8, ym2608->regs[hi][r]);
        }
    }

    dbgDeviceAddMemoryBlock(dbgDevice, "ADPCM RAM", 0, 0, ym2608->adpcmRamSize, ym2608->adpcmRam);
}

}
