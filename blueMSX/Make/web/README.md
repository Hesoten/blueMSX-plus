# Web version

This folder builds blueMSX+ as a web page with Emscripten. The page needs Safari 16.4 or later, or a
current version of Chrome, Edge or Firefox.

It also includes experimental WebXR support with A-Frame framework showing the MSX screen onto a virtual 3d screen in VR and maps VR controller inputs to the MSX controls. Tested on this devices:

- PICO 4
- Meta Quest 3
- Steam Frame

These features of the Windows version are missing:

- Tools: Debugger, Trace Logger, VDP Viewer, MCP Server, Trainer, Machine Editor, Input Editor
- Recording: video, audio and replay
- Joystick ports: port 2, mouse, light guns, Arkanoid Pad and dongles
- Devices: MIDI, printers, serial ports, network (SM-X WiFi and ObsoNET), CD-ROM drives, video input,
  Game Reader and Nowind
- Media: mounting a directory as a disk, creating blank disk and hard disk images, physical drives, save
  states of the Windows version (`.sta`), and ColecoVision and Sega cartridge files (`.col`, `.sg`,
  `.sc`, `.sms`)
- Others: keyboard shortcuts, the Scale2x and hq2x filters, HDR, file history and command line options

## Building

GNU make, Python 3 and Emscripten (tested with 7.0.5) must be on the path.

    make -j8        # writes out/
    make serve      # http://localhost:8000
    make site       # writes site/ and site.zip for a web server

- Without HTTPS, for example at the address of a PC on the LAN, the page uses an older audio API.
- Add new core files to `sources.txt`.
- Only the C-BIOS machines are built in. Other machines are imported on the page.
- `out/machines.zip` contains the C-BIOS machines and the shared ROMs. `MACHINES` in the `Makefile` lists
  the machines.

## Source

- `Src/Web/`: the part around the core. `WebStubs.c` replaces the host functions that are missing.
- `Src/Web/page/`: the page. `worker.js` runs the core. `en.js` contains the English translations of the
  Japanese texts, and `make` stops when one is missing.
- `Src/Web/site/`: the files that `make site` adds, for example for offline use.
- `Make/web/compat/`: replacements for the Windows names that the shared sources use.

## Putting it on a server

- The server must use HTTPS, return 404 for missing files, and send the headers in `_headers`. Cloudflare
  Pages reads that file itself.
- `install.js` sends an empty `POST /count` each time the page is opened, and `_worker.js` answers it on
  Cloudflare Pages to count the page opens. For another server, remove `countOpen()` from `install.js`
  and the sentence about it from `help.html` and `en.js`.
- The site is distributed under the GPL, so its source code must be public. If you changed it, also
  change the link to the source code in `page/index.html`.

## Licenses

Each source file states its license. `out/licenses.txt` contains the notices of everything in the build.
