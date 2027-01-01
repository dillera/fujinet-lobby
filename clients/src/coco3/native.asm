* The letters of the CoCo 3's BASIC, from its ROM at $F09D, in propfont's format

_font           EXPORT

        SECTION rodata
* lwasm looks for it from this file's folder
_font   INCLUDEBIN "../../_cache/coco-fonts/coco3.pf"
        ENDSECTION
