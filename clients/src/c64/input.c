#include <cbm.h>
#include <peekpoke.h>
#include "platform.h"
#include "input.h"

#define STICK2          0xDC00
#define STICK_BITS      0x1F
#define FIRE            0x10

/* PETSCII */
#define K_STOP          0x03
#define K_RETURN        0x0D
#define K_DOWN          0x11
#define K_DELETE        0x14
#define K_RIGHT         0x1D
#define K_SPACE         0x20
#define K_A             0x41    /* the letters without SHIFT are where ASCII has capitals */
#define K_Z             0x5A
#define K_ARROW         0x5F    /* the key where others have ESC */
#define K_SHIFT_RETURN  0x8D
#define K_UP            0x91
#define K_LEFT          0x9D
#define K_SHIFT_SPACE   0xA0
#define SHIFTED         0x80    /* letters have this more */
#define LOWERCASE       0x20

#define REPEAT_DELAY    16      /* frames before the joystick repeats, and between repeats */
#define REPEAT_RATE     5

static unsigned char is_letter(unsigned char key) {
    return key >= K_A && key <= K_Z;
}

static unsigned char key_input(void) {
    unsigned char key = cbm_k_getin();

    if (is_letter(key - SHIFTED))
        key -= SHIFTED;
    switch (key) {
        case K_UP:
        case '-':            return I_UP;
        case K_DOWN:
        case '+':            return I_DOWN;
        case K_LEFT:
        case ',':            return I_LEFT;
        case K_RIGHT:
        case '.':            return I_RIGHT;
        case K_SPACE:
        case K_SHIFT_SPACE:
        case K_RETURN:
        case K_SHIFT_RETURN: return I_SELECT;
        case K_STOP:
        case K_ARROW:        return I_BACK;
        case 'R':            return I_REFRESH;
        case 'Q':            return I_QA;
        case 'C':            return I_NAME;
        case 'M':            return I_MONO;
    }
    return I_NONE;
}

static unsigned char stick_input(unsigned char stick) {
    if (stick & 1) return I_UP;
    if (stick & 2) return I_DOWN;
    if (stick & 4) return I_LEFT;
    if (stick & 8) return I_RIGHT;
    return I_NONE;
}

unsigned char get_input(void) {
    static unsigned char held, delay, button;
    unsigned char result = key_input(), stick;

    if (result != I_NONE)
        return result;

    stick = ~PEEK(STICK2) & STICK_BITS;
    if (stick & FIRE) {
        if (!button) {
            button = 1;
            return I_SELECT;
        }
    } else {
        button = 0;
    }

    result = stick_input(stick);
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
        key = cbm_k_getin();
    while (!key);
    if (is_letter(key))
        return key + LOWERCASE;
    if (is_letter(key - SHIFTED))
        return key - SHIFTED;
    switch (key) {
        case K_RETURN:
        case K_SHIFT_RETURN: return CHAR_ENTER;
        case K_LEFT:
        case K_DELETE:       return CHAR_DELETE;
        case K_STOP:
        case K_ARROW:        return CHAR_ESCAPE;
    }
    return key;
}
