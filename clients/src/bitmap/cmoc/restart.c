#include <coco.h>
#include "restart.h"
#include "screen.h"

/* BASIC's: what the reset button does, the line being typed, and where it is read */
#define RESET_FLAG      (*(unsigned char *)0x71)
#define WARM            0x55
#define LINE            ((char *)0x02DC)
#define NEXT_CHARACTER  (*(char **)0xA6)

#define NAME_LENGTH     8

void take_over(void) {
    asm { orcc #$50 }
    RESET_FLAG = 0;             /* the reset button starts BASIC afresh */
}

/* BASIC runs the disk's program that has the disk's own name. CONFIG is what a cold start gets. */
void restart(const char *program) {
    char *to = LINE + 3;
    const char *from = program;
    unsigned char length;

    leave_screen();
    if (!program)
        coldStart();

    for (; *program; ++program) {
        if (*program == '/')
            from = program + 1;
    }
    for (length = 0; length != NAME_LENGTH && from[length] && from[length] != '.'; ++length)
        to[length] = from[length];
    to[length] = 0;
    strupr(to);

    cls(255);
    putstr("LOADING ", 8);
    putstr(to, length);

    RESET_FLAG = WARM;
    LINE[1] = 'M';
    LINE[2] = '"';
    NEXT_CHARACTER = LINE + 1;  /* it moves on before it reads */
    asm {
        andcc   #$AF
        ldd     #$4D1C          RUN, as it is when BASIC itself finds an M after it
        jmp     $AE75
    }
}
