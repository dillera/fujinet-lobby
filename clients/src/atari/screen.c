#include <atari.h>
#include <peekpoke.h>
#include <string.h>
#include "propfont.h"
#include "screen.h"

#define ROM_LETTERS     ((void *)0xE000)

#define SOUNDR          65
#define SAVMSC          88
#define SDMCTL          559
#define SDLSTL          560
#define GPRIOR          623

/* ANTIC instructions */
#define BLANK(lines)    (((lines) - 1) << 4)
#define MODE_F          0x0F
#define LMS             0x40
#define DLI             0x80
#define JVB             0x41

#define NORMAL_WIDTH    0x22    /* with DMA for the display list, and none for players */

#define QUAD            3
#define QUAD_MISSILES   0xFF
#define FIRST_COLUMN    48      /* where the screen begins, in color clocks */
#define PLAYER_WIDTH    32
#define MISSILE_WIDTH   8
#define IN_FRONT        0x11    /* players before the playfield, and a fifth of the missiles */

/* in irq.s */
extern unsigned char zone_left[], zone_right[], zone_ink[];
extern unsigned char *spinner_at;
void irq_on(void);
void irq_off(void);

unsigned char font[PF_CHARSET_SIZE];

static const unsigned char zone_lines[ZONES] = {
    BAR_HEIGHT, HEADING_HEIGHT,
    ROW_HEIGHT, ROW_HEIGHT, ROW_HEIGHT, ROW_HEIGHT, ROW_HEIGHT, ROW_HEIGHT,
    ROW_HEIGHT, ROW_HEIGHT, ROW_HEIGHT, ROW_HEIGHT, ROW_HEIGHT, ROW_HEIGHT,
    ROW_HEIGHT, ROW_HEIGHT,
    KEYS_HEIGHT
};

/* The background on each side. Text has the same hue, and a brightness of its own that both
   sides share. */
static const struct {
    unsigned char left, right, ink;
} styles[STYLES] = {
    { 0x94, 0x94, 0x0E },       /* HEADER */
    { 0x24, 0x24, 0x0E },       /* QA_HEADER */
    { 0x90, 0x90, 0x0A },       /* HEADING */
    { 0x92, 0x02, 0x0E },       /* ROW */
    { 0x90, 0x00, 0x0E },       /* ROW2 */
    { 0xB4, 0xB4, 0x0E },       /* LIVE */
    { 0x42, 0x42, 0x0E },       /* FULL */
    { 0x26, 0x26, 0x0E },       /* PICKED */
    { 0x06, 0x06, 0x0E },       /* MARKED */
    { 0x92, 0x92, 0x0C },       /* ABOUT */
    { 0x26, 0x26, 0x0E },       /* INPUT */
    { 0x00, 0x00, 0x0A }        /* KEYS */
};

/* The same for mono, where text is always white. A row's text can't be dark on one side only, so
   what is selected is grey. */
static const unsigned char greys[STYLES] = { 6, 6, 0, 0, 0, 2, 2, 8, 4, 2, 8, 0 };
#define WHITE           0x0E

static unsigned char *make_dlist(unsigned char *dl) {
    unsigned char zone, line, mode;
    unsigned char *start = dl;
    unsigned address = PEEKW(SAVMSC);

    *dl++ = BLANK(8);
    *dl++ = BLANK(8);
    *dl++ = BLANK(8) | DLI;
    for (zone = 0; zone != ZONES; ++zone) {
        for (line = zone_lines[zone]; line; --line) {
            mode = MODE_F;
            if (line == 1)
                mode |= DLI;
            /* ANTIC can't count past a 4K boundary, so it gets the address again there.
               GRAPHICS 8 puts the boundary at the start of a line. */
            if ((address & 0x0FFF) == 0 || dl == start + 3) {
                *dl++ = mode | LMS;
                *dl++ = (unsigned char)address;
                *dl++ = address >> 8;
            } else {
                *dl++ = mode;
            }
            address += LINE_BYTES;
        }
    }
    *dl++ = JVB;
    *dl++ = (unsigned char)(unsigned)start;
    *dl = (unsigned)start >> 8;
    return start;
}

/* Players as wide as the screen, which stay as they are: only their colors change. Without DMA
   the GTIA repeats what is in its registers on every line, so they take no memory. */
static void place_players(void) {
    unsigned char i;
    unsigned char *positions = (unsigned char *)&GTIA_WRITE.hposp0;
    unsigned char *sizes = (unsigned char *)&GTIA_WRITE.sizep0;
    unsigned char *shapes = (unsigned char *)&GTIA_WRITE.grafp0;

    for (i = 0; i != 4; ++i) {
        positions[i] = FIRST_COLUMN + i * PLAYER_WIDTH;
        positions[4 + i] = FIRST_COLUMN + 4 * PLAYER_WIDTH + i * MISSILE_WIDTH;
        sizes[i] = QUAD;
        shapes[i] = 0xFF;
    }
    GTIA_WRITE.sizem = QUAD_MISSILES;
    GTIA_WRITE.grafm = 0xFF;
    GTIA_WRITE.gractl = 0;
    POKE(GPRIOR, IN_FRONT);
}

void screen_on(void) {
    POKE(SOUNDR, 0);            /* no noise from SIO */
    _graphics(8 + 16);
    POKE(SDMCTL, 0);
    waitvsync();
    pf_init((void *)PEEKW(SAVMSC));
    pf_from_charset(font, ROM_LETTERS);
    spinner_at = pf_line(KEYS_TOP + 3) + LINE_BYTES - 2;
    spinning = 0;
    /* In place of the one that GRAPHICS 8 made. There are 282 bytes from it to the bitmap, and
       no 1K boundary, which a display list can't cross. */
    make_dlist((unsigned char *)PEEKW(SDLSTL));
    place_players();
    irq_on();
    waitvsync();
    POKE(SDMCTL, NORMAL_WIDTH);
}

void restyle(unsigned char zone, unsigned char left, unsigned char right) {
    unsigned char ink = styles[left].ink;

    if (mono) {
        zone_left[zone] = greys[left];
        zone_right[zone] = greys[right];
        zone_ink[zone] = WHITE;
        return;
    }
    zone_left[zone] = styles[left].left;
    zone_right[zone] = styles[right].right;
    if (styles[right].ink > ink)
        ink = styles[right].ink;
    zone_ink[zone] = ink;
}

void restart(const char *program) {
    (void)program;              /* it is in the first drive, as CONFIG would be */
    irq_off();
    asm("jmp $E477");           /* COLDSV */
}
