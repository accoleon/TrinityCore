import ctypes,math
F=ctypes.c_float
L=ctypes.CDLL('/tmp/rb/w/nav/nav.so')
L.nav_load.argtypes=[ctypes.c_char_p,ctypes.c_int]; L.nav_floor.restype=F; L.nav_floor.argtypes=[F]*3; L.nav_path.restype=F; L.nav_path.argtypes=[F]*6+[ctypes.c_void_p,ctypes.c_void_p]
TILES=L.nav_load(b'/home/accoleon/wowmidnight/data/mmaps',2825)
def path(a,b,pts=False):
    if not pts: return L.nav_path(*a,*b,None,None)
    o=(F*60)(); n=ctypes.c_int(0); l=L.nav_path(*a,*b,o,ctypes.byref(n)); return l,[(o[i*3],o[i*3+1],o[i*3+2]) for i in range(n.value)]
floor=L.nav_floor
def usable(b,x,y):
    """EscapeSpotUsable's path part: (length or None, why)"""
    s=math.hypot(x-b[0],y-b[1]); lim=s*1.6+3; hi=floor(x,y,b[2]+min(s,12)+.5); lo=floor(x,y,b[2]+2)
    r=[]
    for z in dict.fromkeys((hi,lo)):
        if z<-9000: r.append('floor'); continue
        l=path(b,(x,y,z))
        if l<0: r.append('path'); continue
        if l>lim: r.append('long'); continue
        return l,''
    return None,r[-1] if r else 'floor'
def ranked(b,pools,clear=2.,reach=4.):
    ok=lambda x,y: all(math.hypot(x-px,y-py)>=reach+clear for px,py in pools)
    out=[]
    for r in range(3,34,3):
        for i in range(24):
            a=2*math.pi*i/24; x,y=b[0]+math.cos(a)*r,b[1]+math.sin(a)*r
            if not ok(x,y): continue
            cross=0
            for px,py in pools:
                if math.hypot(b[0]-px,b[1]-py)<=reach: continue
                sx,sy=x-b[0],y-b[1]; t=max(0,min(1,((px-b[0])*sx+(py-b[1])*sy)/(sx*sx+sy*sy)))
                if math.hypot(b[0]+t*sx-px,b[1]+t*sy-py)<reach: cross=1000
            out.append((cross+r,x,y,r))
    out.sort(key=lambda q:q[0]); return out
def spread(sp,apart,keep=0):
    a=sp[:keep];rest=[]
    for q in sp[keep:]: (a if all(math.hypot(q[1]-o[1],q[2]-o[2])>=apart for o in a) else rest).append(q)
    return a+rest
def ask(b,sp,n):
    why=[]
    for i,q in enumerate(sp[:n]):
        l,w=usable(b,q[1],q[2])
        if l is not None: return i+1,q,l,why
        why.append(w)
    return None,None,None,why
