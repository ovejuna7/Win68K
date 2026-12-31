; Optional reference PC only. Read one small MZ from sector 2 of a scratch
; floppy. Leave the PC BIOS in charge of video, keyboard and timer.
.8086
.model tiny
.code
org 100h
start:
    cli
    xor ax,ax
    mov ss,ax
    mov sp,7c00h
    mov ds,ax
    mov word ptr ds:[84h],offset dos+7b00h
    mov word ptr ds:[86h],ax
    sti
    mov ax,1010h
    mov es,ax
    xor bx,bx
    mov ax,211h
    mov cx,2
    xor dh,dh
    int 13h
    jc failed
    mov ax,es
    mov ds,ax
    cmp word ptr ds:[0],5a4dh
    jne failed
    mov bx,ds:[18h]
    mov cx,ds:[6]
    add ax,ds:[8]
    mov di,ax
    jcxz ready
fix:
    mov si,[bx]
    mov ax,[bx+2]
    add ax,di
    mov es,ax
    add es:[si],di
    add bx,4
    loop fix
ready:
    mov ax,di
    sub ax,10h
    mov es,ax
    mov bx,ds:[0eh]
    add bx,di
    mov cx,ds:[10h]
    mov dx,ds:[16h]
    add dx,di
    mov si,ds:[14h]
    cli
    mov ss,bx
    mov sp,cx
    sti
    push dx
    push si
    mov ds,ax
    mov word ptr ds:[2],6000h
    mov word ptr ds:[2ch],0ff0h
    xor ax,ax
    retf
dos:
    cmp ah,30h
    jne clock
    mov ax,5
    iret
clock:
    cmp ah,2ch
    jne quit
    xor cx,cx
    xor dx,dx
    iret
quit:
    cmp ah,4ch
    je failed
    push bp
    mov bp,sp
    or word ptr [bp+6],1
    pop bp
    mov ax,1
    iret
failed:
    cli
    hlt
    jmp failed
org 2feh
dw 0aa55h
end start
