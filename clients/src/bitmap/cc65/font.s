; The one font, and the seats at a table: a free one is character 0 and a taken one character 1

        .export _font, _font_seats

        .rodata
_font:  .incbin "helvR10.pf"

_font_seats:
        .byte 7, '0', 2, 7      ; rows, first character, characters, rows above the baseline
        .byte 7, 7              ; widths
        .byte %00000000, %00000000
        .byte %11111000, %11111000
        .byte %10001000, %11111000
        .byte %10001000, %11111000
        .byte %10001000, %11111000
        .byte %11111000, %11111000
        .byte %00000000, %00000000
