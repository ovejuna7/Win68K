"""Strict comparisons in logical coordinates. No scaling or fitted thresholds."""
import re,sys,json
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from compare import require,srcbit
def raster(data,w,h,stride,depth,palette,bottom_up=False):
    require(depth in (1,8) and 0<w<=4096 and 0<h<=4096 and stride>=(w*depth+7)//8 and len(data)==stride*h,'geometry')
    require(len(palette)==1<<depth,'palette length')
    for rgb in palette:require(len(rgb)==3 and all(0<=x<=255 for x in rgb),'bad palette')
    def pixel(x,y):
        i=(h-1-y if bottom_up else y)*stride
        k=data[i+x] if depth==8 else (data[i+x//8]>>(7-x%8))&1
        return tuple(palette[k])
    return w,h,pixel
def ppm(data):
    m=re.match(rb'P6\s+(\d+)\s+(\d+)\s+255(?:\r\n|\n| )',data)
    require(m,'expected canonical P6')
    w,h=map(int,m.groups())
    require(0<w<=4096 and 0<h<=4096 and len(data)-m.end()==w*h*3,'PPM dimensions')
    def pixel(x,y):
        i=m.end()+3*(y*w+x)
        return tuple(data[i:i+3])
    return w,h,pixel
def capture(meta):
    info=json.loads(meta.read_text())
    data=(meta.parent/info['file']).read_bytes()
    image=ppm(data) if info['format']=='ppm' else raster(data,**info['geometry'])
    return image,tuple(info['origin'])
def strict(a,b,rect,oa=(0,0),ob=(0,0)):
    x,y,w,h=rect
    require(w>0 and h>0,'empty crop')
    for (iw,ih,_),(u,v) in ((a,oa),(b,ob)):
        require(0<=x+u<=iw-w and 0<=y+v<=ih-h,'crop outside frame')
    first=None;count=0;bounds=[x+w,y+h,x,y]
    for j in range(y,y+h):
        for i in range(x,x+w):
            left=a[2](i+oa[0],j+oa[1]);right=b[2](i+ob[0],j+ob[1])
            if left!=right:
                count+=1
                if first is None:first=(i,j,left,right)
                bounds=[min(i,bounds[0]),min(j,bounds[1]),max(i+1,bounds[2]),max(j+1,bounds[3])]
    return dict(first=first,different=count,bounds=bounds if count else None,area=w*h)
def visible(data,origin=(0,0)):
    actual=raster(data,512,342,64,1,[(255,)*3,(0,)*3])
    def want(x,y):
        for dx,dy in ((16,4),(13,20)):
            if dx<=x<dx+32 and dy<=y<dy+8:
                return (255 if srcbit(x-dx+8,y-dy+2) else 0,)*3
        return (255,)*3
    return strict((512,342,want),actual,(0,0,172,81),ob=origin)

def q007_pair(windows,target):
    # Created at (40,35), width 180 and height 105. Client insets on
    # these two pinned environments are (4,23) and (4,20) respectively.
    # Test the smaller common client with no resampling or search.
    win=ppm(windows)
    mac=raster(target,512,342,64,1,[(255,)*3,(0,)*3])
    return strict(win,mac,(0,0,172,78),(44,58),(44,55))
if __name__=='__main__':
    if len(sys.argv)==2:r=visible(Path(sys.argv[1]).read_bytes())
    else:
        a,oa=capture(Path(sys.argv[1]));b,ob=capture(Path(sys.argv[2]))
        r=strict(a,b,tuple(map(int,sys.argv[3:])),oa,ob)
    print(json.dumps(r));sys.exit(int(r['different']!=0))
