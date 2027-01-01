; The one font, and the seats at a table: a free one is character 0 and a taken one character 1

        .export _font, _font_seats

        .rodata
_font:  .incbin "helvR10.pf"

_font_seats:
        .byte 7, '0', 2, 7      ; rows, first character, characters, rows above the baseline
        .byte 7, 7              ; widths
; The Apple II has 7 pixels in a byte, and the leftmost in bit 0
.ifdef __APPLE2__
EDGE    = %0011111
SIDES   = %0010001
.else
EDGE    = %11111000
SIDES   = %10001000
.endif
        .byte 0,     0
        .byte EDGE,  EDGE
        .byte SIDES, EDGE
        .byte SIDES, EDGE
        .byte SIDES, EDGE
        .byte EDGE,  EDGE
        .byte 0,     0
