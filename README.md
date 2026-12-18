# Victrix256 Emulator

**Repaint any Commodore 64 game in 256 colours.** A free Windows emulator, a fork of [VICE](https://vice-emu.sourceforge.io/) (GPL v2 or later).

Freeze the game, click a part of the picture, click a swatch, and only that part changes colour. Save your colours as a pack and they load again with the game. Rewind a few seconds when you die.

> **Experimental, and always will be unfinished.** It is a hobby project. It works for me and I keep tinkering, but expect rough edges. Issues go to the forum thread, not to this repo.

(c) 2026 Mong00se - part of the Octophonic 64 project.

## Download

Get the zip from **[Releases](../../releases)**: unzip it anywhere and double-click `Victrix256.bat`. Needs Windows 10 or 11, nothing to install.

**No ROMs and no games are included.** Put your own C64 ROMs in the `roms` folder (see `roms\README-ROMS.txt` inside the zip) and your own games in `games`.

## Keys

F9 opens the colour panel, F8 takes a screenshot, F10 rewinds, Shift+F9 saves a short feedback log (no file paths or user names). Everything else is in [VICTRIX256-README.md](VICTRIX256-README.md).

## What is here

- The full source of the emulator, as built for the release: VICE with the Victrix256 changes (`src/video/victrix-*.c`, `src/victrix-ui.c`, and small changes in `src/viciisc/` and `src/arch/gtk3/kbd.c`).
- `windows/` - the MSYS2 build script, the launcher and the release readme.
- `demos/victrix256-test-card/` - a small test card program (mine) to try the colours on.
- `docs/BUILD-LOG.md` - what was added, step by step.

The Commodore ROM files that normally sit in VICE's `data` folder are **not** included. See [BUILD.md](BUILD.md).

## Licence

GPL v2 or later, as VICE. See [COPYING](COPYING) and [CREDITS.md](CREDITS.md). Thanks to the VICE Team and everyone VICE builds on. Not affiliated with Commodore or the VICE Team.
