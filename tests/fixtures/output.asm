.8086
.model tiny
.code
org 100h
start:
    mov dx,offset path
    xor cx,cx
    mov ah,3ch
    int 21h
    jc fail
    mov bx,ax
    mov dx,offset message
    mov cx,4
    mov ah,40h
    int 21h
    jc fail
    mov ah,3eh
    int 21h
    jc fail
    mov dx,offset path
    mov ax,3d00h
    int 21h
    jc fail
    mov bx,ax
    mov dx,offset data_in
    mov cx,5
    mov ah,3fh
    int 21h
    jc fail
    cmp ax,4
    jne fail
    cmp word ptr data_in,414fh
    jne fail
    cmp word ptr data_in+2,214bh
    jne fail
    mov ax,4c0ch
    int 21h
fail:
    mov ax,4c01h
    int 21h
path db 'B:\M7WRITE.TXT',0
message db 'OAK!'
data_in db 5 dup(0)
end start
