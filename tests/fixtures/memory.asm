.8086
.model tiny
.code
org 100h
start:
    int 12h
    mov si,ax
    xor bx,bx
    mov es,bx
    cmp es:[413h],ax
    jne fail
    mov cl,6
    shl ax,cl
    cmp word ptr ds:[2],ax
    jne fail
    mov di,ax
    push ds
    pop es
    mov bx,1000h
    mov ah,4ah
    int 21h
    jc fail
    mov bx,di
    sub bx,2000h
    mov ah,48h
    int 21h
    jc fail
    cmp ax,2000h
    jne fail
    dec di
    mov es,di
    mov byte ptr es:[15],0a5h
    cmp byte ptr es:[15],0a5h
    jne fail
    cmp si,384
    je small_ok
    cmp si,640
    jne fail
    mov ax,4c40h
    int 21h
small_ok:
    mov ax,4c26h
    int 21h
fail:
    mov ax,4c01h
    int 21h
end start
