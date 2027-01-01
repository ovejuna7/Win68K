#include "../../core/se30_layout.h"
.section .start,"ax"
.global _start
_start:
    bra.w enter
    .ascii "W68K"
enter:
    /* Keep the ROM interrupt handlers, A5 and address mapping intact. */
    move.l #SE30_GUEST,%sp
    /* HideCursor removes QuickDraw's saved cursor before we own the screen.
       Keep ADB tracking, but only Win68K may draw or restore cursor pixels. */
    .word 0xa852
    lea __zero,%a0
    lea __end,%a1
    bra.s 3f
2:  clr.l (%a0)+
3:  cmpa.l %a1,%a0
    blo.s 2b
    move.l SE30_TRACE,-(%sp)         /* floppy or SCSI bootstrap */
    pea 0x172                     /* MBState */
    pea 0x830                     /* Mouse (v,h) */
    pea 0x174                     /* KeyMap */
    move.l 0x824,-(%sp)           /* ScrnBase */
    jsr se30_main
1:  bra.s 1b

    /* Low-memory globals. Keep the ROM mapping, even with >8 MiB. */
    .global rom_memtop
rom_memtop:
    move.l 0x108,%d0
    rts
    .global rom_bufptr
rom_bufptr:
    move.l 0x10c,%d0
    rts

    .global wait_input
    .global rom_ticks
rom_ticks:
    move.l 0x16a,%d0
    rts
wait_input:
    stop #0x2000                  /* Resume on the next ROM interrupt. */
    rts

    .global anchor_mouse
anchor_mouse:
    move.l 4(%sp),%d0
    move.w %sr,%d1
    ori.w #0x700,%sr
    move.l %d0,0x828
    move.l %d0,0x82c
    move.l %d0,0x830
    move.w %d1,%sr
    rts

    /* Both boot images contain the WinFile directory port. */
    .section .rodata
    .asciz "Windows File Manager"
    .incbin "src/winfile/LICENSE"
    .byte 0
    .balign 4

/* Preserve the ROM's level-1 vector and its exception frame. */
    .bss
    .balign 4
pcm_original:
    .space 4
    .text
    .global pcm_hook,pcm_unhook
pcm_hook:
    move.w %sr,%d0
    ori.w #0x0700,%sr
    movec %vbr,%a0
    move.l 100(%a0),pcm_original
    move.l #pcm_service,100(%a0)
    move.w %d0,%sr
    rts
pcm_unhook:
    move.w %sr,%d0
    ori.w #0x0700,%sr
    movec %vbr,%a0
    move.l pcm_original,100(%a0)
    move.w %d0,%sr
    rts
pcm_service:
    movem.l %d0-%d1/%a0-%a1,-(%sp)
    jsr pcm_interrupt
    movem.l (%sp)+,%d0-%d1/%a0-%a1
    move.l pcm_original,-(%sp)
    rts
