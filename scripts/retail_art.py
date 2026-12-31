"""Owner-selected Windows 3.x NE data resources. No mounting or execution."""
from struct import unpack_from, pack
from sol_media import bitmap, monochrome

MAX = 4*1024*1024


def require(ok, why):
    if not ok:
        raise ValueError(why)


def span(buf, start, size):
    require(0 <= start <= len(buf) and 0 <= size <= len(buf)-start, 'Resource outside input')
    return buf[start:start+size]


def word(buf, start):
    return unpack_from('<H', span(buf,start,2))[0]


def longword(buf, start):
    return unpack_from('<I', span(buf,start,4))[0]


def ne_resources(b):
    require(b[:2]==b'MZ' and len(b)<=MAX, 'Expected small MZ/NE file')
    base=longword(b,60)
    require(span(b,base,2)==b'NE', 'Expected Windows 3.x NE format')
    start=base+word(b,base+36)
    end=base+word(b,base+38)
    table=span(b,start,end-start)
    if not table:
        return {}
    shift=word(table,0)
    require(shift<=16, 'Bad resource shift')
    result={}
    pos=2
    while word(table,pos):
        kind=word(table,pos)
        count=word(table,pos+2)
        pos+=8
        span(table,pos,count*12)
        for i in range(count):
            entry=pos+i*12
            rid=word(table,entry+6)
            if kind not in (0x8002,0x8003,0x8008) or not rid&32768:
                continue
            key=(kind&32767,rid&32767)
            off=word(table,entry)<<shift
            size=word(table,entry+2)<<shift
            require(key not in result and 0<size<=262144 and off>=end, f'Bad NE resource {key}')
            result[key]=span(b,off,size)
        pos+=count*12
    return result


def icon32(dib):
    if len(dib)<304 or unpack_from('<IiiHHI',dib)!=(40,32,64,1,1,0):
        return None
    if dib[40:48]!=bytes.fromhex('00000000ffffff00'):
        return None
    return b''.join(dib[i:i+4] for plane in (176,48) for i in range(plane+124,plane-1,-4))


def picture(dib, w, h):
    header=longword(dib,0)
    require(header in (12,40), 'DIB header')
    depth=word(dib,10 if header==12 else 14)
    require(depth in (1,4), 'DIB depth')
    palette=(3 if header==12 else 4)*(1<<depth)
    size=header+palette+((w*depth+31)//32)*4*h
    span(dib,0,size)
    require((unpack_from('<HH' if header==12 else '<ii',dib,4))==(w,h),'Wrong bitmap size')
    return bitmap(pack('<2sIII',b'BM',size+14,0,14+header+palette)+dib)


def overlay(source, defaults):
    from pm_resources import font
    if source.is_dir():
        files={}
        for folder in (source,source/'SYSTEM'):
            if folder.is_dir():
                for f in folder.iterdir():
                    if f.is_file():
                        files.setdefault(f.name.upper(),f)
        def read(name):
            if name in files:
                require(files[name].stat().st_size<=MAX,'Oversized resource file')
                return files[name].read_bytes()
    else:
        from vmdk_art import installed_files
        read=installed_files(source)
    pm, desk, cards=map(bytearray,defaults)
    imported=[]
    for file,slot in [('WINFILE.EXE',0),('CONTROL.EXE',1),('NOTEPAD.EXE',3),
                      ('PROGMAN.EXE',6),('MAIN.CPL',7),('SOL.EXE',8),('CALC.EXE',9)]:
        data=read(file)
        if data is None:
            continue
        res=ne_resources(data)
        # RT_ICON ids in the supported installation. Unsupported variants
        # leave the corresponding Win68K originals in place.
        targets={15:7} if file=='MAIN.CPL' else {1:slot}
        if file=='PROGMAN.EXE':
            targets.update({13:4,15:5,19:2})
        for resource,dest in targets.items():
            icon=icon32(res.get((3,resource),b''))
            if icon:
                pos=6352+256*dest if dest<8 else 9168+256*(dest-8)
                pm[pos:pos+256]=icon
                imported.append(f'{file} icon {resource}')
        if file=='WINFILE.EXE' and (2,100) in res:
            rows=picture(res[2,100],208,46)
            desk[:1196]=monochrome([[(255,255,255) if c==(0,0,255) else c for c in row]
                                    for row in rows],False)
            imported.append('file and drive sprites')
        if file=='SOL.EXE':
            ids=[*range(1,53),54,55,60,61,58,59,56,57,62,63,64,65,53,68,67]
            if all((2,i) in res for i in ids):
                for j,i in enumerate(ids):
                    rows=picture(res[2,i],71,96)
                    cards[864*j:864*(j+1)]=monochrome(rows,j<52)
                imported.append('67 card images')
    for file,height,buf,pos in [('VGASYS.FON',16,pm,16),('SSERIFE.FON',13,pm,3184),
                                ('VGAFIX.FON',15,desk,1196)]:
        data=read(file)
        if data is None:
            continue
        for (kind,index),fnt in ne_resources(data).items():
            if kind==8 and len(fnt)>118 and word(fnt,0)==512 and word(fnt,88)==height:
                raster=font(fnt)
                if file=='VGAFIX.FON':
                    require(set(raster[::33])=={8}, 'Expected 8-pixel fixed font')
                buf[pos:pos+3168]=raster
                imported.append(file)
                break
    require(imported, 'No supported Windows 3.1 resources found')
    print('Private overlay ('+str(len(imported))+'): '+', '.join(imported))
    print('Unselected assets retain the Win68K originals.')
    return pm,desk,cards
