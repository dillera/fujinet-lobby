#include <cmoc.h>
#include <coco.h>

/* LOADs and runs the lobby for this machine. BASIC's RUN does that, from a line in its own buffer,
   so the lobby can be loaded over this program and the BASIC one that started it. */
static void runm(const char *filename)
{
    *((uint16_t *)0x2dd) = 0x4D22;      /* M" */
    strcpy((char *)0x2df, filename);
    *((uint16_t *)0xa6) = 0x2dd;        /* where BASIC reads */

    asm
    {
        ldd     #$4D1C
        jmp     $AE75
    }
}

int main(void)
{
    initCoCoSupport();
    width(32);
    cls(1);
    printf("LOADING FUJINET LOBBY...");

    /* LOBBY, the text client, is on the disk too */
    runm(isCoCo3 ? "LOBBY3" : "LOBBY2");
    return 0;
}
