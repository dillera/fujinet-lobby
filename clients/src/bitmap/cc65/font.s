; Helvetica Bold, for mono mode: its strokes are two pixels wide, which have little color on a
; composite monitor. And the seats at a table: a free one is character 0 and a taken one character 1.

        .export _font_bold, _font_seats

        .rodata
_font_bold:
        .incbin "Helvetica-Bold-10.pf"

_font_seats:
        .byte 7, '0', 2, 7      ; rows, first character, characters, rows above the baseline
        .byte 7, 7              ; widths
; The Apple II has 7 pixels in a byte, and the leftmost in bit 0
.ifdef __APPLE2__
EDGE    = %0111111
SIDES   = %0110011
.else
EDGE    = %11111100
SIDES   = %11001100
.endif
        .byte 0,     0
        .byte EDGE,  EDGE
        .byte SIDES, EDGE
        .byte SIDES, EDGE
        .byte SIDES, EDGE
        .byte EDGE,  EDGE
        .byte 0,     0
