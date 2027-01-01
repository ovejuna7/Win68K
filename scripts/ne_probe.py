"""Small generated loader exercise, separate from the unchanged programs."""
import struct

def module():
    b=bytearray(70032)
    def w(i,n): struct.pack_into('<H',b,i,n)
    b[0:2]=b'MZ'
    w(2,128);w(4,1);w(8,4);w(60,128)
    h=128
    b[h:h+2]=b'NE'
    for i,v in [(4,167),(6,1),(12,2),(14,6),(16,2048),(18,1024),(22,1),(26,6),
                (28,6),(30,1),(34,64),(36,112),(38,136),(40,140),(42,142),(50,1),(54,2)]:
        w(h+i,v)
    for i in range(6):
        w(h+64+i*8,256+i*16);w(h+66+i*8,16)
        w(h+68+i*8,256 if not i else 1 if i==5 else 0)
        w(h+70+i*8,32)
    w(h+112,1);w(h+114,0x800a);w(h+116,1)
    w(h+122,35000);w(h+124,16);w(h+128,0x8007)
    b[h+142:h+153]=b'\x0aKERNEL.DLL'
    b[h+153:h+164]=b'\x0aGETVERSION'
    b[512:528]=bytes.fromhex('9a ffff 0000 3d 030a 7502 b02a b44c cd21')
    struct.pack_into('<HBBHHH',b,528,1,3,2,1,1,11)
    b[70000:70005]=b'DATA!'
    return b

def linked(ordinal=0,large=False):
    # Call an external far function that itself calls back to offset 16.
    b=module()[:740]
    h=128
    def w(i,n): struct.pack_into('<H',b,h+i,n)
    w(36,136)
    w(66,28)
    w(72,280)
    b[h+142:h+153]=b'\x04MATH\x05TWICE'
    b[512:540]=bytes.fromhex('6a14 0e 681000 9a ffff 0000 b44c cd21 90 55 89e5 8b4606 40 5d ca0200 90')
    struct.pack_into('<HBBHHH',b,540,1,3,1 if ordinal else 2,7,1,ordinal or 5)
    if large:
        for i in range(5): w(70+8*i,0)
    return b


def split_library(init_ok=True, target=2):
    """Two code segments and a DGROUP. Entry in segment two, export in one."""
    b=bytearray(592)
    def word(i,v):struct.pack_into('<H',b,128+i,v)
    b[:2]=b'MZ'
    struct.pack_into('<I',b,60,128)
    b[128:130]=b'NE'
    for offset,value in [(4,120),(6,8),(12,0x8001),(14,3),(16,256),(22,2),
                         (28,3),(32,1),(34,64),(36,88),(38,90),(40,112),
                         (42,112),(44,400),(50,1),(54,2)]:
        word(offset,value)
    # RETF 6 ends in a zero operand omitted from the file span.
    # The next byte in the file is deliberately nonzero and inaccessible.
    for i,row in enumerate([(256,5,0x100,5),(272,17,0,19),(288,16,1,32)]):
        struct.pack_into('<4H',b,192+i*8,*row)
    b[218:227]=b'\x05TWICE\x07\0\0'
    b[248:256]=bytes([6,0,1,1,1,0,0,0])
    # A far jump relocated to the callback routine in the second segment.
    b[512:517]=bytes.fromhex('ea ffff 0000')
    struct.pack_into('<HBBHHH',b,517,1,3,0,1,target,4)
    b[544:548]=bytes([0xb8,int(init_ok),0,0xcb])
    code=bytes.fromhex('55 89e5 ff760a ff5e06 01c0 5d ca0600 90')
    b[548:548+len(code)]=code
    b[544+17]=0xff
    return bytes(b)
