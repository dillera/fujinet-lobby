/* The screen: a bar on top, two lists next to each other under their headings, two lines about
   what is selected, and a bar with the keys. It is made of zones, as high as a line of text and
   as wide as the screen, and the two halves of a zone each have a style. */
#ifndef SCREEN_H
#define SCREEN_H

/* Each machine's own platform.h has:
     LOBBY_PLATFORM         what the lobby server calls it
     WIDTH, LINE_BYTES      of the screen, in pixels and bytes
     SPLIT, SPLIT_BYTE      where the right list begins, in pixels and bytes
     BAR_LEFT, BAR_RIGHT    the scroll bars' pixels, in the last byte of each list
     NO_BAR_LEFT and _RIGHT what is there without one
     PAPER                  a byte of the background, where draw_in() said
     draw_in(zone, side)    drawing is going to be there. Both halves of a zone that has one style
                            over its whole width count as the left.
     styles_scrolled(side, by)  the rows moved on the screen, as in scroll_rows()
     busy(on)               shows that it is waiting for the network
     waitvsync()            waits for the next frame, or for about as long
     SELECT_KEY, BACK_KEY   what those keys are called
     RULE_HEIGHT            of a line between the lists and what is below them
     KEYS_HEIGHT            of the key bar, at least 11
     KEY_GAP                pixels between its keys
     POOL                   how many tables lobby.c keeps */
#include "platform.h"

#define ROWS            12      /* of a list */
#define ROW_HEIGHT      11      /* Helvetica has 10 rows, and the first line stays empty */
#define BAR_HEIGHT      13

#define HEADING_TOP     BAR_HEIGHT
#define HEADING_HEIGHT  12
#define LIST_TOP        (HEADING_TOP + HEADING_HEIGHT)
#define ABOUT_TOP       (LIST_TOP + ROWS * ROW_HEIGHT + RULE_HEIGHT)
#define KEYS_TOP        (ABOUT_TOP + 2 * ROW_HEIGHT)

enum {
    HEADER_ZONE, HEADING_ZONE, LIST_ZONE,
    ABOUT_ZONE = LIST_ZONE + ROWS,
    KEYS_ZONE = ABOUT_ZONE + 2,
    ZONES
};

enum {
    STYLE_HEADER, STYLE_QA_HEADER, STYLE_HEADING,
    STYLE_ROW, STYLE_ROW2,      /* every other row has the second */
    STYLE_LIVE,                 /* somebody is playing */
    STYLE_FULL,
    STYLE_PICKED,               /* selected, in the list that the keys work on */
    STYLE_MARKED,               /* selected, in the other list */
    STYLE_ABOUT, STYLE_INPUT, STYLE_KEYS,
    STYLES
};

/* in cc65/font.s */
extern const unsigned char font[], font_seats[];

#define MARGIN          6
enum { LEFT, RIGHT };           /* the lists */

/* In each machine's screen.c */
void screen_on(void);
void restyle(unsigned char zone, unsigned char left, unsigned char right);
void restart(void);             /* start what is mounted. Doesn't return. */

/* In draw.c. Text that is wider than its room ends in an ellipsis. */
void clear_lines(unsigned char column, unsigned char top, unsigned char bytes,
                 unsigned char lines);
void text(int x, unsigned char y, const char *string, unsigned room);
void text_right(int end, unsigned char y, const char *string);
/* A key on a keycap, and what it does. They go from left to right; keys(0, 0) starts again. */
void key(const char *name, const char *does);
/* A row of a list, by its place on the screen */
void row(unsigned char side, unsigned char number, const char *name, const char *count);
/* and the seats at its table, if there is room */
void seats(unsigned char number, unsigned char taken, unsigned char all);
void clear_rows(unsigned char side, unsigned char from);
/* Move the rows one up (1) or down (-1), for a new last or first one */
void scroll_rows(unsigned char side, signed char by);
void scroll_bar(unsigned char side, unsigned char top, unsigned char count);
void heading(unsigned char side, const char *name, const char *count);
void about(unsigned char line, const char *label, const char *string);

#endif
