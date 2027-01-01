#include <apple2.h>
#include <peekpoke.h>
#include <string.h>
#include "propfont.h"
#include "screen.h"

#define HIRES           ((void *)0x2000)
#define ALL_PIXELS      0x7F
#define FRAME_LOOPS     628

/* At the right end of the key bar */
#define BUSY_TOP        (KEYS_TOP + 2)
#define BUSY_LINES      9
#define BUSY_BYTE       (LINE_BYTES - 1)

#define INVERTED        1
#define FRAMED          2

/* in lines.s */
void hires_on(void);
void hires_off(void);
void restart_machine(void);
void __fastcall__ invert(unsigned char top, unsigned char lines, unsigned char column,
                         unsigned char bytes);

static const unsigned char looks[STYLES] = {
    INVERTED,                   /* HEADER */
    INVERTED,                   /* QA_HEADER */
    0,                          /* HEADING */
    0, 0, 0, 0,                 /* ROW, ROW2, LIVE, FULL: the seats tell */
    INVERTED,                   /* PICKED */
    FRAMED,                     /* MARKED */
    0,                          /* ABOUT */
    INVERTED,                   /* INPUT */
    0                           /* KEYS */
};

unsigned char paper;
static unsigned char now[2][ZONES];     /* the looks on the screen */

static unsigned char zone_top(unsigned char zone) {
    if (zone == HEADER_ZONE)
        return 0;
    if (zone == HEADING_ZONE)
        return HEADING_TOP;
    if (zone >= ABOUT_ZONE)
        return ABOUT_TOP + (zone - ABOUT_ZONE) * ROW_HEIGHT;
    return LIST_TOP + (zone - LIST_ZONE) * ROW_HEIGHT;
}

static void change(unsigned char zone, unsigned char side, unsigned char look) {
    unsigned char top = zone_top(zone);
    unsigned char lines = zone == HEADER_ZONE ? BAR_HEIGHT : ROW_HEIGHT;
    unsigned char column = side == LEFT ? 0 : SPLIT_BYTE;
    unsigned char bytes = side == LEFT ? SPLIT_BYTE : LINE_BYTES - SPLIT_BYTE;
    unsigned char difference = now[side][zone] ^ look;

    if (!difference)
        return;
    now[side][zone] = look;
    if (zone >= LIST_ZONE && zone < ABOUT_ZONE)
        --bytes;                /* the scroll bar and the line between the lists stay */
    if (difference & INVERTED)
        invert(top, lines, column, bytes);
    if (difference & FRAMED) {
        invert(top, 1, column, bytes);
        invert(top + lines - 1, 1, column, bytes);
    }
}

void restyle(unsigned char zone, unsigned char left, unsigned char right) {
    change(zone, LEFT, looks[left]);
    change(zone, RIGHT, looks[right]);
}

void draw_in(unsigned char zone, unsigned char side) {
    /* What is drawn would go over a part of a frame */
    change(zone, side, now[side][zone] & ~FRAMED);
    paper = now[side][zone] & INVERTED ? ALL_PIXELS : 0;
    pf_set_mode(paper ? PF_INVERT : PF_COPY);
}

void styles_scrolled(unsigned char side, signed char by) {
    unsigned char *rows = now[side] + LIST_ZONE;

    if (by > 0)
        memmove(rows, rows + 1, ROWS - 1);
    else
        memmove(rows + 1, rows, ROWS - 1);
}

void busy(unsigned char on) {
    static const unsigned char hourglass[BUSY_LINES] = {
        0x7F, 0x22, 0x3E, 0x1C, 0x08, 0x14, 0x2A, 0x3E, 0x7F
    };
    unsigned char line;

    for (line = 0; line != BUSY_LINES; ++line)
        pf_line(BUSY_TOP + line)[BUSY_BYTE] = on ? hourglass[line] : 0;
}

void wait_frame(void) {
    static unsigned i;

    for (i = 0; i != FRAME_LOOPS; ++i)
        ;
}

void screen_on(void) {
    unsigned char line;

    memset(HIRES, 0, 0x2000);
    pf_init(HIRES);
    memset(pf_line(LIST_TOP - 1), ALL_PIXELS, LINE_BYTES);
    memset(pf_line(ABOUT_TOP - RULE_HEIGHT), ALL_PIXELS, LINE_BYTES);
    for (line = HEADING_TOP; line != LIST_TOP + ROWS * ROW_HEIGHT; ++line)
        pf_line(line)[SPLIT_BYTE - 1] |= NO_BAR_LEFT;
    hires_on();
}

void restart(void) {
    unsigned char frames;

    hires_off();
    /* The older machines start from the FujiNet's Disk II, which needs a moment for a new disk */
    for (frames = 30; frames; --frames)
        wait_frame();
    restart_machine();
}
