/* The Apple II: see ../bitmap/screen.h */
#ifndef PLATFORM_H
#define PLATFORM_H

#define LOBBY_PLATFORM  "apple2"

#define WIDTH           280
#define LINE_BYTES      40

#define SPLIT           112
#define SPLIT_BYTE      16
/* The last pixel of the left list is the line between the two */
#define BAR_LEFT        0x5C
#define BAR_RIGHT       0x1C
#define NO_BAR_LEFT     0x40
#define NO_BAR_RIGHT    0

/* Hi-res has no colors to use, so styles are in the pixels: what stands out is inverted, and
   drawing has to know that. */
extern unsigned char paper;
#define PAPER           paper
void draw_in(unsigned char zone, unsigned char side);
void styles_scrolled(unsigned char side, signed char by);

#define SELECT_KEY      "Return"
#define BACK_KEY        "Esc"
#define RULE_HEIGHT     1
#define KEYS_HEIGHT     12
#define KEY_GAP         5

void busy(unsigned char on);

/* About as long as a frame. The II and II Plus can't tell when one begins. */
void wait_frame(void);
#define waitvsync       wait_frame

/* Tables to keep: there is room */
#define POOL            128

#endif
