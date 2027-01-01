#include "propfont.h"
#include "screen.h"

/* Copies a part of some lines of the screen up or down. They can overlap. lines is not 0. */
void copy_lines(unsigned char to, unsigned char from, unsigned char lines, unsigned char column,
                unsigned char bytes) {
    unsigned char *target, *source;
    int step = LINE_BYTES;

    if (to > from) {            /* from the last line back */
        to += lines - 1;
        from += lines - 1;
        step = -step;
    }
    target = pf_line(to) + column;
    source = pf_line(from) + column;
    step -= bytes;
    asm {
        pshs    y
        ldx     :source
        ldy     :target
@line   ldb     :bytes
@byte   lda     ,x+
        sta     ,y+
        decb
        bne     @byte
        ldd     :step
        leax    d,x
        leay    d,y
        dec     :lines
        bne     @line
        puls    y
    }
}
