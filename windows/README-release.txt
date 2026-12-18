VICTRIX256 EMULATOR 3        (c) 2026 Mong00se
Free software, GPL v2 or later. A fork of VICE (the Versatile Commodore Emulator) - the program is still VICE's x64sc, with the Victrix256 colour panel added.
Repaint any C64 game in 256 colours.

START
1. Drag your own Commodore ROMs into the C64 folder (kernal, basic, chargen) and the 1541 drive ROM into the DRIVES folder.
2. Drag your own games into the games folders (disks, programs, cartridges, tapes, snapshots).
3. Double-click bin\x64sc.exe (or Victrix256.bat). Or drag a game onto Victrix256.bat.
No ROMs and no games are included - bring your own. Experimental, and always will be unfinished.

WHERE THINGS GO
  C64\               kernal-901227-03.bin  basic-901226-01.bin  chargen-901225-01.bin
  DRIVES\            dos1541-325302-01+901229-05.bin
  games\disks        .d64 .g64 .d71 .d81
  games\programs     .prg .p00 .t64 .lnx
  games\cartridges   .crt
  games\tapes        .tap .t64
  games\snapshots    .vsf
Open a game from the emulator's File menu, or drag a file onto Victrix256.bat.

YOUR COLOURS (PACKS)
Games do NOT need their own folders. Press W in the colour panel to save your colours as a pack; the pack is named after the game's FILE NAME
(Monty on the Run.crt -> MONTY-ON-THE-RUN), so the next time you open that same file its colours load by themselves, wherever the file lives.
Rename or copy a game file and it counts as a new game. Packs, screenshots, logs, cheats and palettes are kept in
%APPDATA%\vice\victrix256 - double-click "Open my colour packs.bat" to go there. Copy a .vxp pack file to share your colours.

KEYS (F9 opens the colour panel)
F9 panel - F8 screenshot - hold F5 REWIND (last 30 seconds, let go to play on) - Shift+F9 save a feedback log
In the panel: F freeze, arrows edit the picked colour (left/right = colour, up/down = shade, Shift+left/right = hue),
Enter = all 16 colours of the layer, Space hide / S solo (a picked colour = just that colour), C link, T objects, click picture = pick, click swatch = set,
Shift+click = whole layer, Z undo, Y redo, O compare, X random, W save pack, L load pack, Esc close.
Every key: KEYMAP.txt in this folder, or https://github.com/8BitG00se/Victrix256-Emulator (VICTRIX256-README.md)

FEEDBACK
Press Shift+F9 to save a short log (no file paths or user names), then send it with your feedback.

CREDITS
Thanks to the VICE Team and everyone VICE builds on. See CREDITS.md and COPYING.
Not affiliated with Commodore or the VICE Team.
