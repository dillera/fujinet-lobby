#include <coco.h>
#include "propfont.h"
#include "restart.h"
#include "screen.h"

/* BASIC's first four graphics pages */
#define SCREEN          0x0E00
#define SCREEN_SIZE     0x1800
#define TEXT_SCREEN     0x0400

/* The SAM has two addresses for each of its bits: writing to the first clears it, and to the
   second sets it */
#define SAM_MODE        ((unsigned char *)0xFFC0)
#define SAM_PAGE        ((unsigned char *)0xFFC6)
#define MODE_BITS       3
#define PAGE_BITS       7
#define MODE_6K         6
#define MODE_TEXT       0

/* The VDG's bits in the PIA: graphics with 256x192 in two colors, and which two */
#define VDG             (*(unsigned char *)0xFF22)
#define VDG_BITS        0xF8
#define PMODE_4         0xF0
#define WHITE           0x08

static unsigned char white;

static void set_bits(unsigned char *at, unsigned char bits, unsigned char value) {
    for (; bits; --bits) {
        at[value & 1] = 0;
        value >>= 1;
        at += 2;
    }
}

static void show(unsigned char mode, unsigned address, unsigned char vdg) {
    set_bits(SAM_MODE, MODE_BITS, mode);
    set_bits(SAM_PAGE, PAGE_BITS, (unsigned char)(address / 512));
    VDG = (unsigned char)((VDG & ~VDG_BITS) | vdg);
}

void wait_frame(void) {
    asm {
        lda     $FF02           clears the flag
@wait   lda     $FF03
        bpl     @wait
    }
}

void screen_on(void) {
    take_over();
    memset((void *)SCREEN, 0, SCREEN_SIZE);
    pf_init((void *)SCREEN);
    draw_rules();
    show(MODE_6K, SCREEN, PMODE_4);
}

/* Green on black, or white */
void next_colors(void) {
    white ^= WHITE;
    show(MODE_6K, SCREEN, PMODE_4 | white);
}

void set_mono(unsigned char on) {
    white = on ? 0 : WHITE;
    next_colors();
}

void leave_screen(void) {
    show(MODE_TEXT, TEXT_SCREEN, 0);
}

void invert(unsigned char top, unsigned char lines, unsigned char column, unsigned char bytes) {
    unsigned char *at = pf_line(top) + column;
    unsigned char rest = LINE_BYTES - bytes;

    asm {
        ldx     :at
@line   ldb     :bytes
@byte   com     ,x+
        decb
        bne     @byte
        ldb     :rest
        abx
        dec     :lines
        bne     @line
    }
}
