.8086
.model tiny
.code
org 100h
start:
    mov ax,3
    int 10h
    mov ax,0b800h
    mov es,ax
    mov di,326
    mov si,offset message
    mov ah,0fh
chars:
    lodsb
    or al,al
    jz timed
    stosw
    jmp chars
timed:
    xor ah,ah
    int 1ah
    mov bx,dx
again:
    xor ah,ah
    int 1ah
    sub dx,bx
    cmp dx,18
    jb again
    mov ax,0e54h
    int 10h
    xor ah,ah
    int 16h
    mov ax,4
    int 10h
    xor di,di
    mov ax,1b1bh
    mov cx,8192
    rep stosw
    mov ax,0
    int 33h
    mov ax,1
    int 33h
    mov al,0b6h
    out 43h,al
    mov ax,2712
    out 42h,al
    mov al,ah
    out 42h,al
    mov al,3
    out 61h,al
mouse:
    mov ax,3
    int 33h
    test bx,1
    jz mouse
    mov al,0
    out 61h,al
    mov ax,2
    int 33h
    mov dx,3d9h
    mov al,10h
    out dx,al
    xor ah,ah
    int 16h
    mov ax,6
    int 10h
    mov byte ptr es:[0],80h
    mov byte ptr es:[16191],1
    xor ah,ah
    int 16h
    mov dx,3bfh
    mov al,3
    out dx,al
    mov dx,3b8h
    mov al,0ah
    out dx,al
    mov ax,0b000h
    mov es,ax
    xor di,di
    mov cx,4
bank:
    push cx
    push di
    mov cx,87
row:
    mov word ptr es:[di],0ffffh
    mov word ptr es:[di+88],0ffffh
    mov word ptr es:[di+44],0ffffh
    mov word ptr es:[di+32768+22],0ffffh
    mov word ptr es:[di+32768+66],0ffffh
    add di,90
    loop row
    pop di
    mov cx,45
    mov ax,0ffffh
    rep stosw
    add di,8102
    pop cx
    loop bank
    mov byte ptr es:[32405],1
    xor ah,ah
    int 16h
    mov dx,3b8h
    mov al,8ah
    out dx,al
    xor ah,ah
    int 16h
    mov ax,4c33h
    int 21h
message db 'PC TEXT / CLOCK / KEYBOARD',0
end start
