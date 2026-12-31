; No-data DLL. Invoke the supplied far Pascal callback on the guest stack.
.286
.model large
.code
public TWICE
TWICE proc far
    push bp
    mov bp,sp
    push word ptr [bp+10]
    call dword ptr [bp+6]
    add ax,ax
    pop bp
    retf 6
TWICE endp
end
