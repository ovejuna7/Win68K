/* Loaded by the ROM from the Apple_Driver partition on the Win68K disk.
   This is a dedicated bootstrap, not a resident Mac OS disk driver. */
.text
.global _start
_start:
    lea image(%pc),%a0
    move.l #0x100000,%a1
    move.w #15871,%d0
    moveq #0,%d1
copy:
    move.l (%a0)+,%d2
    add.l %d2,%d1
    move.l %d2,(%a1)+
    dbra %d0,copy
    tst.l %d1
    bne.s bad
    cmpi.l #0x5736384b,0x100004
    bne.s bad
    move.l #0x57363844,0xf0000
    clr.l 0xf0004
    jmp 0x100000
bad:
    move.l #0x57363845,0xf0000
    bra.s bad
    .org 512
image:
