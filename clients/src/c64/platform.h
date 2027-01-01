/* The Commodore 64: see ../bitmap/screen.h */
#ifndef PLATFORM_H
#define PLATFORM_H

#include <cbm.h>
/* What comes from the lobby is in ASCII, so the strings are too. Only the KERNAL and the names of what
   the FujiNet opens are in PETSCII. */
#include <ascii_charmap.h>

#define LOBBY_PLATFORM  "c64"

#define WIDTH           320
#define LINE_BYTES      40
#define COLUMN_STEP     8       /* the bytes of a cell of 8x8 pixels come first */

#define SPLIT           128
#define SPLIT_BYTE      16
/* The last two pixels of the left list are the line between the two */
#define BAR_LEFT        0x1B
#define BAR_RIGHT       0x18
#define NO_BAR_LEFT     0x03
#define NO_BAR_RIGHT    0

/* Rows are higher than cells, which have the colors, so styles are in the pixels: see
   ../bitmap/mono/styles.c */
#define ALL_PIXELS      0xFF
extern unsigned char paper;
#define PAPER           paper
void draw_in(unsigned char zone, unsigned char side);
void styles_scrolled(unsigned char side, signed char by);
#define bar_changed(side)
void draw_rules(void);
void invert(unsigned char top, unsigned char lines, unsigned char column, unsigned char bytes);

#define SELECT_KEY      "RETURN"
#define BACK_KEY        "STOP"
#define RULE_HEIGHT     1
#define KEYS_HEIGHT     12
#define KEY_GAP         6

#define HOURGLASS

void set_mono(unsigned char on);

/* To PETSCII, which the FujiNet turns into ASCII again */
void encode_url(char *url);
#define encode_url      encode_url

/* Tables to keep: there is room */
#define POOL            96

#endif
