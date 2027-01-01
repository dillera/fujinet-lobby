#include <atari.h>
#include <peekpoke.h>
#include "input.h"

#define STICK0          632
#define STRIG0          644
#define SHFLOK          702
#define CH              764
#define NO_KEY          0xFF
#define ALL_CAPS        0x40

#define REPEAT_DELAY    16      /* frames before the joystick repeats, and between repeats */
#define REPEAT_RATE     5

/* Keyboard codes, without the bits for SHIFT and CTRL */
#define KEY_BITS        0x3F
#define K_INVERSE       0x27
#define K_CAPS          0x3C

/* What the OS makes of keys */
#define A_ESCAPE        0x1B
#define A_UP            0x1C
#define A_DOWN          0x1D
#define A_LEFT          0x1E
#define A_RIGHT         0x1F
#define A_DELETE        0x7E
#define A_RETURN        0x9B

/* in key.s: the next key from the OS, which waits for it */
unsigned char os_key(void);

/* A key, or 0 if there is none. The OS would go on to wait for another after the two that
   change the next ones, so they stay here. */
static unsigned char read_key(void) {
    unsigned char key = PEEK(CH);

    if (key == NO_KEY)
        return 0;
    key &= KEY_BITS;
    if (key == K_INVERSE || key == K_CAPS) {
        if (key == K_CAPS)
            POKE(SHFLOK, PEEK(SHFLOK) ^ ALL_CAPS);
        POKE(CH, NO_KEY);
        return 0;
    }
    return os_key();
}

static unsigned char key_input(void) {
    switch (read_key()) {
        case A_UP:
        case '-':       return I_UP;
        case A_DOWN:
        case '=':       return I_DOWN;
        case A_LEFT:
        case '+':
        case '<':       return I_LEFT;
        case A_RIGHT:
        case '*':
        case '>':       return I_RIGHT;
        case ' ':
        case A_RETURN:  return I_SELECT;
        case A_ESCAPE:  return I_BACK;
        case 'r':
        case 'R':       return I_REFRESH;
        case 'q':
        case 'Q':       return I_QA;
        case 'c':
        case 'C':       return I_NAME;
        case 'm':
        case 'M':       return I_MONO;
    }
    return I_NONE;
}

static unsigned char stick_input(void) {
    unsigned char stick = ~PEEK(STICK0);

    if (stick & 1) return I_UP;
    if (stick & 2) return I_DOWN;
    if (stick & 4) return I_LEFT;
    if (stick & 8) return I_RIGHT;
    return I_NONE;
}

unsigned char get_input(void) {
    static unsigned char held, delay, button;
    unsigned char result = key_input();

    if (result != I_NONE)
        return result;

    if (PEEK(STRIG0) == 0 || CONSOL_OPTION(GTIA_READ.consol)) {
        if (!button) {
            button = 1;
            return I_SELECT;
        }
    } else {
        button = 0;
    }

    result = stick_input();
    if (result != held) {
        held = result;
        delay = REPEAT_DELAY;
        return result;
    }
    if (result == I_NONE || --delay)
        return I_NONE;
    delay = REPEAT_RATE;
    return result;
}

char get_char(void) {
    unsigned char key;

    do {
        waitvsync();
        key = read_key();
    } while (!key);
    switch (key) {
        case A_RETURN:  return CHAR_ENTER;
        case A_LEFT:
        case A_DELETE:  return CHAR_DELETE;
        case A_ESCAPE:  return CHAR_ESCAPE;
    }
    return key;
}
