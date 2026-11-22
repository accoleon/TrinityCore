import struct, sys
f=open(sys.argv[1],'rb').read(); o=0; out=[]
while o < len(f):
    flags, adt, uid = struct.unpack_from('<BBI', f, o); o+=6
    pos=struct.unpack_from('<3f', f, o); o+=12
    rot=struct.unpack_from('<3f', f, o); o+=12
    scale,=struct.unpack_from('<f', f, o); o+=4
    bound=None
    if flags & 1:
        bound=struct.unpack_from('<6f', f, o); o+=24
    n,=struct.unpack_from('<I', f, o); o+=4
    name=f[o:o+n].decode(); o+=n
    out.append((flags,adt,uid,pos,rot,scale,bound,name))
print(len(out))
for r in out:
    if r[6]: print('WMO', r[0], r[2], [round(x,1) for x in r[3]], [round(x,1) for x in r[4]], r[5], [round(x,1) for x in r[6]], r[7])
mid=0.5*64*533.33333333
px,py,pz=float(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4])
ix,iy=mid-px,mid-py
print("internal", ix, iy, pz)
seen=set()
for r in out:
    b=r[6]
    if b and b[0]-1<=ix<=b[3]+1 and b[1]-1<=iy<=b[4]+1 and b[2]-1<=pz<=b[5]+1 and (r[2],r[7]) not in seen:
        seen.add((r[2],r[7])); print('HIT', r)
# M2s (no bound): within 30 yd
for r in out:
    if not r[6]:
        dx=r[3][0]-ix; dy=r[3][2]-iy if False else r[3][1]-iy
        if abs(r[3][0]-ix)<25 and abs(r[3][1]-iy)<25 and abs(r[3][2]-pz)<25: print('M2near', r)
