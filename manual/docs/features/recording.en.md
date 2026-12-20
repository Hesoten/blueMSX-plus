# Recording

blueMSX+ can record the screen as video, record the sound, save screenshots, and record and play back your operations (replay). Set the save location and how files are named in [Options] → [Capture].

![Capture settings](../assets/settings/dialog-capture.en.png)

Set the save location and how files are named separately for [Audio Recording], [Video Recording], [Screenshot] and [Replay Recording]. The choices for naming files are as follows.

| Choice | Description |
| --- | --- |
| Auto-name file (default) | Saves the file in the save folder with a numbered file name |
| Prompt for filename | Shows a dialog when saving, where you enter the file name |

When [Show toast on capture completion] is on (on by default), the message "Saved: (path of the saved file)" appears for a few seconds at the bottom left of the MSX screen when saving is finished. The message is shown in the blueMSX+ window; it is not a Windows notification.

## Recording video { #recording-video }

Start recording (live recording) with [File] → [Record Video], and stop it with [File] → [Stop Video]. While recording, the item in the [File] menu changes to [Stop Video] and a red mark appears on its left.

![The [File] menu while recording video](../assets/features/recording-menu-video.en.png)

Video is saved in MP4 format at 1280×960 pixels. Live recording and [exporting a replay](#exporting-to-video) use the same format. Choose the codec with [Codec] on the [Capture] tab.

| Choice | Description |
| --- | --- |
| H.264 (AVC) (default) | Records in H.264 |
| H.265 (HEVC) | Records in H.265. When recording in HDR, this choice is fixed |

Live recording records what is shown in the window. When you use [rewind](rewind.md) or step forward or back frame by frame, that picture and sound are recorded too.

[When emulation speed changes] on the [Capture] tab selects how video is recorded when the speed changes, for example when running at maximum speed.

| Choice | Description |
| --- | --- |
| Record at the speed shown (default) | Records at the speed that was shown |
| Record as normal-speed video | Records every frame, including the parts where the speed was raised, and makes a video that plays at normal speed. Sound that cannot be played at normal speed is not recorded |

To record in HDR, turn on [Record in HDR] in [Options] → [Video] (see [Record in HDR](../settings/video.md#record-in-hdr)).

Recording requires the Direct3D 12 display driver. If you use another driver, a dialog appears when you start recording and asks whether to switch to Direct3D 12 and start recording.

You can also use the shortcuts [Record video: Start], [Record video: Start As...], [Record video: Stop] and [Record video: Toggle] (not assigned by default).

## Replay { #replay }

Replay records operations such as key input and plays the same operations back later. The recording is saved as a `.cap` file.

Use the submenu [File] → [Replay].

| Menu item | Shortcut | Description |
| --- | --- | --- |
| Record | `LCtrl + LAlt + X` | Starts recording operations |
| Stop | `LCtrl + LAlt + C` | Stops recording and saves it as a replay file |
| Append | `LCtrl + LAlt + X` | Shown while a replay is playing (see [Append](#append)) |
| Replay from File... | `LCtrl + LAlt + B` | Selects a replay file (`.cap`) and plays it |
| Replay Last Recording | `LCtrl + LAlt + N` | Plays the replay recorded last |
| Export Replay to Video... | `LCtrl + LAlt + V` | Exports a replay to a video file (MP4) (see [Exporting to a video file](#exporting-to-video)) |

While recording, the first item of the submenu changes to [Stop] and a red mark appears on its left.

![The [Replay] submenu while recording a replay](../assets/features/recording-menu-replay.en.png)

### Append { #append }

While a replay is playing, the first item of the submenu changes to [Append].

![The [Replay] submenu while playing a replay](../assets/features/recording-menu-replay-append.en.png)

When you select [Append], the replay stops playing at that point, and from there on your own operations are recorded. The operations in the replay after that point are not used. When you select [Stop], the operations played up to that point and the newly recorded operations are saved together as a new replay file. The file is named according to the [Replay Recording] setting on the [Capture] tab. The original replay file that was playing is not changed.

For example, you can play a replay that went wrong partway through up to just before the mistake, redo the operations from there, and keep the result as a separate replay.

### Exporting to a video file { #exporting-to-video }

When you select [Export Replay to Video...], a dialog appears where you specify the files to export.

![The [Render Replay to Video] dialog](../assets/features/recording-render-dialog.en.png)

| Item | Description |
| --- | --- |
| Replay file to render (.cap) | The replay file to export. At first it contains the replay file recorded or played last. You can select a file with [...] on the right |
| Output video file (.mp4) | The video file to write. When you select a replay file, this is set to a file with the same name in the same folder, with the extension `.mp4`. You can choose another location with [...] on the right |

When you click [OK], emulation stops, the replay plays from the beginning, and it is exported to the video file. During the export, the dialog shows a preview and the progress. You can stop with [Cancel], but the part of the file written up to then is kept. When the export is finished, a message shows the path of the saved file.

Like live recording, exporting requires the Direct3D 12 display driver. The video format is the same as in [Recording video](#recording-video).

## Recording audio { #recording-audio }

Start recording with [File] → [Record Audio] (`LShift + F7`), and stop it with [File] → [Stop Audio]. While recording, the item in the [File] menu changes to [Stop Audio] and a red mark appears on its left.

![The [File] menu while recording audio](../assets/features/recording-menu-audio.en.png)

Audio is saved in WAV format.

The recorded sound follows the mixer settings (see [Mixer & Audio Viewer](mixer.md)).

## Screenshots { #screenshots }

[File] → [Take Screenshot] (`PrScr`) saves the current screen as a PNG image file. To save an image without display effects, use the shortcuts [Small unfiltered screenshot capture] (`RAlt + F11`) and [Large unfiltered screenshot capture] (`RAlt + F12`).
