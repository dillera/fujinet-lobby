#include <peekpoke.h>
#include <string.h>
#include "propfont.h"
#include "screen.h"

/* The VIC-II sees $8000-$BFFF, and BASIC is off */
#define COLORS          ((unsigned char *)0x8C00)
#define BITMAP          ((unsigned char *)0xA000)
#define BITMAP_SIZE     8000
#define CELL            8
#define CELLS           1000

#define VIC_CONTROL     0xD011
#define BITMAP_ON       0x3B
#define ALL_OFF         0x0B
#define VIC_CONTROL2    0xD016
#define ONE_COLOR       0x08
#define VIC_MEMORY      0xD018
#define COLORS_BITMAP   0x38            /* $0C00 and $2000 from where it starts to see */
#define VIC_BORDER      0xD020
#define CIA_BANK        0xDD00
#define BANK_BITS       0x03
#define BANK_8000       0x01

/* Ink * 16 + paper. The C64's own, and for mono white on black. */
#define LIGHT_BLUE      0x0E
#define BLUES           0xE6
#define BLACK           0x00
#define MONO            0x10

#define LOWERCASE_ROM   ((void *)0xD800)
#define ROWS_OF_ROM     8
#define ROM_FIRST       0xA4            /* of the font that propfont makes, which has PETSCII's order */
#define ROM_COUNT       187
#define FIRST           ' '
#define COUNT           95

/* in start.s */
void catch_nmi(void);
void __fastcall__ start_program(const char *name);

unsigned char font[4 + COUNT * (ROWS_OF_ROM + 1)];

/* What comes after Z, and after z, as cc65 and propfont have it */
static const unsigned char others[] = { 0x5B, 0xBF, 0x5D, 0x5E, 0xA4, 0xAD };
static const unsigned char more[] = { 0xB3, 0xDD, 0xAB, 0xB1 };

static unsigned char petscii(unsigned char ascii) {
    if (ascii < 'A')
        return ascii;
    if (ascii <= 'Z')
        return ascii + 0x80;
    if (ascii < 'a')
        return others[ascii - 'Z' - 1];
    if (ascii <= 'z')
        return ascii - 0x20;
    return more[ascii - 'z' - 1];
}

/* With a small n in front: FujiNet-PC, which emulators use, can lose capitals */
void (encode_url)(char *url) {
    *url |= 0x20;
    for (; *url; ++url)
        *url = petscii(*url);
}

/* The ROM's letters, in ASCII's order. The bitmap has room for propfont's font. */
static void make_font(void) {
    unsigned char *made = BITMAP, *to;
    const unsigned char *at;
    unsigned char i, row;

    pf_from_charset(made, LOWERCASE_ROM);
    font[0] = ROWS_OF_ROM;
    font[1] = FIRST;
    font[2] = COUNT;
    font[FONT_ASCENT] = made[FONT_ASCENT];
    for (i = 0; i != COUNT; ++i) {
        to = font + 4 + i;
        at = made + 4 + (unsigned char)(petscii(FIRST + i) - ROM_FIRST);
        for (row = 0; row != ROWS_OF_ROM + 1; ++row) {  /* the widths, and then the rows */
            *to = *at;
            to += COUNT;
            at += ROM_COUNT;
        }
    }
}

void set_mono(unsigned char on) {
    memset(COLORS, on ? MONO : BLUES, CELLS);
    POKE(VIC_BORDER, on ? BLACK : LIGHT_BLUE);
}

void screen_on(void) {
    POKE(VIC_CONTROL, ALL_OFF);
    catch_nmi();
    pf_init(BITMAP);
    make_font();
    memset(BITMAP, 0, BITMAP_SIZE);
    set_mono(0);
    draw_rules();
    POKE(CIA_BANK, (PEEK(CIA_BANK) & ~BANK_BITS) | BANK_8000);
    POKE(VIC_MEMORY, COLORS_BITMAP);
    POKE(VIC_CONTROL2, ONE_COLOR);
    POKE(VIC_CONTROL, BITMAP_ON);
}

void fill_lines(unsigned char column, unsigned char top, unsigned char bytes, unsigned char lines,
                unsigned char value) {
    unsigned char *to;
    unsigned char i;

    while (lines) {
        to = pf_line(top) + column * COLUMN_STEP;
        if (top % CELL == 0 && lines >= CELL) {
            memset(to, value, bytes * CELL);
            top += CELL;
            lines -= CELL;
        } else {
            for (i = bytes; i; --i) {
                *to = value;
                to += COLUMN_STEP;
            }
            ++top;
            --lines;
        }
    }
}

void invert(unsigned char top, unsigned char lines, unsigned char column, unsigned char bytes) {
    unsigned char *at;
    unsigned char i, last = (unsigned char)((bytes - 1) * COLUMN_STEP);

    /* A list or half of the screen has less than 256 bytes of a line of cells */
    for (; lines; --lines) {
        at = pf_line(top) + column * COLUMN_STEP;
        for (i = last; ; i -= COLUMN_STEP) {
            at[i] ^= ALL_PIXELS;
            if (!i)
                break;
        }
        ++top;
    }
}

/* The game's program is in the first drive, as its only file */
void restart(const char *program) {
    start_program(program ? "*" : "CONFIG.PRG");
}
