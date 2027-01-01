/* The keyboard and the joystick */
#ifndef INPUT_H
#define INPUT_H

enum { I_NONE, I_UP, I_DOWN, I_LEFT, I_RIGHT, I_SELECT, I_BACK, I_REFRESH, I_QA, I_NAME,
       I_COLORS, I_MONO };

/* In each machine's input.c. Call once a frame: doesn't wait. */
unsigned char get_input(void);

/* For typing: waits for a key. A letter or digit, or one of these. */
#define CHAR_ENTER      '\n'
#define CHAR_DELETE     8
#define CHAR_ESCAPE     27
char get_char(void);

#endif
