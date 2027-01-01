#include <coco.h>
#include "propfont.h"
#include "colors.h"
#include "restart.h"
#include "screen.h"

/* The GIME's registers */
#define REGISTER(at)    (*(unsigned char *)(at))
#define INIT0           REGISTER(0xFF90)
#define VIDEO_MODE      REGISTER(0xFF98)
#define VIDEO_SIZE      REGISTER(0xFF99)
#define BORDER          REGISTER(0xFF9A)
#define VERTICAL_SCROLL REGISTER(0xFF9C)
#define VIDEO_START     (*(unsigned *)0xFF9D)       /* in RAM, divided by 8 */
#define HORIZONTAL      REGISTER(0xFF9F)
#define BANK_8000       REGISTER(0xFFA4)
#define BANK_A000       REGISTER(0xFFA5)
#define BANK_E000       REGISTER(0xFFA7)
#define PALETTE         ((unsigned char *)0xFFB0)
#define PALETTE_BITS    0x3F

#define GIME_MODES      0x4C    /* not a CoCo 2's screen; banks on; $FE00 stays as it is */
#define COCO_2_MODES    0xCC
#define GRAPHICS        0x80
#define NO_COLOR        0x10    /* in the composite signal */
#define SIZE_320X192X16 0x1E

/* The screen is like BASIC's HSCREEN 2: 320x192 in 16 colors, with lines of 160 bytes. (The mode
   with two colors has lines of 40, which the GIME of 1986 can't show. See section 8 of
   https://github.com/Frozenbeefpie/gime-measurements.) propfont draws in two colors and lines of
   40 bytes in the shadow, and show_changes copies what is new from there.

   Both are in banks of 8K that only BASIC's graphics use. They take the place of BASIC's ROMs, or
   rather of their copies in RAM: the shadow as long as the lobby runs, and the screen for as long
   as it is written. Nobody needs those while interrupts are off, and HDB-DOS, which talks to the
   FujiNet, is at $C000 and stays. The last 512 bytes of the bank at $E000 can't be used: the
   shadow just fits. */
#define SHADOW_BANK     0x30
#define SHADOW          ((unsigned char *)0xE000)
#define SCREEN_BANK     0x32    /* and the next three */
#define SCREEN          ((unsigned char *)0x8000)
#define BANK_SIZE       0x2000
#define SCREEN_LINE     160
#define START_OF(bank)  ((bank) * (unsigned)0x400)

/* The banks that BASIC has there */
#define EXTENDED_BASIC  0x3C
#define COLOR_BASIC     0x3D
#define SUPER_BASIC     0x3F

#define COLORS          16

/* The colors of each side, and of its text */
static const struct {
    unsigned char paper[2], ink[2];
} styles[STYLES] = {
    { { HEADER, HEADER },       { WHITE, WHITE } },
    { { QA_HEADER, QA_HEADER }, { WHITE, WHITE } },
    { { HEADING, HEADING },     { PALE, PALE } },
    { { LEFT_ROW, RIGHT_ROW },  { WHITE, WHITE } },
    { { LEFT_ROW_2, RIGHT_ROW_2 }, { WHITE, WHITE } },
    { { LIVE, LIVE },           { WHITE, WHITE } },
    { { FULL, FULL },           { WHITE, WHITE } },
    { { PICKED, PICKED },       { BLACK, BLACK } },
    { { MARKED, MARKED },       { BLACK, BLACK } },
    { { ABOUT, ABOUT },         { PALE, PALE } },
    { { PICKED, PICKED },       { BLACK, BLACK } },     /* INPUT */
    { { BLACK, BLACK },         { GREY, GREY } }        /* KEYS */
};

static unsigned tables[STYLES][2][16];  /* what spread makes of four pixels */

static unsigned char style_of[2][ZONES];
static unsigned char is_new[2][ZONES];

static unsigned char kind;              /* of monitor, for the colors */
static unsigned char old_palette[COLORS];
static unsigned char was_fast;

/* In spread.asm */
void spread(const unsigned char *from, unsigned char *to, const unsigned *table,
            unsigned char bytes, unsigned char lines);

static void next_frame(void) {
    asm {
        lda     $FF02           clears the flag
@wait   lda     $FF03
        bpl     @wait
    }
}

/* Count in the time of a frame: 1148 is 0.89 MHz and 2297 is 1.79 MHz, or a fifth more at 50 Hz */
static void find_speed(void) {
    unsigned count;

    next_frame();
    asm {
        ldx     #0
        lda     $FF02
@count  leax    1,x
        lda     $FF03
        bpl     @count
        stx     :count
    }
    was_fast = count > 1800;
}

static void make_tables(void) {
    unsigned *table = (unsigned *)tables;
    unsigned char style, side, i, bit, ink, paper;
    unsigned pixels;

    for (style = 0; style != STYLES; ++style) {
        for (side = LEFT; side <= RIGHT; ++side) {
            ink = styles[style].ink[side];
            paper = styles[style].paper[side];
            for (i = 0; i != 16; ++i) {
                pixels = 0;
                for (bit = 8; bit; bit >>= 1)
                    pixels = (pixels << 4) | (i & bit ? ink : paper);
                *table++ = pixels;
            }
        }
    }
}

static void show_zone(unsigned char zone, unsigned char side) {
    unsigned char top, lines = ROW_HEIGHT, column = side == LEFT ? 0 : SPLIT_BYTE, bank;
    unsigned at;

    if (zone == HEADER_ZONE) {
        top = 0;
        lines = BAR_HEIGHT;
    } else if (zone == HEADING_ZONE) {
        top = HEADING_TOP;
        lines = HEADING_HEIGHT;
    } else {
        top = LIST_TOP + (zone - LIST_ZONE) * ROW_HEIGHT;
        if (zone == KEYS_ZONE)
            lines = KEYS_HEIGHT;
    }
    at = top * (unsigned)SCREEN_LINE;
    bank = (unsigned char)(SCREEN_BANK + at / BANK_SIZE);
    BANK_8000 = bank;
    BANK_A000 = bank + 1;
    spread(SHADOW + top * (unsigned)LINE_BYTES + column,
           SCREEN + at % BANK_SIZE + column * 4,
           tables[style_of[side][zone]][side],
           side == LEFT ? SPLIT_BYTE : LINE_BYTES - SPLIT_BYTE, lines);
}

/* At 1.79 MHz. HDB-DOS may count on the speed that it had. */
static void show_changes(void) {
    unsigned char zone, side;

    asm { sta $FFD9 }
    for (zone = 0; zone != ZONES; ++zone) {
        for (side = LEFT; side <= RIGHT; ++side) {
            if (is_new[side][zone]) {
                is_new[side][zone] = 0;
                show_zone(zone, side);
            }
        }
    }
    BANK_8000 = EXTENDED_BASIC;
    BANK_A000 = COLOR_BASIC;
    if (!was_fast)
        asm { sta $FFD8 }
}

static void change(unsigned char zone, unsigned char side, unsigned char style) {
    if (style_of[side][zone] != style) {
        style_of[side][zone] = style;
        is_new[side][zone] = 1;
    }
}

void restyle(unsigned char zone, unsigned char left, unsigned char right) {
    change(zone, LEFT, left);
    change(zone, RIGHT, right);
}

void draw_in(unsigned char zone, unsigned char side) {
    is_new[side][zone] = 1;
    if (zone == HEADER_ZONE || zone >= ABOUT_ZONE)
        is_new[RIGHT][zone] = 1;
}

void bar_changed(unsigned char side) {
    memset(is_new[side] + LIST_ZONE, 1, ROWS);
}

void wait_frame(void) {
    show_changes();
    next_frame();
}

void busy(unsigned char on) {
    draw_hourglass(on);
    show_changes();
}

static void set_palette(const unsigned char *colors) {
    unsigned char i;

    for (i = 0; i != COLORS; ++i)
        PALETTE[i] = colors[i];
}

static void show_colors(void) {
    if (mono)
        set_palette(greys[kind]);
    else
        set_palette(palettes[kind]);
}

/* For an RGB monitor, or for a TV */
void next_colors(void) {
    kind ^= 1;
    show_colors();
}

void set_mono(unsigned char on) {
    VIDEO_MODE = on ? GRAPHICS | NO_COLOR : GRAPHICS;
    show_colors();
}

void screen_on(void) {
    unsigned char i;

    take_over();
    find_speed();
    for (i = 0; i != COLORS; ++i)
        old_palette[i] = PALETTE[i] & PALETTE_BITS;
    BANK_E000 = SHADOW_BANK;
    memset(SHADOW, 0, PF_SCREEN_HEIGHT * LINE_BYTES);
    pf_init(SHADOW);
    make_tables();
    memset(is_new, 1, sizeof is_new);
    show_changes();

    next_frame();
    INIT0 = GIME_MODES;
    VIDEO_MODE = GRAPHICS;
    VIDEO_SIZE = SIZE_320X192X16;
    BORDER = 0;
    VERTICAL_SCROLL = 0;
    HORIZONTAL = 0;
    VIDEO_START = START_OF(SCREEN_BANK);
    show_colors();
}

void leave_screen(void) {
    BANK_E000 = SUPER_BASIC;
    INIT0 = COCO_2_MODES;
    set_palette(old_palette);
    width(32);
}
