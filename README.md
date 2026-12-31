# Kid Pix for Wii, Wii U and Switch

**Version:** 0.4.0 · **Coder:** quatric

A homebrew port, written in C, of the
[jskidpix](https://github.com/vikrum/kidpix) HTML/JS recreation of Kid Pix 1.0
(with [KidPad](https://github.com/chrissotraidis/kidpad) as a second behaviour reference).
Drawing is done by a small software rasteriser into a 600x408 canvas. The Wii build shows it with
[GRRLIB](https://github.com/GRRLIB/GRRLIB); the Wii U and Switch builds draw the whole screen in
software (`platform/`).

Tools: Wacky Pencil, Line, Rectangle, Oval, Wacky Brush (28 brushes), Electric Mixer (15 effects),
Paint Can (21 textures), Eraser (13 erasers/effects), Alphabet, Rubber Stamps (1120 sprites),
Moving Van and the Undo Guy.

## Download

Grab the zip for your console from the [latest release](../../releases/latest) and extract it to the root of its SD card:

| Console | Zip | Start it from |
| --- | --- | --- |
| Wii (or vWii) | `kidpix-wii.zip` (SD or USB) | Homebrew Channel |
| Wii U with Aroma | `kidpix-wiiu.zip` | Wii U Menu |
| Switch with Atmosphère | `kidpix-switch.zip` | Homebrew Menu |

All three check GitHub for a newer release when they start and offer to install it.

## Printing

On the Wii and Wii U, Home > Print picture sends the drawing to a network printer, in color or black and white.
The screen finds printers on the network (or takes an IP address) and sets paper size and copies.

## Controllers

### Wii

Same set as GlowWii, plus a USB mouse:

| Device | Cursor | Notes |
| --- | --- | --- |
| Wiimote | IR pointer | A draw, B bigger, 1 undo, 2 alt, +/- colour, D-pad < > tool, ^ v option, HOME menu |
| Nunchuk | stick | Z = B, C = 1 |
| Classic Controller | sticks | A, B, X = 2, Y = 1, ZL/ZR/L/R = colour |
| GameCube pad | stick / C-stick | A, B, X = 2, Y = 1, L/R = colour, Start = menu |
| Wii U Pro (libwupc) | sticks | as Classic |
| Wii U GamePad (libwiidrc) | sticks | as Classic (needs Wii U VC with patched fw.img) |
| DualShock 3 (libsicksaxis) | sticks | Cross = A, Circle = B, Square = 1, Triangle = 2 |
| USB mouse | mouse | left = draw, right = bigger, middle = undo, wheel = colour |
| USB keyboard | arrows | Enter draw, Shift bigger, 1-0 - = tools, Tab colour, Backspace undo, Esc menu, type in Alphabet tool |

"Bigger" (B) enlarges brushes/stamps and constrains rectangles to squares; "alt" (2) copies instead
of moves with the Moving Van and skips outlines on shapes. Hold 2 and press +/- to change palette.

### Wii U

The GamePad's touch screen draws. GamePad, Wii U Pro and Classic Controllers: sticks move the cursor, A draws, B is bigger, X is alt, Y undoes, L/ZL and R/ZR change colour, D-pad picks the tool and option, HOME opens the menu. Wii Remotes work as on the Wii, and so do the GameCube adapter, USB pads, mouse and keyboard (through [libwiiuinput](https://github.com/quatric/libwiiuinput)).

### Switch

The touch screen draws. Sticks move the cursor, A draws, B is bigger, X is alt, Y or - undoes, L/ZL and R/ZR change colour, D-pad picks the tool and option, + opens the menu.

## Saving drawings

The Save tool (top of the tool column, or Menu > Save picture) writes a numbered PNG (`kidpix-001.png`, ...):

* Wii: `/apps/kidpix/saves/` on the SD card or USB drive
* Wii U: `/wiiu/apps/kidpix/saves/` on the SD card
* Switch: `/switch/kidpix/saves/` on the SD card

## Building

Clone with `--recurse-submodules`. All three need the art and sounds in `assets/` first:

    tools/prep_assets.sh path/to/jskidpix

### Wii U

devkitPro with `wiiu-dev`, `ppc-libpng` and `ppc-zlib`:

    make -f Makefile.wiiu          # kidpix.wuhb, assets inside

### Switch

devkitPro with `switch-dev`:

    make -f Makefile.switch        # kidpix.nro, assets inside

### Wii

Needs devkitPro with devkitPPC and libogc2, and the portlibs `libpng`, `libjpeg`, `freetype`, `zlib`.

    ./scripts/build_controller_portlibs.sh   # libwiidrc, libwupc, libsicksaxis -> portlibs/ppc
    ./scripts/build_grrlib.sh                # GRRLIB -> portlibs/ppc
    make                                     # boot.dol and the compressed boot-xz.dol
    make dist                                # dist/apps/kidpix -> copy `apps` to the SD card

`make` also writes `boot-xz.dol`, the same program packed into a self-extracting `.dol` a fraction of the size; `make dist` packages it as `boot.dol`. The first build downloads and builds [dolxz](https://github.com/FIX94/dolxz), which needs a host C compiler and liblzma (Debian/Ubuntu: `apt-get install liblzma-dev pkg-config`; macOS: `brew install xz`). `make NO_DOLXZ=1` skips this and uses the plain `.dol`.

The art and sounds are loaded at run time from `assets/` next to `boot.dol`. They are not stored in this
repository: CI downloads them from a pinned jskidpix commit and bundles them, with `boot.dol`, `meta.xml` and
`icon.png`, into the CI artifact and the GitHub release zip (tag `v*`). To install a release, unzip it and copy `apps` to the SD card. `src/textures_data.c`, `src/palettes_data.c` and
`src/font_data.c` are generated from jskidpix by `tools/gen_*.{js,py}` and are committed.

## Testing

* **Wii:** `make NO_DOLXZ=1 && tests/wii/pipe_test.py` boots the build in Dolphin, drives the Wii Remote pointer through an input pipe, draws, saves, and collects screenshots and the saved PNG. It needs `assets/` and mtools.
* **Wii U and Switch:** build with `KP_AUTOTEST=1` and copy `tests/script.txt` to `kidpix/test/script.txt` next to the saves folder (`sdcard/wiiu/apps/` in Cemu, `sdcard/switch/` in Ryujinx/Ryubing). The app plays it as input and saves screenshots there. Release builds have no such hook. The test build for Switch also skips asking for the firmware version, so emulators without firmware can run it.

## License

GPL-3.0, like jskidpix, whose texture/palette data and tool behaviour this port is based on.
Kid Pix is a trademark of its owner; this is an unofficial fan port.


---

## Contact

- Email: quatricsoftware@gmail.com
- Discord: https://discord.gg/GDsUqK498S

---

More open-source projects from [quatric software](https://quatricsoftware.com/).
