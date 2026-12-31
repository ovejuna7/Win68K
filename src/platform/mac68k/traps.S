/* C callers pass 32-bit arguments. Pascal Toolbox arguments are pushed
   left to right, including a 2-byte slot for a Boolean return. */
    .section .start,"ax"
    .global _start
_start:
    lea -4(%a5),%a0
    move.l %a0,(%a5)
    move.l %a0,-(%sp)
    .word 0xa86e   /* InitGraf */
    .word 0xa8fe   /* InitFonts */
    .word 0xa912   /* InitWindows */
    .word 0xa930   /* InitMenus */
    .word 0xa9cc   /* TEInit */
    clr.l -(%sp)
    .word 0xa97b   /* InitDialogs */
    .word 0xa850   /* InitCursor */
    bsr.w mac_main
    .word 0xa9f4   /* ExitToShell */

    .text
    .global new_pixels,free_pixels,new_window,next_event,where_click,front_window,copy_bits
new_pixels:
    move.l #21888,%d0
    .word 0xa11e   /* NewPtr */
    move.l %a0,%d0
    rts
free_pixels:
    move.l 4(%sp),%a0
    .word 0xa01f
    rts
new_window:
    move.l 4(%sp),%a0
    move.l 8(%sp),%a1
    subq.l #4,%sp
    clr.l -(%sp)
    move.l %a0,-(%sp)
    move.l %a1,-(%sp)
    move.w #0x0100,-(%sp)
    move.w #2,-(%sp)  /* plainDBox */
    move.l #-1,-(%sp)
    clr.w -(%sp)
    clr.l -(%sp)
    .word 0xa913
    move.l (%sp)+,%a0
    move.l %a0,%d0
    rts
next_event:
    move.l 4(%sp),%a0
    move.l 8(%sp),%d0
    subq.l #2,%sp
    move.w #-1,-(%sp)
    move.l %a0,-(%sp)
    move.l %d0,-(%sp)
    clr.l -(%sp)
    .word 0xa860
    addq.l #2,%sp
    rts
where_click:
    move.l 4(%sp),%a0
    move.l 8(%sp),%a1
    subq.l #2,%sp
    move.l (%a0),-(%sp)
    move.l %a1,-(%sp)
    .word 0xa92c
    moveq #0,%d0
    move.w (%sp)+,%d0
    rts
front_window:
    subq.l #4,%sp
    .word 0xa924
    move.l (%sp)+,%a0
    move.l %a0,%d0
    rts
copy_bits:
    move.l 4(%sp),%a0
    move.l 8(%sp),%a1
    move.l %a0,-(%sp)
    pea 2(%a1)         /* GrafPort.portBits */
    pea 6(%a0)         /* BitMap.bounds */
    pea 6(%a0)
    clr.w -(%sp)
    clr.l -(%sp)
    .word 0xa8ec
    rts
    .macro single name, trap
    .global \name
\name:
    move.l 4(%sp),-(%sp)
    .word \trap
    rts
    .endm
    single set_port,0xa873
    single dispose_window,0xa914
    single begin_update,0xa922
    single end_update,0xa923
    single get_mouse,0xa972
    single get_keys,0xa976
    single to_local,0xa871
    single select_window,0xa91f
