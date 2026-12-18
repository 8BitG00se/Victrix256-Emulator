; VICTRIX256 TEST CARD - a 1970s-style CRT test card for a plain Commodore 64. (c) 2026 Mong00se
MARKY = 156
; 6502, ACME. Loads at $0801 (10 SYS2061). No OctoVIC, no REU: hires bitmap plus two sprites.
; Every part of the card (each colour bar, the ring, the grid, the gratings ...) is its own colour,
; so Victrix256's picker can repaint each one on its own. The two sprites move, so you can isolate them.
; Leave with RUN/STOP + RESTORE.
!cpu 6502
        * = $0801
        !byte $0b,$08,$0a,$00,$9e,$32,$30,$36,$31,$00,$00,$00
        jmp start
        !byte 40,99,41,32,50,48,50,54,32,77,111,110,103,48,48,115,101,0   ; "(c) 2026 Mong00se" - the (c) line, kept inside the program file

start   cld
        lda #$00
        sta $d020               ; border black
        sta $d021
        lda #$3b                ; hires bitmap on, 25 rows
        sta $d011
        lda #$c8                ; 40 columns, no multicolour
        sta $d016
        lda #$38                ; screen colours at $0c00, bitmap at $2000
        sta $d018
        lda #$00
        sta $d01c               ; sprites: single colour
        sta $d017               ; not stretched
        sta $d01d
        sta $d01b               ; in front of the card
        lda #$2c                ; sprite data at $0b00 and $0b40
        sta $0ff8
        lda #$2d
        sta $0ff9
        lda #$0a
        sta $d027               ; the orbiting dot: light red
        lda #$0d
        sta $d028               ; the scan marker: light green
        lda #$03
        sta $d015               ; sprites 0 and 1 on
        ldx #0
frame   lda $d012               ; wait for the bottom border, then move the sprites
        cmp #$fb
        bne frame
        lda xlo,x
        sta $d000
        lda ypos,x
        sta $d001
        lda xhi,x
        sta $d010
        lda mark,x
        sta $d002
        lda #MARKY
        sta $d003
wait    lda $d012
        cmp #$fb
        beq wait
        inx
        txa
        and #$7f
        tax
        jmp frame
!src "carddata.inc"
