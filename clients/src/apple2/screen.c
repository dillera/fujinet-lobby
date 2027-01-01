#include <apple2.h>
#include <peekpoke.h>
#include <string.h>
#include "propfont.h"
#include "screen.h"

#define HIRES           ((void *)0x2000)
#define FRAME_LOOPS     628

#define MONO_COLOR      0xC021
#define IS_MONO         0x80

/* in lines.s */
void hires_on(void);
void hires_off(void);
void restart_machine(void);

/* A IIgs can leave the color out of its composite signal. The others can't, but there is a font for
   that. */
void set_mono(unsigned char on) {
    if (get_ostype() & APPLE_IIGS)
        POKE(MONO_COLOR, on ? PEEK(MONO_COLOR) | IS_MONO : PEEK(MONO_COLOR) & ~IS_MONO);
}

void wait_frame(void) {
    static unsigned i;

    for (i = 0; i != FRAME_LOOPS; ++i)
        ;
}

void screen_on(void) {
    memset(HIRES, 0, 0x2000);
    pf_init(HIRES);
    draw_rules();
    hires_on();
}

void restart(const char *program) {
    unsigned char frames;

    (void)program;              /* it is in the first drive, as CONFIG would be */
    hires_off();
    set_mono(0);
    /* The older machines start from the FujiNet's Disk II, which needs a moment for a new disk */
    for (frames = 30; frames; --frames)
        wait_frame();
    restart_machine();
}
