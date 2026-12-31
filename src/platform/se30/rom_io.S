/* ROM calls use Pascal stacks and may clobber D2. */
.text
.global sony_io, sony_control, scsi_io
sony_control:
    move.l %d2,-(%sp)
    move.l 8(%sp),%a0
    .word 0xa004                 /* synchronous PBControl */
    ext.l %d0
    move.l (%sp)+,%d2
    rts
sony_io:
    move.l %d2,-(%sp)
    move.l 8(%sp),%a0
    tst.l 12(%sp)
    bne.s 1f
    .word 0xa002
    bra.s 2f
1:  .word 0xa003
2:  ext.l %d0
    move.l (%sp)+,%d2
    rts

/* scsi_io(cdb6, tib, writing) on SCSI ID 0. */
scsi_io:
    link.w %a6,#-4
    movem.l %d2-%d3,-(%sp)
    clr.l -4(%a6)
    subq.l #2,%sp
    move.w #1,-(%sp)
    .word 0xa815
    move.w (%sp)+,%d0
    bne.s done
    subq.l #2,%sp
    clr.w -(%sp)
    move.w #2,-(%sp)
    .word 0xa815
    move.w (%sp)+,%d0
    bne.s done
    subq.l #2,%sp
    move.l 8(%a6),-(%sp)
    move.w #6,-(%sp)
    move.w #3,-(%sp)
    .word 0xa815
    move.w (%sp)+,%d3
    bne.s complete
    subq.l #2,%sp
    move.l 12(%a6),-(%sp)
    moveq #5,%d0
    add.l 16(%a6),%d0
    move.w %d0,-(%sp)
    .word 0xa815
    move.w (%sp)+,%d3
complete:
    subq.l #2,%sp
    pea -4(%a6)
    pea -2(%a6)
    move.l #300,-(%sp)
    move.w #4,-(%sp)
    .word 0xa815
    move.w (%sp)+,%d0
    or.w %d3,%d0
    or.w -4(%a6),%d0
done:
    ext.l %d0
    movem.l (%sp)+,%d2-%d3
    unlk %a6
    rts
