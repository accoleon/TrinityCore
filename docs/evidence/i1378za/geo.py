import struct,sys,math,pickle,os
from array import array
sys.path.insert(0,'/home/accoleon/wowmidnight/dev-tools/nav-links')
from navlinks import mesh as M
MAPS='/home/accoleon/wowmidnight/data/maps'; G=533.3333333
class Grid:
    def __init__(s,p):
        b=open(p,'rb').read(); h=struct.unpack_from('<4s10I',b,0)
        _,_,_,ao,_,ho,_,lo,_,hol,hsz=h
        s.V9=None; s.hole=b[hol:hol+2048] if hsz else None; s.liq=None; s.areas=None
        if ao:
            fl,ga=struct.unpack_from('<HH',b,ao+4); s.ga=ga
            if not fl&1: s.areas=struct.unpack_from('<256H',b,ao+8)
        m,fl,gh,gmax=struct.unpack_from('<4sIff',b,ho); o=ho+16; s.gh=gh
        if not fl&1:
            if fl&2: t,n,k='H',2,(gmax-gh)/65535
            elif fl&4: t,n,k='B',1,(gmax-gh)/255
            else: t,n,k='f',4,None
            v9=struct.unpack_from('<%d%s'%(129*129,t),b,o); v8=struct.unpack_from('<%d%s'%(128*128,t),b,o+129*129*n)
            if k is not None: v9=[gh+v*k for v in v9]; v8=[gh+v*k for v in v8]
            s.V9,s.V8=v9,v8
        if lo:
            m,f1,f2,lt,ox,oy,w,hh,lvl=struct.unpack_from('<4sBBHBBBBf',b,lo); o=lo+16
            ent=fla=None
            if not f1&1: ent=struct.unpack_from('<256H',b,o); fla=b[o+512:o+768]; o+=768
            hm=None
            if not f1&2: hm=struct.unpack_from('<%df'%(w*hh),b,o)
            s.liq=(f2,lt,ox,oy,w,hh,lvl,ent,fla,hm)
    def height(s,x,y):
        x=128*(32-x/G); y=128*(32-y/G); xi=int(x); yi=int(y); x-=xi; y-=yi; xi&=127; yi&=127
        if s.V9 is None: return s.gh
        if s.hole:
            r,c=xi//8,yi//8; hr,hc=xi%8,yi%8
            if s.hole[r*16*8+c*8+hr]&(1<<hc): return None
        V9,V8=s.V9,s.V8
        h1=V9[xi*129+yi]; h2=V9[(xi+1)*129+yi]; h3=V9[xi*129+yi+1]; h4=V9[(xi+1)*129+yi+1]; h5=2*V8[xi*128+yi]
        if x+y<1:
            if x>y: a,b_,c=h2-h1,h5-h1-h2,h1
            else: a,b_,c=h5-h1-h3,h3-h1,h1
        else:
            if x>y: a,b_,c=h2+h4-h5,h4-h2,h5-h4
            else: a,b_,c=h4-h3,h3+h4-h5,h5-h4
        return a*x+b_*y+c
    def liquid(s,x,y):
        if not s.liq: return None
        f2,lt,ox,oy,w,hh,lvl,ent,fla,hm=s.liq
        cx=128*(32-x/G); cy=128*(32-y/G); xi=int(cx)&127; yi=int(cy)&127
        t=fla[(xi>>3)*16+(yi>>3)] if fla else f2
        if not t: return None
        lx=xi-oy; ly=yi-ox
        if lx<0 or lx>=hh or ly<0 or ly>=w: return None
        return (hm[lx*w+ly] if hm else lvl, t)
    def liquid_id(s,x,y):
        f2,lt,ox,oy,w,hh,lvl,ent,fla,hm=s.liq
        xi=int(128*(32-x/G))&127; yi=int(128*(32-y/G))&127
        return ent[(xi>>3)*16+(yi>>3)] if ent else lt
    def area(s,x,y):
        if not s.areas: return s.ga
        return s.areas[(int(16*(32-x/G))&15)*16+(int(16*(32-y/G))&15)]
_g={}
def grid(x,y):
    k=(int(32-x/G),int(32-y/G))
    if k not in _g:
        p='%s/0000_%02d_%02d.map'%(MAPS,*k)
        _g[k]=Grid(p) if os.path.exists(p) else None
    return _g[k]
def terrain(x,y): g=grid(x,y); return g.height(x,y) if g else None
def liquid(x,y): g=grid(x,y); return g.liquid(x,y) if g else None
def liquid_id(x,y): return grid(x,y).liquid_id(x,y)
def area(x,y): g=grid(x,y); return g.area(x,y) if g else 0
mm=M.MapMesh('/home/accoleon/wowmidnight/data/mmaps',0)
_c={}
def cells(tile):
    k=(tile.ref.x,tile.ref.y)
    if k not in _c:
        d={}
        for i,(vs,n,a,t) in enumerate(tile.polys):
            if t!=0 or len(vs)<3: continue
            pts=[tile.verts[v] for v in vs]
            for cx in range(int(min(p[0] for p in pts)//8),int(max(p[0] for p in pts)//8)+1):
                for cz in range(int(min(p[2] for p in pts)//8),int(max(p[2] for p in pts)//8)+1):
                    d.setdefault((cx,cz),[]).append((i,pts,a))
        _c[k]=d
    return _c[k]
def layers(x,y):
    """[(height, navarea, (tx,ty), poly)] of the walkable surfaces at x,y, high to low"""
    r=M.world_to_recast((x,y,0)); out=[]
    for ref in mm.tiles_for_point(r):
        t=mm.tile(ref.x,ref.y)
        if not t: continue
        for i,pts,a in cells(t).get((int(r[0]//8),int(r[2]//8)),()):
            if M._point_in_poly(r[0],r[2],pts):
                h=M._surface_height(r[0],r[2],pts)
                if h is None: h=sum(p[1] for p in pts)/len(pts)
                out.append((h,a,(ref.x,ref.y),i))
    return sorted(out,reverse=True)
