.8086
.model tiny
.code
org 100h
start:
    ; Exercise split REP STOSW and forward MOVSW with a one-word overlap.
    cld
    mov bp,4
again:
    mov di,200h
    mov ax,0a55ah
    mov cx,8192
    rep stosw
    mov si,200h
    mov di,202h
    mov cx,8192
    mov word ptr [si],1234h
    rep movsw
    cmp word ptr [di-2],1234h
    jne fail
    dec bp
    jnz again
    mov ax,4c09h
    int 21h
fail:
    mov ax,4c01h
    int 21h
end start
