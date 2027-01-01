/* The screen: a bar on top, two lists next to each other under their headings, two lines about
   what is selected, and a bar with the keys. It is made of zones, as high as a line of text and
   as wide as the screen, and the two halves of a zone each have a style. */
#ifndef SCREEN_H
#define SCREEN_H

/* Each machine's own platform.h has:
     LOBBY_PLATFORM         what the lobby server calls it
     WIDTH, LINE_BYTES      of the screen, in pixels and bytes
     COLUMN_STEP            how far apart a line's bytes are, if it isn't 1. Then it has its own
                            fill_lines() too.
     SPLIT, SPLIT_BYTE      where the right list begins, in pixels and bytes
     BAR_LEFT, BAR_RIGHT    the scroll bars' pixels, in the last byte of each list
     NO_BAR_LEFT and _RIGHT what is there without one
     PAPER                  a byte of the background, where draw_in() said
     draw_in(zone, side)    drawing is going to be there. Both halves of a zone that has one style
                            over its whole width count as the left.
     styles_scrolled(side, by)  the rows moved on the screen, as in scroll_rows()
     bar_changed(side)      a scroll bar was drawn
     busy(on)               shows that it is waiting for the network. Or HOURGLASS, for the one in
                            draw.c, which is in the key bar and doesn't move.
     waitvsync()            waits for the next frame, or for about as long
     SELECT_KEY, BACK_KEY   what those keys are called
     RULE_HEIGHT            of a line between the lists and what is below them
     KEYS_HEIGHT            of the key bar, at least 11
     KEY_GAP                pixels between its keys
     MARGIN                 at the sides of each list, if it isn't 6
     TITLE, TOTALS_X        in the header, and where the numbers of games and players go
     next_colors()          for the key that changes the colors, if there is one
     set_mono(on)           what the mode for composite monitors takes besides the bold font: black
                            and white
     POOL                   how many tables lobby.c keeps
     MAX_GAMES              how many games, if there is no room for 64
     SPARE_MEMORY           384 bytes that nobody uses while the lobby runs, if it needs them
     encode_url(url)        if the FujiNet doesn't want it in ASCII
     DEVICE_SLOTS           how many disks the FujiNet has, if it isn't 8 */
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

/* The machine's own letters, in each machine's native.s or native.asm, or made from its ROM */
extern unsigned char font[];
/* in cc65/font.s and cmoc/font.asm */
extern const unsigned char font_bold[], font_seats[];
#define FONT_ASCENT     3       /* where a font has its rows above the baseline */

#ifndef MARGIN
#define MARGIN          6
#endif
#ifndef COLUMN_STEP
#define COLUMN_STEP     1
#endif
#ifndef TITLE
#define TITLE           "FUJINET GAME LOBBY"
#define TOTALS_X        (SPLIT + MARGIN)
#endif
#ifdef HOURGLASS
void draw_hourglass(unsigned char on);
#ifndef busy
#define busy(on)        draw_hourglass(on)
#endif
#endif
enum { LEFT, RIGHT };           /* the lists */

/* In each machine's screen.c */
void screen_on(void);
void restyle(unsigned char zone, unsigned char left, unsigned char right);
/* Start the program that is mounted, or CONFIG if it is 0. Doesn't return. */
void restart(const char *program);

/* In draw.c */
extern unsigned char mono;
void use_font(void);            /* the one for mono, or not */
/* Text that is wider than its room ends in an ellipsis. */
void clear_lines(unsigned char column, unsigned char top, unsigned char bytes,
                 unsigned char lines);
void fill_lines(unsigned char column, unsigned char top, unsigned char bytes, unsigned char lines,
                unsigned char value);
void text(int x, unsigned char y, const char *string, unsigned room);
void text_right(int end, unsigned char y, const char *string);
/* A key on a keycap, and what it does. They go from left to right, and those
   that don't fit are left out; key(0, 0) starts again. */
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
