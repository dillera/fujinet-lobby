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

#define SELECT_KEY      "RETURN"
#define BACK_KEY        "ESC"

/* The spinner, in irq.s */
extern unsigned char spinning;
#define busy(on)        (spinning = (on))

#endif
