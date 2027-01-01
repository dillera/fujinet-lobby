* void spread(const unsigned char *from, unsigned char *to, const unsigned *table,
*             unsigned char bytes, unsigned char lines)
* From the shadow, with 8 pixels in a byte and 40 bytes in a line, to the screen, with 2 pixels and
* 160 bytes. Every bit becomes four: the table has the two bytes that each value of four bits
* becomes. 60 cycles for a byte.

        EXPORT  _spread

FROM_LINE EQU   40
TO_LINE EQU     160

        SECTION code
_spread EQU     *
        pshs    y,u
        ldu     6,s
        ldy     8,s
        ldx     10,s
@line   lda     13,s
        pshs    a
@byte   ldb     ,u
        andb    #$F0
        lsrb
        lsrb
        lsrb
        ldd     b,x
        std     ,y++
        ldb     ,u+
        andb    #$0F
        aslb
        ldd     b,x
        std     ,y++
        dec     ,s
        bne     @byte
        leas    1,s
        ldb     13,s            to the same place in the next line
        negb
        leau    b,u
        leau    FROM_LINE,u
        lda     13,s
        ldb     #4
        mul
        pshs    d
        ldd     #TO_LINE
        subd    ,s++
        leay    d,y
        dec     15,s
        bne     @line
        puls    y,u,pc
        ENDSECTION
