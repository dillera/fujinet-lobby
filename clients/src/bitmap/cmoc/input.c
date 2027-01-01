#include <coco.h>
#include "input.h"
#include "screen.h"

/* The keyboard is read here, as BASIC's own routine doesn't repeat keys, and waits for interrupts.
   A 0 in a column's bit selects it, and then the rows of its keys that are down are 0. */
#define ROWS_IN         (*(unsigned char *)0xFF00)
#define COLUMNS_OUT     (*(unsigned char *)0xFF02)
#define KEY_ROWS        7
#define KEY_COLUMNS     8
#define ALL_ROWS        0x7F
#define SHIFT_ROW       0x40    /* in the last column */

/* A joystick's buttons are in these rows, in all columns */
#define BUTTONS         0x0F
#define RIGHT_BUTTONS   0x05
#define LEFT_BUTTONS    0x0A

#define REPEAT_DELAY    20      /* frames before a key or a joystick repeats, and between repeats */
#define REPEAT_RATE     5

#define LOW             15      /* a joystick goes from 0 to 63 */
#define HIGH            47

/* What the keys are, by row: @ and the letters are in the first 27 places */
enum {
    K_NONE = 0xFF,
    K_UP = 27, K_DOWN, K_LEFT, K_RIGHT, K_SPACE,
    K_DIGITS, K_COMMA = K_DIGITS + 12, K_MINUS, K_DOT,
    K_ENTER = 48, K_CLEAR, K_BREAK
};
#define LETTER(c)       ((c) - '@')

static unsigned char held = K_NONE;      /* the key that is down */
static unsigned char last;               /* and what get_input made of that, or of a joystick */
static unsigned char delay;

static unsigned char read_key(void) {
    unsigned char column, bit = 1, rows, key;

    COLUMNS_OUT = 0xFF;
    if ((ROWS_IN & BUTTONS) != BUTTONS)
        return K_NONE;
    for (column = 0; column != KEY_COLUMNS; ++column) {
        COLUMNS_OUT = ~bit;
        rows = ~ROWS_IN & ALL_ROWS;
        if (column == KEY_COLUMNS - 1)
            rows &= ~SHIFT_ROW;
        if (rows) {
            for (key = column; !(rows & 1); rows >>= 1)
                key += KEY_COLUMNS;
            return key;
        }
        bit <<= 1;
    }
    return K_NONE;
}

static unsigned char key_input(unsigned char key) {
    switch (key) {
        case K_UP:
        case K_MINUS:       return I_UP;
        case K_DOWN:        return I_DOWN;
        case K_LEFT:
        case K_COMMA:       return I_LEFT;
        case K_RIGHT:
        case K_DOT:         return I_RIGHT;
        case K_SPACE:
        case K_ENTER:       return I_SELECT;
        case K_BREAK:       return I_BACK;
        case LETTER('R'):   return I_REFRESH;
        case LETTER('Q'):   return I_QA;
        case LETTER('C'):   return I_NAME;
        case LETTER('M'):   return I_MONO;
        case LETTER('S'):   return I_COLORS;
    }
    return I_NONE;
}

/* A joystick counts once its button has been pressed, as one that isn't there can read as
   anything. The first press only says which of the two it is. */
static unsigned char stick_input(void) {
    static unsigned char stick, pressed;        /* its buttons, or 0 */
    const unsigned char *at;
    unsigned char buttons, h, v;

    COLUMNS_OUT = 0xFF;
    buttons = ~ROWS_IN & BUTTONS;
    if (buttons) {
        if (pressed)
            return I_NONE;
        pressed = 1;
        if (stick & buttons)
            return I_SELECT;
        stick = buttons & RIGHT_BUTTONS ? RIGHT_BUTTONS : LEFT_BUTTONS;
        return I_NONE;
    }
    pressed = 0;
    if (!stick)
        return I_NONE;
    at = readJoystickPositions();
    if (stick == LEFT_BUTTONS)
        at += JOYSTK_LEFT_HORIZ;
    h = at[0];
    v = at[1];
    if (v <= LOW)
        return I_UP;
    if (v >= HIGH)
        return I_DOWN;
    if (h <= LOW)
        return I_LEFT;
    if (h >= HIGH)
        return I_RIGHT;
    return I_NONE;
}

unsigned char get_input(void) {
    unsigned char input;

    held = read_key();
    input = held == K_NONE ? stick_input() : key_input(held);
    if (input != last) {
        last = input;
        delay = REPEAT_DELAY;
        return input;
    }
    if (input < I_UP || input > I_RIGHT || --delay)
        return I_NONE;
    delay = REPEAT_RATE;
    return input;
}

char get_char(void) {
    unsigned char key;

    for (;;) {
        waitvsync();
        key = read_key();
        if (key == held)
            continue;
        held = key;
        last = key_input(key);  /* it isn't for get_input too */
        switch (key) {
            case K_ENTER:   return CHAR_ENTER;
            case K_BREAK:   return CHAR_ESCAPE;
            case K_CLEAR:
            case K_LEFT:    return CHAR_DELETE;
        }
        if (key < K_UP)
            return '@' + key;
        if (key >= K_DIGITS && key < K_DIGITS + 10)
            return '0' + key - K_DIGITS;
    }
}
