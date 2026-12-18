# Build log
(c) 2026 Mong00se

- Step 1: clean VICE fork at 1c14612f; full-border mode 400x284 (PAL), shown as 396x284.
- Step: undo (Z) and redo (Y) of colour changes (64 deep); W saves and L loads the colour pack for the game, in the frozen VICTRIX1 pack format (graphics = group $00, border = $E0, sprite n = $F0+n) in <config>/victrix256/packs/<game>.vxp; the last pack is kept as .bak; a new game loads raw, then its own pack if it has one. Tested headless: save, auto-load, undo, redo.
- Step: closing the panel (F9 or Esc) gives the game back if it was frozen; the background colour can be picked and changed like any other layer (click the background, click a swatch).
- Step: attaching a cartridge, disk or tape (smart attach too) starts a new game: raw colours, then its pack if it has one.
- Step: rewind - a snapshot every half second into a ring of 40 files (the last 20 seconds); F10 anywhere, or R in the panel, goes back 1-1.5 s a press, hold to run backwards (tested headless: the snapshot is written, the restore works and the game goes on running).
- Step: X gives the picked layer random colours (one hue per layer, shades follow the original brightness), Shift+X does every layer; O shows the original colours and back (compare); packs now carry the real C64 colours in slots 0-15.
- RGB editor: keys 1/2 red -/+, 3/4 green, 5/6 blue, 0 reset the picked colour; saved in the pack palette block; new game clears. Tested headless.
- Step: screenshot - F8 anywhere (or P in the panel) saves <config>/victrix256/shots/<game>-NNN.png with your colours; needs the GTK build to check.
- Step: CRT presets (V, five looks via the VICE screen resources), palette export/import as GIMP .gpl (E / I), cheats (K; poke file per game) with a cheat finder ([ ] ; '). victrix-pack.c compiles here; panel/ui/kbd edits are one-liners that need the GTK build on the Windows build PC to check.
- Step: R, G, B slider bars with values at the right end of the status line; click a bar to set that channel of the picked colour (keys 1-6 still work). Needs the GTK build to check.
