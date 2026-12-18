# Building on Windows

(c) 2026 Mong00se

The release is built with MSYS2 (MinGW64). `windows/build.sh` installs what it needs with `pacman` and runs VICE's normal autogen / configure / make for the GTK3 build.

1. Install MSYS2 and open a **MINGW64** shell.
2. From the top of this repo: `bash windows/build.sh`.
3. The build ends with a Windows folder (`bin\x64sc.exe` and friends).

**ROMs.** VICE's source tree normally carries Commodore ROM files under `data/`. They are left out of this repo. For a run you need your own `kernal-901227-03.bin`, `basic-901226-01.bin`, `chargen-901225-01.bin` (C64) and, for disk drives, `dos1541-325302-01+901229-05.bin`, copied into the `C64` and `DRIVES` folders next to the built program. Anything else a machine wants goes the same way.

**Status.** The release zip on the Releases page was built from this source, but the build from this exact repo layout (ROMs removed) has not been re-run yet. If it breaks, tell me on the forum.
