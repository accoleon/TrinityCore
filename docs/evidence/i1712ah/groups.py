import struct
b=open('/home/accoleon/wowmidnight/data/vmaps/FILE006F31BB.xxx.vmo','rb').read()
# walk groups
i=b.find(b'GMOD'); cnt=struct.unpack_from('<I',b,i+4)[0]; p=i+8
print('groups',cnt)
def tri_hit(verts,tris,x,y):
    hits=[]
    for (a,b_,c) in tris:
        A,B,C=verts[a],verts[b_],verts[c]
        d=(B[1]-C[1])*(A[0]-C[0])+(C[0]-B[0])*(A[1]-C[1])
        if abs(d)<1e-9: continue
        l1=((B[1]-C[1])*(x-C[0])+(C[0]-B[0])*(y-C[1]))/d
        l2=((C[1]-A[1])*(x-C[0])+(A[0]-C[0])*(y-C[1]))/d
        l3=1-l1-l2
        if min(l1,l2,l3)>=-1e-6: hits.append(l1*A[2]+l2*B[2]+l3*C[2])
    return hits
pts={'bed-east':(690,-15),'centre-hole':(605,2),'arena-centre':(640,0),'platform':(678,0)}
for g in range(cnt):
    lo=struct.unpack_from('<3f',b,p); hi=struct.unpack_from('<3f',b,p+12); mf,gid=struct.unpack_from('<II',b,p+24); p+=32
    assert b[p:p+4]==b'VERT',(g,b[p:p+4]); sz,n=struct.unpack_from('<II',b,p+4); verts=[struct.unpack_from('<3f',b,p+12+12*k) for k in range(n)]; p+=8+sz
    if n==0:
        print(g,'empty group'); continue
    assert b[p:p+4]==b'TRIM'; sz,n=struct.unpack_from('<II',b,p+4); tris=[struct.unpack_from('<3I',b,p+12+12*k) for k in range(n)]; p+=8+sz
    assert b[p:p+4]==b'MBIH'; p+=4
    # BIH
    p+=24; ts=struct.unpack_from('<I',b,p)[0]; p+=4+4*ts; oc=struct.unpack_from('<I',b,p)[0]; p+=4+4*oc
    assert b[p:p+4]==b'LIQU'; sz=struct.unpack_from('<I',b,p+4)[0]; liq=None
    if sz: liq=struct.unpack_from('<IIfffI',b,p+8)
    p+=8+sz
    out=[]
    for nm,(wx,wy) in pts.items():
        lx,ly=-wx,-wy
        if lo[0]<=lx<=hi[0] and lo[1]<=ly<=hi[1]:
            h=tri_hit(verts,tris,lx,ly)
            out.append(f"{nm}:{sorted(round(z+500,1) for z in h)}")
    if out or (liq and liq[5]==1294 and liq[0]==71):
        print(g,'gid',gid,'mogp',hex(mf),'bound z',round(lo[2]+500,1),round(hi[2]+500,1),'xy',[round(-hi[0]),round(-lo[0])],[round(-hi[1]),round(-lo[1])],'liq',liq and (liq[0],liq[1],liq[5]),'|',' '.join(out))
