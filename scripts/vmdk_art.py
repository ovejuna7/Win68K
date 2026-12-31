"""Read only a standalone monolithic sparse VMDK with a FAT16 installation."""
from struct import unpack_from
from retail_art import require, span, word, longword, MAX


def installed_files(path):
    require(path.suffix.lower()=='.vmdk' and 512<=path.stat().st_size<=512*1024**2,
            'Expected standalone sparse VMDK up to 512 MiB')
    image=path.read_bytes()
    magic,ver,flags,capacity,grain,desc,nsec,entries,backup,gd,start=unpack_from('<IIIQQQQIQQQ',image)
    require(image[:4]==b'KDMV' and ver==1 and flags==3 and 0<grain<=4096 and
            0<entries<=4096 and 0<nsec<=128 and
            b'parentCID=ffffffff' in span(image,desc*512,nsec*512),
            'Expected independent, uncompressed VMDK with no parent')

    def sectors(lba,n=1):
        require(lba>=0 and n>=0 and lba+n<=capacity and n*512<=MAX,'Sector range')
        out=bytearray()
        while n:
            index,offset=divmod(lba,grain)
            count=min(n,grain-offset)
            table=longword(image,512*gd+4*(index//entries))
            block=longword(image,512*table+4*(index%entries)) if table else 0
            require(not block or block>=start,'Invalid grain')
            out.extend(span(image,512*(block+offset),512*count) if block else bytes(count*512))
            n-=count
            lba+=count
        return bytes(out)

    mbr=sectors(0)
    parts=[(longword(mbr,p+8),longword(mbr,p+12)) for p in range(446,510,16) if mbr[p+4] in (4,6,14)]
    require(mbr[510:]==bytes.fromhex('55aa') and len(parts)==1,'Expected a single FAT16 partition')
    base,length=parts[0]
    boot=sectors(base)
    spc=boot[13]
    reserved,nfat,nroot=word(boot,14),boot[16],word(boot,17)
    size=word(boot,22)
    require(word(boot,11)==512 and 0<spc<=128 and nfat==2 and 0<size<=256 and
            reserved and nroot and base+length<=capacity,'FAT16 geometry')
    fat=sectors(base+reserved,size)
    require(fat==sectors(base+reserved+size,size),'FAT mirrors differ')
    root=base+reserved+size*nfat
    first=root+(nroot+15)//16

    def chain(cluster):
        data=bytearray()
        seen=set()
        while cluster<0xfff8:
            require(2<=cluster<0xfff0 and cluster not in seen and len(data)+spc*512<=MAX and
                    first+(cluster-1)*spc<=base+length,'Invalid or oversized cluster chain')
            seen.add(cluster)
            data.extend(sectors(first+(cluster-2)*spc,spc))
            cluster=word(fat,cluster*2)
        return bytes(data)

    def directory(raw):
        result={}
        for i in range(0,len(raw),32):
            rec=raw[i:i+32]
            if not rec[0]:
                break
            if rec[0] in (229,46) or rec[11]&8:
                continue
            name=(rec[:8].rstrip()+b'.'+rec[8:11].rstrip()).rstrip(b'.').decode('cp437').upper()
            result[name]=word(rec,26),longword(rec,28),bool(rec[11]&16)
        return result

    dirs=directory(sectors(root,first-root))
    names=[key for key in ('WINDOWS','WIN311','WIN31') if key in dirs and dirs[key][2]]
    require(len(names)==1,'Select an installed Windows directory instead')
    files=directory(chain(dirs[names[0]][0]))
    if 'SYSTEM' in files and files['SYSTEM'][2]:
        files={**directory(chain(files['SYSTEM'][0])),**files}

    def read(name):
        if name in files:
            cluster,size,folder=files[name]
            require(not folder and 0<size<=MAX,'Bad Windows file')
            data=chain(cluster)
            require(size<=len(data)<size+spc*512,'Wrong FAT file size')
            return data[:size]
    return read
