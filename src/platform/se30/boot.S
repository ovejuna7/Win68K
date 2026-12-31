/* Position-independent boot blocks. The optional second image targets the external floppy port. */
.section .text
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
    clr.l 0x000f0004
#ifdef EXTERNAL_FLOPPY
    move.l #0x57363847,0x000f0000 /* W68G: external desktop */
#else
    move.l #0x57363841,0x000f0000 /* W68A: ROM ran our boot block */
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
    move.l #0x100000,32(%a0)   /* ioBuffer */
    move.l #63488,36(%a0)      /* ioReqCount: 124 sectors */
    move.w #1,44(%a0)          /* ioPosMode: from start */
    move.l #1024,46(%a0)       /* ioPosOffset: skip boot blocks */
    .word 0xa002 /* PBRead */
    move.w %d0,0x000f0004
    tst.w %d0
    bne.s error
    cmpi.l #63488,40(%sp)
    bne.s error
    /* Include the checksum at the end of the payload. */
    move.l #0x100000,%a0
    moveq #0,%d0
    move.w #15871,%d1
sum:
    add.l (%a0)+,%d0
    dbra %d1,sum
    tst.l %d0
    bne.s error
    cmpi.l #0x5736384b,0x100004
    bne.s error
    lea 64(%sp),%sp
    jmp 0x100000
error:
    move.l #0x57363845,0x000f0000 /* W68E: read or integrity failure */
    move.l 0x824,%a0
    move.w #5471,%d0
pattern:
    move.l #0xff00ff00,(%a0)+
    dbra %d0,pattern
halt:
    bra.s halt
    .org 1024
