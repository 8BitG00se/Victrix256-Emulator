# Victrix256 Emulator

**Repaint any Commodore 64 game in 256 colours.** A free Windows emulator, a fork of [VICE](https://vice-emu.sourceforge.io/) (GPL v2 or later).

Freeze the game, click a part of the picture, click a swatch, and only that part changes colour. Save your colours as a pack and they load again with the game. Rewind a few seconds when you die.

> **Experimental, and always will be unfinished.** It is a hobby project. It works for me and I keep tinkering, but expect rough edges. Issues go to the forum thread, not to this repo.

(c) 2026 Mong00se - part of the Octophonic 64 project.

## Download

Get the zip from **[Releases](../../releases)**: unzip it anywhere. Needs Windows 10 or 11, nothing to install.

**No ROMs and no games are included.** Drag your own C64 ROMs into the `C64` folder and the 1541 drive ROM into `DRIVES` (each has a note), and your own games into `games`. Then double-click `bin\x64sc.exe` or `Victrix256.bat`. The program is VICE's own `x64sc`, with the Victrix256 colour panel added.

## Tested on

Only on my own PC so far: Intel Core i7-8700K (6 cores), 32 GB RAM, NVIDIA GeForce RTX 5070 Ti, Windows 11 Pro. It uses VICE's cycle-exact C64 core (x64sc) with the GTK3 front end, so an ordinary desktop PC from the last several years should be fine, but I have not tested anything else and have not measured a minimum. If it runs (or doesn't) on yours, tell me on the forum with your CPU and graphics card.

## Keys

F9 opens the colour panel, F8 takes a screenshot, F10 rewinds, Shift+F9 saves a short feedback log (no file paths or user names). Everything else is in [VICTRIX256-README.md](VICTRIX256-README.md).

## What is here

- The full source of the emulator, as built for the release: VICE with the Victrix256 changes (`src/video/victrix-*.c`, `src/victrix-ui.c`, and small changes in `src/viciisc/` and `src/arch/gtk3/kbd.c`).
- `windows/` - the MSYS2 build script, the launcher and the release readme.
- `demos/victrix256-test-card/` - a small test card program (mine) to try the colours on.
- `docs/BUILD-LOG.md` - what was added, step by step.

The Commodore ROM files that normally sit in VICE's `data` folder are **not** included. See [BUILD.md](BUILD.md).

## Credits

- **The VICE Team** - Victrix256 is a fork of [VICE, the Versatile Commodore Emulator](https://vice-emu.sourceforge.io/). Everything that makes it a C64 emulator is their work; the people behind it are listed in `doc/vice.texi` and in the VICE documentation. Source: [VICE-Team/svn-mirror](https://github.com/VICE-Team/svn-mirror).
- **Everyone VICE builds on** - reSID / reSIDfp for the SID chip, GTK, libpng and the others named in VICE's documentation.
- **Victrix256 changes** - the colour panel (swatches, layers, picking, packs), the RGB sliders, CRT looks, cheats, rewind, the feedback log and the Windows packaging: Mong00se.
- **Test card demo** - Mong00se (`demos/victrix256-test-card`).
- **C64 ROMs and games** - not included and not mine. They belong to their owners; bring your own.

Not affiliated with Commodore or the VICE Team. Full list: [CREDITS.md](CREDITS.md).

## Licence

GPL v2 or later, as VICE. See [COPYING](COPYING) and [CREDITS.md](CREDITS.md). Thanks to the VICE Team and everyone VICE builds on. Not affiliated with Commodore or the VICE Team.
