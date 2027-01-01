; Colors for the two sides of each zone of the screen, and the spinner.
;
; In ANTIC mode F a line has one background. But players over it give it their colors, and leave
; the brightness of the text. So the screen is covered with players (screen.c puts them there):
;
;       0 and 1                 the left list
;       2, 3 and the missiles   the right list. The missiles have COLPF3: they are a fifth player.
;
; The display list asks for an interrupt before the first zone, and at the end of every zone.
; The players also show above and below the zones, so they are black there. The colors go
; straight to the hardware, because the OS doesn't copy its shadow registers while SIO is busy.

        .include "atari.inc"

        .export _irq_on, _irq_off
        .export _zone_left, _zone_right, _zone_ink, _spinning, _spinner_at

ZONES           = 17 + 1        ; as in screen.h, and below them, which stays black
SPIN_ROWS       = 7
SPIN_FRAMES     = 8
LINE            = 40

        .bss
_zone_left:     .res ZONES
_zone_right:    .res ZONES
_zone_ink:      .res ZONES
_spinning:      .res 1          ; not 0: draw the spinner
_spinner_at:    .res 2          ; its address on the screen
spun:           .res 1          ; it is on the screen
zone:           .res 1
ticks:          .res 1
old_dli:        .res 2

        .rodata
spinner:                        ; a dot with a tail, going around
        .byte $18,$18,$00,$00,$00,$00,$00
        .byte $0C,$1E,$06,$00,$00,$00,$00
        .byte $00,$06,$07,$03,$00,$00,$00
        .byte $00,$00,$03,$07,$06,$00,$00
        .byte $00,$00,$00,$00,$1C,$18,$00
        .byte $00,$00,$00,$60,$78,$30,$00
        .byte $00,$00,$C0,$E0,$60,$00,$00
        .byte $00,$60,$E0,$C0,$00,$00,$00
nothing:
        .byte $00,$00,$00,$00,$00,$00,$00
frames: .repeat SPIN_FRAMES, i
        .byte i * SPIN_ROWS
        .endrepeat

        .code
; void irq_on(void): start, once the display list is on
_irq_on:
        lda     VVBLKI
        sta     old_vbi
        lda     VVBLKI+1
        sta     old_vbi+1
        lda     VDSLST
        sta     old_dli
        lda     VDSLST+1
        sta     old_dli+1
        lda     #<dli
        sta     VDSLST
        lda     #>dli
        sta     VDSLST+1
        ldy     #<vbi
        ldx     #>vbi
        lda     #6              ; SETVBV: the immediate vector
        jmp     SETVBV          ; vbi turns on the display list's interrupts

; void irq_off(void)
_irq_off:
        ldy     old_vbi
        ldx     old_vbi+1
        lda     #6
        jsr     SETVBV
        lda     #$40
        sta     NMIEN
        lda     old_dli
        sta     VDSLST
        lda     old_dli+1
        sta     VDSLST+1
        rts

; The six stores take 24 cycles. From where WSYNC lets go there are 33 to the first pixel.
dli:    pha
        txa
        pha
        tya
        pha
        ldx     zone
        inc     zone
        lda     _zone_right,x
        sta     right
        ldy     _zone_ink,x
        lda     _zone_left,x
right   = *+1
        ldx     #$FF
        sta     WSYNC
        sta     COLPM0
        sta     COLPM1
        sty     COLPF1
        stx     COLPM2
        stx     COLPM3
        stx     COLPF3
        pla
        tay
        pla
        tax
        pla
        rti

vbi:    lda     #$C0            ; every time: SETVBV in the 400 and 800's OS turns off the display
        sta     NMIEN           ; list's interrupts, and SIO calls it
        lda     #0
        sta     zone
        sta     ATRACT          ; it would only change the first zone
        sta     COLOR2          ; behind the players
        sta     COLOR4          ; the border
        sta     COLPF2
        sta     COLBK
        sta     PCOLR0          ; the OS copies these a little later, if it does
        sta     PCOLR1
        sta     PCOLR2
        sta     PCOLR3
        sta     COLOR3
        sta     COLPM0
        sta     COLPM1
        sta     COLPM2
        sta     COLPM3
        sta     COLPF3

        ldx     #nothing - spinner
        lda     _spinning
        bne     @spin
        cmp     spun
        beq     @done
        bne     @draw
@spin:  inc     ticks
        lda     ticks
        lsr     a
        lsr     a
        and     #SPIN_FRAMES-1
        tax
        lda     frames,x
        tax
@draw:  lda     _spinning
        sta     spun
        lda     _spinner_at
        sta     @to
        lda     _spinner_at+1
        sta     @to+1
        ldy     #0
@row:   lda     spinner,x
@to     = *+1
        sta     $FFFF,y
        inx
        tya
        clc
        adc     #LINE
        tay
        cpy     #LINE*SPIN_ROWS & $FF
        bne     @row
@done:
old_vbi = *+1
        jmp     $FFFF           ; irq_on sets this
