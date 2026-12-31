.8086
.model tiny
.code
org 100h
start:
    call series
    cmp ax,2385
    jne fail
    cmp bx,60004
    jne fail
    ; Re-run the same loop after changing a live immediate.
    mov byte ptr ds:[delta],5
    call series
    cmp ax,56177
    jne fail
    cmp bx,34470
    jne fail
    mov ax,4c19h
    int 21h
fail:
    mov ax,4c01h
    int 21h
series:
    xor ax,ax
    mov bx,1
    mov cx,20001
sum_loop:
    add ax,bx
    db 83h,0c3h           ; ADD BX, signed byte
delta db 3
    dec cx
    jnz sum_loop
    ret
end start
