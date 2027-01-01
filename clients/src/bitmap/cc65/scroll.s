; void __fastcall__ copy_lines(unsigned char to, unsigned char from, unsigned char lines,
;                              unsigned char column, unsigned char bytes)
; Copies a part of some lines of the screen up or down. They can overlap. lines is not 0.

        .export _copy_lines
        .import popa, _pf_line
        .importzp ptr1, ptr2

        .bss
to:     .res 1
from:   .res 1
lines:  .res 1
column: .res 1
last:   .res 1
step:   .res 1

; The C64's bytes of a line are 8 apart, and a half of it takes less than 256
.macro CELLS_TO_BYTES
.ifdef __C64__
        asl     a
        asl     a
        asl     a
.endif
.endmacro

        .code
_copy_lines:
        sec
        sbc     #1
        CELLS_TO_BYTES
        sta     last
        jsr     popa
        CELLS_TO_BYTES
        sta     column
        jsr     popa
        sta     lines
        jsr     popa
        sta     from
        jsr     popa
        sta     to
        ldx     #1              ; up: from the first line on
        cmp     from
        bcc     @order
        ldx     #$FF            ; down: from the last line back
        clc
        adc     lines           ; carry is clear: these are lines of the screen
        sbc     #0
        sta     to
        lda     from
        clc
        adc     lines
        sbc     #0
        sta     from
@order: stx     step

@line:  lda     from
        jsr     _pf_line
        clc
        adc     column
        sta     ptr1
        bcc     :+
        inx
:       stx     ptr1+1
        lda     to
        jsr     _pf_line
        clc
        adc     column
        sta     ptr2
        bcc     :+
        inx
:       stx     ptr2+1
        ldy     last
@byte:  lda     (ptr1),y
        sta     (ptr2),y
.ifdef __C64__
        tya
        sec
        sbc     #8
        tay
        bcs     @byte
.else
        dey
        bpl     @byte
.endif
        lda     from
        clc
        adc     step
        sta     from
        lda     to
        clc
        adc     step
        sta     to
        dec     lines
        bne     @line
        rts
