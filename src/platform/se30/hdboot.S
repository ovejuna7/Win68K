/* Loaded by the ROM from the Apple_Driver partition on the Win68K disk.
   This is a dedicated bootstrap, not a resident Mac OS disk driver. */
.text
#include "../../core/se30_layout.h"
.global _start
_start:
    lea image(%pc),%a0
    move.l #SE30_KERNEL,%a1
    move.w #(SE30_TRANSFER/4-1),%d0
    moveq #0,%d1
copy:
    move.l (%a0)+,%d2
    add.l %d2,%d1
    move.l %d2,(%a1)+
    dbra %d0,copy
    tst.l %d1
    bne.s bad
    cmpi.l #0x5736384b,(SE30_KERNEL+4)
    bne.s bad
    move.l #0x57363844,SE30_TRACE
    clr.l (SE30_TRACE+4)
    jmp SE30_KERNEL
bad:
    move.l #0x57363845,SE30_TRACE
    bra.s bad
    .org 512
image:
