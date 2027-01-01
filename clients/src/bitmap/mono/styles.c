/* Styles for a screen without colors to spare: they are in the pixels. What stands out is
   inverted, or has a line above and below. Besides what is in screen.h, platform.h has:
     ALL_PIXELS             a byte with all of them set
     invert(top, lines, column, bytes)  swap text and background in a part of the screen */
#include <string.h>
#include "propfont.h"
#include "screen.h"

#define INVERTED        1
#define FRAMED          2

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

/* The lines between the parts of an empty screen */
void draw_rules(void) {
    unsigned char line;

    fill_lines(0, LIST_TOP - 1, LINE_BYTES, 1, ALL_PIXELS);
    fill_lines(0, ABOUT_TOP - RULE_HEIGHT, LINE_BYTES, 1, ALL_PIXELS);
    for (line = HEADING_TOP; line != LIST_TOP + ROWS * ROW_HEIGHT; ++line)
        pf_line(line)[(SPLIT_BYTE - 1) * COLUMN_STEP] |= NO_BAR_LEFT;
}
