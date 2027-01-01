; unsigned char os_key(void): a key from the keyboard's handler, in ATASCII. It waits for one.
; cc65's cgetc does this too, but it also draws a cursor, which would be somewhere in the bitmap.

        .include "atari.inc"

        .export _os_key

KEYBOARD_GET    = KEYBDV+4      ; the address of its GET routine, less 1

_os_key:
        lda     #OPNIN
        sta     ICAX1Z
        jsr     get
        ldx     #0
        rts
get:    lda     KEYBOARD_GET+1
        pha
        lda     KEYBOARD_GET
        pha
        rts
