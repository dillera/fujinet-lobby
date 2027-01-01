/* Taking the machine from BASIC, and giving it back. BASIC and its disk buffers have to stay as they
   are in between, as it starts the games. */
#ifndef RESTART_H
#define RESTART_H

/* Turn off interrupts */
void take_over(void);

/* In each machine's screen.c: BASIC's text screen again */
void leave_screen(void);

#endif
