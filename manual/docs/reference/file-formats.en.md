# File Formats

These are the formats of the files blueMSX+ can open and the files it creates.

## Media { #media }

| Type | Extensions | Read | Write |
| --- | --- | --- | --- |
| ROM image | `.rom`, `.ri`, `.mx1`, `.mx2`, `.col`, `.sg`, `.sc`, `.sms` | Yes | — |
| Disk image | `.dsk`, `.di1`, `.di2`, `.360`, `.720`, `.sf7` | Yes | Yes |
| Tape image | `.cas`, `.wav` | Yes | Yes |
| Tape image | `.tsx` | Yes | — |
| Hard disk / SD card image | `.dsk`, `.di1`, `.di2`, `.360`, `.720`, `.sf7` | Yes | Yes |

In the insert dialog, if you select [All Files] as the file type, you can also select files with other extensions. For how to insert each kind of media, see [ROM, Disk & Tape](../basics/media.md).

Besides image files, you can insert the following as disks.

- Directory: Inserts a directory on the PC as a floppy disk or a hard disk. Changes the MSX made are written back to the directory after confirmation, for example when it is ejected (see [Inserting a directory](../basics/media.md#inserting-a-directory))
- Physical drive: Inserts USB media or an SD card connected to the PC as a drive of the MegaFlashROM SCC+ SD or the Rookie Drive NX, and reads and writes it directly (see [Physical drives](../basics/media.md#physical-drives))

## zip files { #zip-files }

ROM images, disk images and tape images can be inserted directly from zip files. If the zip file contains no file of the required format, an error says so.

### zip files with several images { #zip-files-with-several-images }

If the zip file contains two or more files of the required format, a dialog appears for selecting the file to insert. The files are listed in order of file name; select one and click [OK], or double-click it.

- If there is a file with the same name as the file last inserted from a zip file into that drive or slot, that file is selected when the dialog opens
- When you select a ROM image, you can specify the ROM type in the [ROM Type] field
- If you check [Reset after insert], the machine is reset after the file is inserted

When you open a zip file that contains a mix of ROM, disk and tape images, for example by drag and drop, you also select the file to insert in the same dialog.

A zip file that contains two or more disk images is shown as a submenu in the list of recently used files in [File] → [Disk Drive A] (or [Disk Drive B]). The submenu lists the disk images in the zip file, and the disk image you select is inserted directly.

## Detecting the ROM type { #detecting-the-rom-type }

For how the type of ROM (mapper) is detected and specified, see [ROM cartridges](../basics/media.md#rom-cartridges). The ROM type used for ROMs that are not in the database can be changed with [Default ROM Type] in [Options] → [Files] (see [File Settings](../settings/files.md)).

## Other files { #other-files }

| Use | Format |
| --- | --- |
| State file | `.sta` |
| Replay | `.cap` |
| Video recording | `.mp4` |
| Audio recording | `.wav` |
| Screenshot | `.png` |
| Symbol file (debugger) | `.sym` (one symbol per line, such as `name equ value`) (see [Debugger](../features/debugger.md)) |
| Symbol file (MCP server) | `.sld`, `.sym`, `.noi`, `.map` and others (see [MCP Server](../features/mcp-server.md)) |
| Trainer cheat data | `.mcf` (`Tools/Cheats` folder) |
