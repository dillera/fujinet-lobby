; The font, and one for mono with strokes that have no color on a composite monitor: see
; ../tools/mono.py. And the seats at a table, free and taken: 0 and 1, and 2 and 3 for mono.

        .export _font, _font_mono, _font_seats

        .rodata
_font:  .incbin "helvR10.pf"
_font_mono:
        .incbin "helvR10mono.pf"

_font_seats:
        .byte 7, '0', 4, 7      ; rows, first character, characters, rows above the baseline
        .byte 7, 7, 7, 7        ; widths
; The Apple II has 7 pixels in a byte, and the leftmost in bit 0
.ifdef __APPLE2__
EDGE    = %0011111
SIDES   = %0010001
WIDE    = %0111111
THICK   = %0110011
.else
EDGE    = %11111000
SIDES   = %10001000
WIDE    = %11111100
THICK   = %11001100
.endif
        .byte 0,     0,    0,     0
        .byte EDGE,  EDGE, WIDE,  WIDE
        .byte SIDES, EDGE, THICK, WIDE
        .byte SIDES, EDGE, THICK, WIDE
        .byte SIDES, EDGE, THICK, WIDE
        .byte EDGE,  EDGE, WIDE,  WIDE
        .byte 0,     0,    0,     0
