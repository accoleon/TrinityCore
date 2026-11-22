import struct, math, sys
exec(open('/tmp/rawmodel.py').read())
mid=0.5*64*533.33333333
Bd='/home/accoleon/wowmidnight/stacks/active/slice-i1160/vmaps-work/ex1/Buildings/'
want=sys.argv[1]
fb=open(Bd+'dir_bin/0033','rb').read(); o=0
while o < len(fb):
    fl, adt, uid = struct.unpack_from('<BBI', fb, o); o+=6
    ps=struct.unpack_from('<3f', fb, o); o+=12
    rt=struct.unpack_from('<3f', fb, o); o+=12
    sc,=struct.unpack_from('<f', fb, o); o+=4
    if fl & 1: o+=24
    nn,=struct.unpack_from('<I', fb, o); o+=4
    nm=fb[o:o+nn].decode(); o+=nn
    if nm!=want: continue
    wx,wy=mid-ps[0],mid-ps[1]
    if not (-200<wx<-140 and 2150<wy<2200): continue
    mf, gs = read_raw(Bd+nm)
    RR=rotZYX(math.radians(rt[1]),math.radians(rt[0]),math.radians(rt[2]))
    (mogp,gid,bb,ix,vs)=gs[0]
    W=[]
    for v in vs:
        p=[sum(RR[i][k]*v[k]*sc for k in range(3))+ps[i] for i in range(3)]
        W.append((mid-p[0], mid-p[1], p[2]))
    zs=[w[2] for w in W]
    up=dn=st=0
    for t in range(0,len(ix),3):
        a,b,c=W[ix[t]],W[ix[t+1]],W[ix[t+2]]
        u=[b[k]-a[k] for k in range(3)]; w=[c[k]-a[k] for k in range(3)]
        n=(u[1]*w[2]-u[2]*w[1], u[2]*w[0]-u[0]*w[2], u[0]*w[1]-u[1]*w[0]); L=math.sqrt(sum(x*x for x in n)) or 1
        ang=math.degrees(math.acos(min(1,abs(n[2])/L)))
        if ang<56:
            if n[2]>0: up+=1
            else: dn+=1
        else: st+=1
    print(nm, uid, f"pos=({wx:.1f},{wy:.1f},{ps[2]:.1f}) rot={tuple(round(r,1) for r in rt)} scale={sc:.2f} verts={len(vs)} tris={len(ix)//3} z={min(zs):.1f}..{max(zs):.1f} x={min(w[0] for w in W):.1f}..{max(w[0] for w in W):.1f} y={min(w[1] for w in W):.1f}..{max(w[1] for w in W):.1f} gentle_up={up} gentle_down={dn} steep={st}")
