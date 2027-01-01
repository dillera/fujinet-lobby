; Starting a program from the first drive. BASIC has to do that, and propfont has its zero page, so
; start the C64 again first.

        .export _start_program, _catch_nmi
        .importzp ptr1

PORT            = $01
ALL_ROMS        = $37
NMINV           = $0318

KEYS            = $0277         ; that wait to be read
KEY_COUNT       = $C6

; The KERNAL's and BASIC's parts of a cold start, without the test for a cartridge
CINT            = $FF81
IOINIT          = $FF84
RAMTAS          = $FF87
RESTOR          = $FF8A
CHROUT          = $FFD2
BASIC_VECTORS   = $E453
BASIC_INIT      = $E3BF
BASIC_NEW       = $E422         ; with its message
BASIC_STACK     = $FB
BASIC_READY     = $A474

K_RETURN        = $0D
CLEAR           = $93
DOWN            = $11
HOME            = $13
QUOTE           = $22

        .bss
name:   .res 17

        .code
; RESTORE gives an interrupt that can't be turned off, and would start BASIC
_catch_nmi:
        lda     #<nothing
        ldx     #>nothing
        sta     NMINV
        stx     NMINV+1
        rts
nothing:
        rti

; void __fastcall__ start_program(const char *name)
_start_program:
        sta     ptr1
        stx     ptr1+1
        ldy     #$FF
:       iny
        lda     (ptr1),y
        sta     name,y
        bne     :-
        sei
        ldx     #$FF
        txs
        lda     #ALL_ROMS
        sta     PORT
        jsr     IOINIT
        jsr     RAMTAS
        jsr     RESTOR
        jsr     CINT
        cli
        jsr     BASIC_VECTORS
        jsr     BASIC_INIT
        jsr     BASIC_NEW
        ldx     #BASIC_STACK
        txs

; After fujinet-config: the commands are on the screen, where BASIC reads them when it gets RETURN.
; It says READY on the line before the first, and LOAD takes four lines.
        ldx     #0
:       lda     load,x
        beq     :+
        jsr     CHROUT
        inx
        bne     :-
:       ldx     #0
:       lda     name,x
        beq     :+
        jsr     CHROUT
        inx
        bne     :-
:       ldx     #0
:       lda     run,x
        beq     :+
        jsr     CHROUT
        inx
        bne     :-
:       lda     #K_RETURN
        sta     KEYS
        sta     KEYS+1
        lda     #2
        sta     KEY_COUNT
        jmp     BASIC_READY

        .rodata
load:   .byte   CLEAR, DOWN, DOWN, $4C, $4F, $41, $44, QUOTE, 0
run:    .byte   QUOTE, $2C, $38, $2C, $31               ; ",8,1
        .byte   K_RETURN, DOWN, DOWN, DOWN, DOWN, $52, $55, $4E, HOME, 0
