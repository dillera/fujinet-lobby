/* The CoCo 1 and 2: see ../bitmap/screen.h */
#ifndef PLATFORM_H
#define PLATFORM_H

#define LOBBY_PLATFORM  "coco"

/* The FujiNet has this many disks here. Asking for more would wait for them forever. */
#define DEVICE_SLOTS    4

#define WIDTH           256
#define LINE_BYTES      32

#define SPLIT           104
#define SPLIT_BYTE      13
/* The last pixel of the left list is the line between the two */
#define BAR_LEFT        0x1D
#define BAR_RIGHT       0x1C
#define NO_BAR_LEFT     0x01
#define NO_BAR_RIGHT    0

/* PMODE 4 has two colors, so styles are in the pixels: see ../bitmap/mono/styles.c */
#define ALL_PIXELS      0xFF
extern unsigned char paper;
#define PAPER           paper
void draw_in(unsigned char zone, unsigned char side);
void styles_scrolled(unsigned char side, signed char by);
#define bar_changed(side)
void draw_rules(void);
void invert(unsigned char top, unsigned char lines, unsigned char column, unsigned char bytes);

/* There is less room than elsewhere */
#define TITLE           "FUJINET LOBBY"
#define TOTALS_X        88

#define SELECT_KEY      "ENTER"
#define BACK_KEY        "BREAK"
#define RULE_HEIGHT     1
#define KEYS_HEIGHT     12
#define KEY_GAP         3
#define MARGIN          4

#define HOURGLASS

void wait_frame(void);
#define waitvsync       wait_frame

void next_colors(void);
#define next_colors     next_colors
void set_mono(unsigned char on);

/* With 32K there is no room for more games and tables to keep. Some of the rest is in BASIC's text
   screen, which doesn't show. */
#define MAX_GAMES       48
#define POOL            36
#define SPARE_MEMORY    0x0400

#endif
