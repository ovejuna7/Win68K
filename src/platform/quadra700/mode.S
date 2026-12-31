/* SwapMMUMode preserves the ROM translation tables. Run this from
   identity-mapped RAM. Trap handlers can clobber D2. */
.text
.global quadra_mmu
quadra_mmu:
    move.l %d2,-(%sp)
    move.l 8(%sp),%d0
    .word 0xa05d
    andi.l #1,%d0
    move.l (%sp)+,%d2
    rts
