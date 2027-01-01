/* Position-independent boot blocks. The optional second image targets the external floppy port. */
.section .text
#include "../../core/se30_layout.h"
.global _start
_start:
    .ascii "LK"
    bra.w load
    .word 0x4418,0
    .byte 6
    .ascii "Win68K"
    .org 122
    .word 10,20
    .long 0x4300,0x8000,0x20000
load:
    clr.l (SE30_TRACE+4)
#ifdef EXTERNAL_FLOPPY
    move.l #0x57363847,SE30_TRACE /* W68G: external desktop */
#else
    move.l #0x57363841,SE30_TRACE /* W68A: ROM ran our boot block */
#endif
    lea -64(%sp),%sp
    move.l %sp,%a0
    moveq #15,%d0
clear:
    clr.l (%a0)+
    dbra %d0,clear
    move.l %sp,%a0
#ifdef EXTERNAL_FLOPPY
    move.w #2,22(%a0)
#else
    move.w #1,22(%a0)          /* ioVRefNum: internal drive */
#endif
    move.w #-5,24(%a0)         /* ioRefNum: ROM .Sony driver */
    move.l #SE30_KERNEL,32(%a0)   /* ioBuffer */
    move.l #SE30_TRANSFER,36(%a0)      /* ioReqCount: 124 sectors */
    move.w #1,44(%a0)          /* ioPosMode: from start */
    move.l #SE30_BOOT_BYTES,46(%a0)       /* ioPosOffset: skip boot blocks */
    .word 0xa002 /* PBRead */
    move.w %d0,(SE30_TRACE+4)
    tst.w %d0
    bne.s error
    cmpi.l #SE30_TRANSFER,40(%sp)
    bne.s error
    /* Include the checksum at the end of the payload. */
    move.l #SE30_KERNEL,%a0
    moveq #0,%d0
    move.w #(SE30_TRANSFER/4-1),%d1
sum:
    add.l (%a0)+,%d0
    dbra %d1,sum
    tst.l %d0
    bne.s error
    cmpi.l #0x5736384b,(SE30_KERNEL+4)
    bne.s error
    lea 64(%sp),%sp
    jmp SE30_KERNEL
error:
    move.l #0x57363845,SE30_TRACE /* W68E: read or integrity failure */
    move.l 0x824,%a0
    move.w #5471,%d0
pattern:
    move.l #0xff00ff00,(%a0)+
    dbra %d0,pattern
halt:
    bra.s halt
    .org SE30_BOOT_BYTES
