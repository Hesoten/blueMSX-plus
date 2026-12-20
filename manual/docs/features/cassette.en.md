# Cassette Tape

Use [File] → [Cassette] for cassette tapes. For the list of menu items, see [ROM, Disk & Tape](../basics/media.md#cassette-tapes).

## Supported formats { #supported-formats }

| Format | Loading | Writing (saving) |
| --- | --- | --- |
| `.cas` | Yes | Yes |
| `.wav` | Yes | Yes |
| `.tsx` | Yes | — |

## Loading { #loading }

1. Select the tape image with [File] → [Cassette] → [Insert]
2. Run a load command in MSX BASIC (for example, `CLOAD`, `BLOAD "CAS:",R`, `RUN "CAS:"`)
3. Wait until loading has finished

!!! note "With C-BIOS"
    These are MSX-BASIC commands. They cannot be used with C-BIOS machine configurations (see [About C-BIOS](../getting-started/cbios.md#c-bios-limitations)).

## Setting the tape position { #setting-the-tape-position }

Select [Set Position] (`LCtrl + LAlt + F11`) to open the [Tape Position] dialog. It lists the files on the tape with the columns [Position], [Type] and [Filename]. Select a file in the list and click [OK] to move the tape position to the beginning of that file.

![The Tape Position dialog](../assets/features/cassette-window.en.png)

In [Type], a BASIC program saved with `CSAVE` is `BAS`, a file saved with `BSAVE` is `BIN`, and a file saved in ASCII format with `SAVE "CAS:..."` or similar is `ASCII`. Files that match none of these are shown as `Custom`. If you turn off [Show Custom Files], `Custom` files are not shown in the list.

## Saving { #saving }

1. Create the tape image to save to with [File] → [Cassette] → [Insert New Tape Image]
2. Run a save command in MSX BASIC (for example, `CSAVE "NAME"`, `SAVE "CAS:NAME"`)
3. If needed, save the tape image to another file with [Save Cassette Image As...]

While [Use Cassette Image Read Only] is on, you cannot save to the tape. This setting is on by default, and it is turned off automatically when you select [Insert New Tape Image]. To save to an existing tape image, turn it off yourself.

There is also a setting that speeds up emulation while the cassette tape is being accessed (see [Accelerate during device access] in [Emulation Settings](../settings/emulation.md#emulation-speed)).

## If a tape does not load { #if-a-tape-does-not-load }

- Check that the tape has been rewound to the beginning
- Use [Set Position] to move to the position of the file you want, and then load it
- With the `.wav` format, loading may fail depending on the volume and the condition of the waveform
