; The hi-res screen, and starting over

        .export _hires_on, _hires_off, _invert, _restart_machine
        .import popa, _pf_line, _get_ostype, HOME
        .importzp ptr1

        .include "zeropage.inc"

STORE80_OFF     = $C000         ; written: these three are for the IIe and later. The older
COL80_OFF       = $C00C         ; ones have only the keyboard here, which doesn't mind.
ALTCHAR_OFF     = $C00E
TEXT_OFF        = $C050
TEXT_ON         = $C051
MIXED_OFF       = $C052
PAGE2_OFF       = $C054
HIRES_OFF       = $C056
HIRES_ON        = $C057
DHIRES_OFF      = $C05F
ROM_ON          = $C082         ; in place of the language card's RAM
POWER_UP        = $03F4         ; as it should be, the reset button doesn't start the disk
RESET           = $FFFC

ALL_PIXELS      = $7F

APPLE_IIIEM     = $20           ; get_ostype: an Apple III as a II Plus
III_ROM         = $FFDF
III_RESET       = $F4EE

        .bss
top:    .res 1
lines:  .res 1
column: .res 1
last:   .res 1

        .code
_hires_on:
        sta     STORE80_OFF
        sta     COL80_OFF
        bit     DHIRES_OFF
        bit     PAGE2_OFF
        bit     MIXED_OFF
        bit     HIRES_ON
        bit     TEXT_OFF
        rts

_hires_off:
        jsr     HOME
        bit     TEXT_ON
        bit     HIRES_OFF
        rts

; void __fastcall__ invert(unsigned char top, unsigned char lines, unsigned char column,
;                          unsigned char bytes)
_invert:
        sta     last
        jsr     popa
        sta     column
        clc
        adc     last
        sta     last
        dec     last
        jsr     popa
        sta     lines
        jsr     popa
        sta     top
@line:  lda     top
        jsr     _pf_line
        sta     ptr1
        stx     ptr1+1
        ldy     last
@byte:  lda     (ptr1),y
        eor     #ALL_PIXELS
        sta     (ptr1),y
        cpy     column
        beq     @next
        dey
        bpl     @byte
@next:  inc     top
        dec     lines
        bne     @line
        rts

; Start what is mounted. After fujinet-config, src/apple2/io.c: thank you xot.
_restart_machine:
        jsr     _get_ostype
        and     #$F0
        cmp     #APPLE_IIIEM
        bne     @ii
        sta     ROM_ON
        lda     #$77            ; the III's own ROM
        sta     III_ROM
        jmp     III_RESET
@ii:    sta     ALTCHAR_OFF
        ldx     #cold_end-cold-1
:       lda     cold,x
        sta     $0100,x
        dex
        bpl     :-
        jmp     $0100

; This runs on the stack page: a IIe takes that, and then reading the vector, for a real reset.
        .rodata
cold:   inc     POWER_UP
        sei
        lda     ROM_ON
        jmp     (RESET)
cold_end:
