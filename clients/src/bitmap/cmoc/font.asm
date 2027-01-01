* Helvetica Bold, for mono mode, which the makefile converts to propfont's format for the CoCo first.
* And the seats at a table: a free one is character 0 and a taken one character 1

_font_bold      EXPORT
_font_seats     EXPORT

        SECTION rodata
* lwasm looks for it from this file's folder
_font_bold
        INCLUDEBIN "../../../_cache/coco-fonts/Helvetica-Bold-10.pf"

_font_seats
        FCB     7,48,2,7                rows, first character, characters, rows above the baseline
        FCB     7,7                     widths
        FCB     $00,$FC,$CC,$CC,$CC,$FC,$00
        FCB     $00,$FC,$FC,$FC,$FC,$FC,$00
        ENDSECTION
