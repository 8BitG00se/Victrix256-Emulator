VICTRIX256 TEST CARD - a 1970s-style CRT test card for a plain C64   (c) 2026 Mong00se

A test card made of separate parts: eight colour bars, a grey-step ramp, resolution gratings, a chunky
block-built circle, a convergence grid, corner squares, colour chips, a castellated edge and two moving
sprites (a dot that orbits the ring and a marker that sweeps the grey steps). Each part is its own
colour, so Victrix256's picker can repaint it on its own, and the layer view can isolate it.

It is plain 6502 for a stock C64: hires bitmap and two hardware sprites. No OctoVIC and no REU, so
there is only a PRG.

RUN
  Load it in Victrix256 (or any C64): LOAD"*",8,1 from a disk, or open the PRG directly, then RUN.
  In Victrix256: press freeze, pick a part and a colour, then rewind to watch the sprites go back
  while your colours stay.
  Leave with RUN/STOP + RESTORE.

FILES
  VICTRIX256 TEST CARD.prg          the program (loads at $0801, 10 SYS2061)
  VICTRIX256 TEST CARD preview.mp4  a 10 second recording of it running
  source/victrix_card.asm           the program, for ACME
  source/carddata.inc               the bitmap, colours and sprite data it includes
  source/gen_victrix_card.py        draws the card and writes carddata.inc (and the website copy)

TO CHANGE IT
  The lettering is the stock C64 character set. gen_victrix_card.py reads it from a chargen ROM file you supply
  (not included): C64_CHARGEN=/path/to/chargen.bin python3 gen_victrix_card.py
  Edit gen_victrix_card.py (the card is drawn in a few lines, one "key" per recolourable part), run it,
  then assemble victrix_card.asm with ACME:  acme -f cbm -o "VICTRIX256 TEST CARD.prg" victrix_card.asm
  (gen_victrix_card.py also writes MARKY.txt: if the value in it differs from MARKY at the top of
  victrix_card.asm, copy it across.)

(c) 2026 Mong00se
