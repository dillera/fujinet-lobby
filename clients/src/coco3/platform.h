/* The CoCo 3: see ../bitmap/screen.h */
#ifndef PLATFORM_H
#define PLATFORM_H

#define LOBBY_PLATFORM  "coco"

/* The FujiNet has this many disks here. Asking for more would wait for them forever. */
#define DEVICE_SLOTS    4

#define WIDTH           320
#define LINE_BYTES      40

#define SPLIT           128
#define SPLIT_BYTE      16
#define BAR_LEFT        0x18
#define BAR_RIGHT       0x18
#define NO_BAR_LEFT     0
#define NO_BAR_RIGHT    0

/* propfont draws in a shadow of the screen, in two colors. Styles are colors, which the shadow gets
   on its way to the screen, so what these do is to remember which parts are new: see screen.c. */
#define PAPER           0
void draw_in(unsigned char zone, unsigned char side);
void bar_changed(unsigned char side);
#define styles_scrolled(side, by) bar_changed(side)

#define SELECT_KEY      "ENTER"
#define BACK_KEY        "BREAK"
#define RULE_HEIGHT     0
#define KEYS_HEIGHT     13
#define KEY_GAP         6

/* It is in the shadow too, so it also has to show */
#define HOURGLASS
void busy(unsigned char on);
#define busy            busy

/* This also shows what is new */
void wait_frame(void);
#define waitvsync       wait_frame

void next_colors(void);
#define next_colors     next_colors
void set_mono(unsigned char on);

/* Tables to keep: there is no room for more */
#define POOL            96

#endif
