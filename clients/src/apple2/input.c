#include <apple2.h>
#include <joystick.h>
#include <peekpoke.h>
#include "input.h"
#include "platform.h"

#define KBD             0xC000
#define KBDSTRB         0xC010
#define KEY_DOWN        0x80

/* The II and II Plus have no up and down arrows, no DELETE and no lowercase */
#define K_LEFT          0x08
#define K_DOWN          0x0A
#define K_UP            0x0B
#define K_RETURN        0x0D
#define K_RIGHT         0x15
#define K_ESC           0x1B
#define K_DELETE        0x7F
#define LOWERCASE       0x20

#define REPEAT_DELAY    16      /* frames before the joystick repeats, and between repeats */
#define REPEAT_RATE     5

/* A key, or 0 if there is none */
static unsigned char read_key(void) {
    unsigned char key = PEEK(KBD);

    if (!(key & KEY_DOWN))
        return 0;
    POKE(KBDSTRB, 0);
    return key & ~KEY_DOWN;
}

static unsigned char key_input(void) {
    unsigned char key = read_key();

    if (key >= 'a' && key <= 'z')
        key -= LOWERCASE;
    switch (key) {
        case K_UP:
        case '-':
        case 'A':       return I_UP;
        case K_DOWN:
        case '=':
        case 'Z':       return I_DOWN;
        case K_LEFT:
        case ',':
        case '<':       return I_LEFT;
        case K_RIGHT:
        case '.':
        case '>':       return I_RIGHT;
        case ' ':
        case K_RETURN:  return I_SELECT;
        case K_ESC:     return I_BACK;
        case 'R':       return I_REFRESH;
        case 'Q':       return I_QA;
        case 'C':       return I_NAME;
        case 'M':       return I_MONO;
    }
    return I_NONE;
}

/* Without a joystick it reads as one that is held in a corner, so there is one only if nothing
   is pressed at first */
static unsigned char read_stick(void) {
    enum { UNKNOWN, THERE, MISSING };
    static unsigned char stick = UNKNOWN;

    if (stick == UNKNOWN)
        stick = joy_install(joy_static_stddrv) == JOY_ERR_OK && !joy_read(JOY_1) ? THERE : MISSING;
    return stick == THERE ? joy_read(JOY_1) : 0;
}

unsigned char get_input(void) {
    static unsigned char held, delay, button;
    unsigned char result = key_input(), stick;

    if (result != I_NONE)
        return result;

    stick = read_stick();
    if (JOY_BTN_1(stick)) {
        if (!button) {
            button = 1;
            return I_SELECT;
        }
    } else {
        button = 0;
    }

    if (JOY_UP(stick)) result = I_UP;
    else if (JOY_DOWN(stick)) result = I_DOWN;
    else if (JOY_LEFT(stick)) result = I_LEFT;
    else if (JOY_RIGHT(stick)) result = I_RIGHT;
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

    do
        key = read_key();
    while (!key);
    switch (key) {
        case K_RETURN:  return CHAR_ENTER;
        case K_LEFT:
        case K_DELETE:  return CHAR_DELETE;
        case K_ESC:     return CHAR_ESCAPE;
    }
    return key;
}
