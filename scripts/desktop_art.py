"""Win68K original monochrome resource compiler. No installed fonts or media.

The new glyphs, icons, card designs and splash in this file are offered under
the MIT license in scripts/ART-LICENSE.txt. Base capitals and digits use the project's
own 5x7 lettering. The outputs are byte streams for the target's blitters.
"""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]


def glyphs():
    source = (ROOT/'src/core/gdi.c').read_text(encoding='utf8')
    rows = source.split('letters[][7]={', 1)[1].split('};', 1)[0]
    shapes = [tuple(map(int, r.split(','))) for r in re.findall(r'\{([0-9,]+)\}', rows)]
    chars = dict(zip('0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ', shapes, strict=True))
    lower = [
        (0,0,14,1,15,17,15), (16,16,30,17,17,17,30), (0,0,15,16,16,16,15),
        (1,1,15,17,17,17,15), (0,0,14,17,31,16,14), (6,8,8,30,8,8,8),
        (0,0,15,17,17,17,15,1,14), (16,16,30,17,17,17,17), (4,0,12,4,4,4,14),
        (2,0,6,2,2,2,2,2,12), (16,16,18,20,24,20,18), (12,4,4,4,4,4,14),
        (0,0,26,21,21,21,21), (0,0,30,17,17,17,17), (0,0,14,17,17,17,14),
        (0,0,30,17,17,17,30,16,16), (0,0,15,17,17,17,15,1,1), (0,0,22,25,16,16,16),
        (0,0,15,16,14,1,30), (8,8,30,8,8,8,6), (0,0,17,17,17,17,15),
        (0,0,17,17,17,10,4), (0,0,17,17,21,21,10), (0,0,17,10,4,10,17),
        (0,0,17,17,17,17,15,1,14), (0,0,31,2,4,8,31)]
    chars.update(zip('abcdefghijklmnopqrstuvwxyz', lower, strict=True))
    chars.update({
        ' ': (0,), '!': (4,4,4,4,4,0,4), '"': (10,10,10), '#': (10,10,31,10,31,10,10),
        '$': (4,15,20,14,5,30,4), '%': (25,25,2,4,8,19,19), '&': (12,18,20,8,21,18,13),
        "'": (4,4,8), '(': (2,4,8,8,8,4,2), ')': (8,4,2,2,2,4,8), '*': (0,21,14,31,14,21),
        '+': (0,4,4,31,4,4), ',': (0,0,0,0,0,6,6,4,8), '-': (0,0,0,31), '.': (0,0,0,0,0,6,6),
        '/': (1,1,2,4,8,16,16), ':': (0,6,6,0,6,6), ';': (0,6,6,0,6,6,4,8),
        '<': (1,2,4,8,4,2,1), '=': (0,0,31,0,31), '>': (16,8,4,2,4,8,16),
        '?': (14,17,1,2,4,0,4), '@': (14,17,23,21,23,16,14), '[': (14,8,8,8,8,8,14),
        '\\': (16,16,8,4,2,1,1), ']': (14,2,2,2,2,2,14), '^': (4,10,17),
        '_': (0,0,0,0,0,0,0,31), chr(96): (8,4,2), '{': (3,4,4,8,4,4,3),
        '|': (4,4,4,4,4,4,4), '}': (24,4,4,2,4,4,24), '~': (0,0,9,22)})
    return chars


TYPE = glyphs()


