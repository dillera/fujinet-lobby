/* The Atari 8-bit: see ../bitmap/screen.h */
#ifndef PLATFORM_H
#define PLATFORM_H

#include <atari.h>

#define LOBBY_PLATFORM  "atari"

#define WIDTH           320
#define LINE_BYTES      40

/* Two players are as wide as the left list, and the other two and the missiles as the right:
   see irq.s */
#define SPLIT           128
#define SPLIT_BYTE      16
#define BAR_LEFT        0x18
#define BAR_RIGHT       0x18
#define NO_BAR_LEFT     0
#define NO_BAR_RIGHT    0

/* Styles are only colors here, so drawing doesn't depend on them */
#define PAPER           0
#define draw_in(zone, side) ((void)(zone))
#define styles_scrolled(side, by)
#define bar_changed(side)

#define SELECT_KEY      "RETURN"
#define BACK_KEY        "ESC"
#define RULE_HEIGHT     0
#define KEYS_HEIGHT     13
#define KEY_GAP         9

/* Tables to keep: there is room */
#define POOL            128

/* Greys in place of colors: see screen.c */
#define MONO
#define set_mono(on)

/* The spinner, in irq.s */
extern unsigned char spinning;
#define busy(on)        (spinning = (on))

#endif
