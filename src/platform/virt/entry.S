.section .start,"ax"
    .global _start
_start:
    move.l #0x007ff000,%sp
    jsr smoke
    move.l %d0,0x00106000
    stop #0x2700
    bra.s _start
