# Sound Settings

You make the sound settings in [Options] → [Sound]. Here you set the sound driver and the backends for FM sound chip emulation. For MIDI devices, see [MIDI Settings](midi.md).

![Sound settings](../assets/settings/dialog-sound.en.png)

## Sound driver { #sound-driver }

- Sound driver: selects how audio is output

    | Choice | Description |
    | --- | --- |
    | No Sound | Outputs no audio |
    | DirectX driver | Outputs with DirectSound |
    | WASAPI driver (default) | Outputs in WASAPI shared mode. If it cannot start, outputs with DirectSound |

- Sound buffer size: sets the length of the buffer (default: 50 ms). A shorter buffer reduces latency, but on some systems the sound may break up. The buffer length actually used is shown on the right as `(actual buffer: NN ms)`

## Sound Chip Emulation { #sound-chip-emulation }

Turns emulation on or off for each of MSX-MUSIC, MSX-AUDIO and MoonSound (default: all on).

## Backend types { #backend-types }

For MSX-MUSIC and MSX-AUDIO, you can select the emulation implementation (backend).

| Backend | For | Description |
|---|---|---|
| Nuked OPLL | MSX-MUSIC | YM2413 implementation by Nuke.YKT ([Nuked-OPLL](https://github.com/nukeykt/Nuked-OPLL)) |
| emu2413 | MSX-MUSIC | YM2413 implementation by Mitsutaka Okazaki ([emu2413](https://github.com/digital-sound-antiques/emu2413)) |
| emu8950 | MSX-AUDIO | Y8950 implementation by Mitsutaka Okazaki ([emu8950](https://github.com/digital-sound-antiques/emu8950)) |
| openMSX | MSX-AUDIO | The MSX-AUDIO implementation taken from openMSX |
| original blueMSX | MSX-MUSIC, MSX-AUDIO | The implementation of the original blueMSX |

## MSX-MUSIC backend { #msx-music-backend }

Sets the backends used to emulate MSX-MUSIC (YM2413).

- emu2413, Nuked OPLL, original blueMSX: turn on the backends to use. You can turn on more than one (default: all on)
- Active backend: selects, from the backends that are on, the backend that actually outputs sound (default: [emu2413])
- Analog filter: selects a filter that reproduces the sound of the analog output stage of real hardware. It is not used when the active backend is [original blueMSX]

    | Choice | Description |
    | --- | --- |
    | Off (default) | Uses no filter |
    | Bright (LPF 12 kHz) | Reduces sounds above 12 kHz. High tones stay almost unchanged |
    | Clear (LPF 8 kHz) | Reduces sounds above 8 kHz |
    | Standard (LPF 5 kHz) | Reduces sounds above 5 kHz |
    | Soft (LPF 3.5 kHz) | Reduces sounds above 3.5 kHz |
    | Mellow (LPF 2.3 kHz) | Reduces sounds above 2.3 kHz. This gives the softest sound |
    | Custom | Reduces sounds above the frequency set with [LPF cutoff] |

    With any choice other than [Off], a filter that removes low sounds of 20 Hz and below is also used
- LPF cutoff: adjusts the cutoff frequency of the low-pass filter when [Custom] is selected for the analog filter. When you move the slider, the analog filter becomes [Custom]

## MSX-AUDIO backend { #msx-audio-backend }

Sets the backends used to emulate MSX-AUDIO (Y8950).

- emu8950, openMSX, original blueMSX: turn on the backends to use. You can turn on more than one (default: all on)
- Active backend: selects, from the backends that are on, the backend that actually outputs sound (default: [emu8950])

## Comparing backends { #comparing-backends }

When more than one backend is enabled, you can switch the active backend while the emulation is running and compare how they sound. Besides this dialog, you can switch it with the buttons in the [Detailed Mixer](../features/mixer.md#detailed-mixer) and with the shortcuts [Cycle MSX-MUSIC audio backend] / [Cycle MSX-AUDIO audio backend] (these shortcuts have no default keys).

If you do not compare backends, disabling all backends except the active one reduces the CPU load.

To adjust the volume, see [Sound Mixer](../features/mixer.md#mixer) and [Detailed Mixer](../features/mixer.md#detailed-mixer).
