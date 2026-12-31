/* Call a translated loop. A5 belongs to the ROM. The 68030 D-cache is
   write-through, so invalidate only the I-cache after installing a block. */
.section .deskart,"ax"
.balign 4
.global native_sync
native_sync:
    movec %cacr,%d0
    ori.l #8,%d0
    movec %d0,%cacr
    rts

/* Frame offsets are asserted in native.h. At block entry, 4(sp) contains
   the iteration limit, 6(sp) carry, and 8(sp) the CGA base. A0 = PC,
   A1 = DS base, A2 = initial guest top of stack, A3 = ES base.
   D0-D7 mirror the guest words. D4 (guest SP), A4 and A6 are scratch. */
.global native_enter
native_enter:
    movem.l %d2-%d7/%a2-%a4/%a6,-(%sp)
    movea.l 44(%sp),%a6
    move.l 20(%a6),-(%sp)
    move.l 16(%a6),-(%sp)
    movem.l (%a6),%a0-%a3
    movea.l 24(%a6),%a6
    movem.w (%a0),%d0-%d7
    move.w (%sp),%d4  /* optional DBF counter for register-only loops */
    subq.w #1,%d4
    jsr (%a6)
    movea.l 52(%sp),%a6
    move.l (%sp)+,16(%a6)
    addq.l #4,%sp
    movem.l (%sp)+,%d2-%d7/%a2-%a4/%a6
    rts