class Plane:
    def __init__(self, w, h, paper=0):
        self.w, self.h = w, h
        self.rows = [bytearray([paper])*w for _ in range(h)]

    def fill(self, x, y, w, h, color=1):
        assert x >= 0 and y >= 0 and x+w <= self.w and y+h <= self.h
        for row in self.rows[y:y+h]:
            row[x:x+w] = bytes([color])*w

    def frame(self, x, y, w, h, color=1, inside=0):
        self.fill(x,y,w,h,color)
        self.fill(x+1,y+1,w-2,h-2,inside)

    def label(self, x, y, s, scale=1, color=1):
        for c in s:
            for j, row in enumerate(TYPE[c]):
                for i in range(5):
                    if row & (16 >> i):
                        self.fill(x+i*scale,y+j*scale,scale,scale,color)
            x += scale*6

    def pack(self, value=1):
        stride = (self.w+7)//8
        out = bytearray(self.h*stride)
        for j, row in enumerate(self.rows):
            for i, v in enumerate(row):
                if v == value:
                    out[j*stride+i//8] |= 128 >> (i%8)
        return bytes(out)


def font(style):
    result = bytearray()
    for code in range(32,128):
        c = chr(code) if code != 127 else '?'
        p = Plane(16,16)
        fixed, bold = style == 'fixed', style == 'title'
        rows = TYPE[c]
        bits = [x for x in range(5) if any(n & (16 >> x) for n in rows)]
        left = 0 if fixed or not bits else min(bits)
        width = 8 if fixed else (max(bits)-left+2+bold if bits else 4)
        for j, n in enumerate(rows):
            y = 2+j
            if fixed or bold:
                y += min(3,(j+1)//2)
            for i in range(left,5):
                if n & (16 >> i):
                    p.fill(i-left+fixed,y,1+bold,1+(j in (0,2,4) and (bold or fixed)))
        result.append(width)
        result.extend(p.pack())
    return result


def icon(k):
    p = Plane(32,32,2)  # 2 is transparent
    f, r = p.fill, p.frame
    if k == 0:  # file drawer
        r(3,5,26,23)
        for y in (7,17):
            r(5,y,22,9)
            f(11,y+2,10,1)
            f(13,y+5,6,2)
        f(29,7,2,22); f(5,28,26,2)
    elif k == 1:
        r(2,5,27,22); f(29,7,2,22); f(4,27,26,2)
        for x,y in ((7,12),(15,19),(23,10)):
            f(x,8,1,16); r(x-3,y,7,4)
    elif k == 2:
        r(1,4,30,22); f(3,6,26,17)
        p.label(6,9,'>_',1,0); f(6,26,20,2); f(4,28,24,1)
    elif k == 3:
        r(5,4,22,25); f(27,6,2,25); f(7,29,21,2)
        for x in range(8,26,4): f(x,2,2,6)
        for y in range(11,26,3): f(9,y,11+y%5,1)
    elif k == 4:
        r(2,5,28,22); f(3,6,26,4); r(5,12,22,12)
        p.label(8,14,'123')
    elif k == 5:
        r(2,6,13,8); r(2,10,27,18); f(4,10,9,1,0)
        for y in range(13,26):
            x = (26-y)//4
            f(2+x,y,26,1); f(3+x,y,24,1,0)
        f(5,13,26,1); f(7,16,20,1)
        f(2,26,26,1)
    elif k == 6:
        for x,y in ((9,3),(6,7),(3,11)):
            r(x,y,21,18); f(x+1,y+1,19,3)
        p.label(8,18,'68')
    elif k == 7:
        r(6,1,12,6); f(6,3,9,5,2); f(6,2,1,6)
        r(7,7,17,22); r(5,10,21,16)
        f(8,9,15,17,0); f(5,16,21,1); f(15,8,1,8)
    elif k == 8:
        for i in range(3):
            x,y=1+7*i,3+3*i
            r(x,y,16,21)
            p.label(x+3,y+2,'JQK'[i])
            pip(p,x+8,y+14,i,1)
    elif k == 9:
        r(6,2,20,28); r(8,4,16,7); f(17,7,5,2)
        for x in (9,14,19):
            for y in range(13,27,4): f(x,y,4,3)
    return p.pack(2)+p.pack(0)


def control(k):
    p = Plane(64,16)
    if k == 3:
        p.frame(3,6,11,4)
    else:
        for i in range(5):
            if k != 0: p.fill(8-i, (2 if k == 2 else 5)+i,1+2*i,1)
            if k != 1: p.fill(8-i, (13 if k == 2 else 10)-i,1+2*i,1)
    return p.pack(0)


def desktop():
    p = Plane(208,46)
    for i in range(13):
        x = i*16
        if i < 5:
            p.frame(x+3,1,10,14)
            for y in range(4,13,3): p.fill(x+5,y,6,1)
            if i: p.frame(x+6,6,9,8)
        else:
            p.frame(x+1,3,7,8); p.frame(x+1,5,14,9)
            if i%3: p.fill(x+5,9,6,1)
            if i%3 == 2: p.fill(x+8,7,1,5)
    for y in range(16):
        p.rows[16+y][:] = bytes(1-v for v in p.rows[y])
    for x in (0,27,54):
        p.frame(x+2,34,23,10)
        p.fill(x+4,36,19,1)
        p.fill(x+6,39,12,2)
        p.fill(x+21,40,2,2)
    out = p.pack()+font('fixed')
    for k in range(5):
        p = Plane(16,12)
        if k == 0:
            p.fill(2,5,13,1)
            for i in range(5):
                p.fill(2+i,5-i,1,1); p.fill(2+i,5+i,1,1)
        elif k == 1:
            p.fill(7,1,8,1)
            for i in range(5):
                p.fill(2+i//2,6+i,1,1); p.fill(7-i//2,2+i*2,1,2)
        elif k == 2:
            p.label(0,0,'1'); p.label(10,4,'x')
            for i in range(10): p.fill(12-i,1+i,1,1)
        elif k == 3:
            p.label(2,4,'x'); p.label(8,0,'2')
        else:
            p.fill(1,3,14,2); p.fill(4,5,2,6); p.fill(10,5,2,6)
        out += p.pack()
    return out


def splash():
    p = Plane(512,342)
    p.frame(92,103,328,136)
    p.fill(420,108,5,136); p.fill(97,239,328,5)
    p.frame(96,107,320,128)
    for y in range(111,131,3): p.fill(100,y,312,1)
    p.frame(104,113,12,12)
    p.label(134,145,'Win68K',7)
    p.fill(128,206,256,1)
    p.label(154,215,'M A C I N T O S H   /   6 8 0 3 0')
    return p.pack()


SUITS = [(28,62,28,107,127,107,8,28), (8,20,34,65,65,34,20,8),
         (54,73,65,65,34,20,8,0), (8,28,62,127,127,107,8,28)]


def pip(p,x,y,s,scale):
    for j,row in enumerate(SUITS[s]):
        for i in range(7):
            if row & (64 >> i):
                p.fill(x+(i-3)*scale,y+(j-4)*scale,scale,scale)


def card(k):
    p = Plane(72,96)
    p.frame(0,0,71,96)
    for y in (0,95):
        for x in (1,69): p.fill(x,1 if not y else 94,1,1)
    if k < 52:
        s,rank = divmod(k,13)
        title = ('10' if rank==9 else 'A23456789TJQK'[rank])
        p.label(2 if rank==9 else 5,5,title)
        pip(p,7,21,s,1)
        for j in range(30):
            for i in range(1,14): p.rows[95-j][70-i]=p.rows[j][i]
        if rank >= 10:
            p.frame(15,13,41,70)
            p.frame(17,15,37,66)
            for j in (18,71):
                for i in range(5): p.fill(21+6*i,j,5,5 if i%2 else 7)
            p.label(23,30,title,5)
        elif rank == 0:
            pip(p,34,48,s,5)
        else:
            count = rank+1
            pair = count//2
            for i in range(pair):
                y = 48 if pair==1 else 13+70*i//(pair-1)
                for x in (21,48): pip(p,x,y,s,1 if pair==5 else 2)
            if count%2: pip(p,35,48,s,1)
    elif k < 64:
        p.frame(3,3,65,90)
        n=k-52
        for j in range(6,90):
            for i in range(6,65):
                u,v=abs(i-35),abs(j*2-95)//2
                if (u+(v if n%2 else 2*v))%(4+n//2)<2: p.rows[j][i]=1
        p.frame(21,33,29,30)
        pip(p,34,48,n%4,3)
    elif k == 64:
        p.frame(4,4,63,88)
        pip(p,34,48,1,3)
    elif k == 65:
        p.frame(20,33,31,30); p.fill(18,42,6,8,0)
        for j in range(6): p.fill(15+j,43-j,11-2*j,1)
    else:
        p.label(23,30,'X',5)
    return p.pack()


def resources():
    icons = [icon(k) for k in range(10)]
    # The default pointer uses the project's built-in arrow in display.c.
    pm = bytearray(b'PM31'+bytes(12)+font('title')+font('small'))
    pm += b''.join(icons[:8])+b''.join(control(k) for k in range(4))
    pm += bytes(256)+b''.join(icons[8:])
    assert len(pm)==9680
    pm = pm.ljust(10240,b'\0')+splash()+bytes(640)
    return pm, desktop(), b''.join(card(k) for k in range(67))
