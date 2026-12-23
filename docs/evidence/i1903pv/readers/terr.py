import json,struct,subprocess,collections as C,os
W='/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2'
o=[l.split() for l in open('/home/accoleon/wowmidnight/stacks/active/i1903pv/build/pvprobe/out.txt')]
wm={}
for r in {l[5] for l in o if len(l)>5}:
    x=json.loads(subprocess.run([W,'--json','find','WMOAreaTable','--where','WmoID='+r],capture_output=True,text=True).stdout or '[]'); x=x if isinstance(x,list) else x['rows']
    for q in x: wm[(int(r),q['NameSetID'],q['WmoGroupID'])]=q
M='/home/accoleon/wowmidnight-runtime/data/maps/'; G={}
def grid(x,y):
    gx,gy=int(32-x/533.3333),int(32-y/533.3333)
    if (gx,gy) not in G: G[gx,gy]=open(M+'2825_%02d_%02d.map'%(gx,gy),'rb').read() if os.path.exists(M+'2825_%02d_%02d.map'%(gx,gy)) else None
    b=G[gx,gy]
    if not b: return 0
    h=struct.unpack('<4s10I',b[:44]); off=h[3]; fl,ga=struct.unpack('<HH',b[off+4:off+8])
    if fl&1: return ga
    lx=int(16*(32-x/533.3333))&15; ly=int(16*(32-y/533.3333))&15
    return struct.unpack('<H',b[off+8+2*(lx*16+ly):off+10+2*(lx*16+ly)])[0]
R=[]
for l in o:
    x,y,z=map(float,l[:3]); n=int(l[3]); f=float(l[4]); a=grid(x,y); outd=True; w=None
    if len(l)>5 and abs(z-f)<=2.5:
        r,ad,g=int(l[5]),int(l[6]),int(l[7]); fl=int(l[8],16); outd=bool(fl&8); q=wm.get((r,ad,g)) or wm.get((r,ad,-1)); w=(r,ad,g)
        if q:
            a=q['AreaTableID'] or a
            if q['Flags']&0x10: outd=True    # ForceOutdoors
            elif q['Flags']&0x20: outd=False
    R.append((x,y,z,n,outd,a or 16368,w))
json.dump(R,open('/tmp/pv/terr.json','w'))
c=C.Counter(); 
for r in R: c[(r[5],r[4])]+=r[3]
print('area, outdoors: recorded rows'); [print(k,v) for k,v in c.most_common()]
c=C.defaultdict(list)
for r in R:
    if not r[4] or r[5] in(16640,16368): c[(r[5],r[4],r[6])].append(r)
for k,v in sorted(c.items(),key=lambda k:-sum(r[3] for r in k[1]))[:25]: print(k,wm.get(k[2]) and {a:b for a,b in wm[k[2]].items() if a in('Flags','AreaTableID','AreaName')},sum(r[3] for r in v),'x %.0f..%.0f y %.0f..%.0f z %.0f..%.0f'%(min(r[0] for r in v),max(r[0] for r in v),min(r[1] for r in v),max(r[1] for r in v),min(r[2] for r in v),max(r[2] for r in v)))
