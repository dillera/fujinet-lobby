* The one font, which the makefile converts to propfont's format for the CoCo first, and the
* seats at a table: a free one is character 0 and a taken one character 1

_font           EXPORT
_font_seats     EXPORT

        SECTION rodata
* lwasm looks for it from this file's folder
_font   INCLUDEBIN "../../../_cache/coco-fonts/helvR10.pf"

_font_seats
        FCB     7,48,2,7                rows, first character, characters, rows above the baseline
        FCB     6,6                     widths
        FCB     $00,$F8,$88,$88,$88,$F8,$00
        FCB     $00,$F8,$F8,$F8,$F8,$F8,$00
        ENDSECTION
