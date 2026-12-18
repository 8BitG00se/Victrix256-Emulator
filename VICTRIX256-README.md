# Victrix256 Emulator
(c) 2026 Mong00se. A fork of VICE (GPL v2-or-later). Base: VICE svn-mirror commit 1c14612f1f6258f71da78586c2840d97b6605f77.

Plays like VICE. A shortcut key opens the colour swatch and menu in the border. Freeze, PICK, rewind (in progress).
Build log of this fork: see docs/BUILD-LOG.md

## Keys (F9 opens the panel)
F9 panel on/off - F8 screenshot (anywhere, or P in the panel) - F10 rewind (anywhere) - with the panel open: Tab/Shift+Tab layer, Space hide/show, S solo, A all on,
F freeze, R rewind, click picture = pick, click swatch = set, Shift+click = whole layer, Del = put back, Shift+Del = put all back,
Z undo, Y redo, W save pack, L load pack, X random colours (Shift+X everywhere), O compare with the original, Esc close. 1 and 2 red down and up, 3 and 4 green, 5 and 6 blue (or click the R, G, B bars at the right end of the status line), 0 resets the colour (set any colour exactly; it is saved in the pack).
V next CRT look (off, soft PAL TV, sharp monitor, arcade, old TV), E save the 256 palette as a GIMP .gpl, I load it back,
K cheats on/off (file <config>/victrix256/cheats/<game>.txt, lines like '0A22 09 LIVES'), cheat finder: [ snapshot, then ] value went down, ; stayed the same, ' went up.
Feedback log: Shift+F9 (anywhere) saves <config>/victrix256/logs/victrix256-log-<date>-<time>.txt - a short list of what you did (game name, freeze, rewind, picks, packs, shots) with your emulator version and system. No file paths, user names or game data. Read it, then upload it with your feedback.
Packs: <config>/victrix256/packs/<game>.vxp. A new game always starts raw, then loads its own pack if it has one.
