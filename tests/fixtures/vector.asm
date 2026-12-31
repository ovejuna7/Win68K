.8086
.model tiny
.code
org 100h
start:
    mov ax,7fffh
    add ax,1
    jno failed
    jc failed
    mov ax,0ffffh
    add ax,1
    jnc failed
    jo failed
    jne failed
    cmp ax,-1
    jle failed
    mov ax,1234h
    push ax
    mov ax,5678h
    push ax
    pop bx
    pop ax
    cmp bx,5678h
    jne failed
    cmp ax,1234h
    jne failed
    mov si,offset sample+3
    mov di,offset dest+3
    mov cx,4
    std
    rep movsb
    cld
    rep movsb
    cmp word ptr dest,2211h
    jne failed
    cmp word ptr dest+2,4433h
    jne failed
    xor ax,ax
    mov es,ax
    mov word ptr es:[180h],offset handler
    mov es:[182h],cs
    int 60h
    cmp ax,5555h
    jne failed
    mov ax,0ffffh
    mov es,ax
    mov word ptr es:[21h],1234h
    xor ax,ax
    mov es,ax
    cmp word ptr es:[11h],1234h
    jne failed
    mov ax,4c63h
    int 21h
failed:
    mov ax,4c01h
    int 21h
handler:
    mov ax,5555h
    iret
sample db 11h,22h,33h,44h
dest db 4 dup(0)
end start
