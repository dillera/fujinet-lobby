* The letters of the later CoCo 2's video chip, the MC6847T1, which no program can read from it.
* The older ones have the same capitals, and no lowercase.

_font           EXPORT

        SECTION rodata
* lwasm looks for it from this file's folder
_font   INCLUDEBIN "../../_cache/coco-fonts/coco2.pf"
        ENDSECTION
