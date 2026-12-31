; Independent small-model file reader. Link with Open Watcom's DOS linker.
.8086
.model small
.stack 400h
.data
path db 'SPLIT.TXT',0
buf db 16 dup (?)
.code
start:
    mov ax,@data
    mov ds,ax
    mov dx,offset path
    mov ax,3d00h
    int 21h
    jc fail
    mov bx,ax
    mov ax,4200h
    xor cx,cx
    mov dx,507
    int 21h
    jc fail
    mov dx,offset buf
    mov cx,16
    mov ah,3fh
    int 21h
    jc fail
    cmp ax,12
    jne fail
    mov ah,3eh
    int 21h
    jc fail
    mov ah,40h
    mov bx,1
    mov cx,12
    int 21h
    jc fail
    mov ax,4c07h
    int 21h
fail:
    mov ax,4c01h
    int 21h
end start
