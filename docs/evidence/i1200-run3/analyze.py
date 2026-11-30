import sqlite3,json,sys,math,collections
db=sys.argv[1]; first=int(sys.argv[2])
c=sqlite3.connect(db)
ev=lambda q,*a:c.execute(q,a).fetchall()
rows=ev("select id,t,guid,x,y,z,payload from event where id>=? and feature='door' and type='cut' order by id",first)
P=[(i,t,g,x,y,z,json.loads(p)) for i,t,g,x,y,z,p in rows]
print("rows",len(P))
print("(a) without launched:",[r[0] for r in P if 'launched' not in r[6]])
cnt=collections.Counter((r[6].get('via'),r[6].get('launched'),r[6].get('motion')) for r in P)
for k,v in sorted(cnt.items(),key=str): print("(e) via,launched,motion",k,v)
legs=ev("select id,t,guid,payload from event where id>=? and feature='steer' and type='leg'",first)
LG=collections.defaultdict(list)
for i,t,g,p in legs:
    d=json.loads(p); LG[g].append((t,i,d))
def d2(a,b,c_,d): return math.hypot(a-c_,b-d)
def legend(g,t,cx,cy,win):
    out=[]
    for (tt,i,d) in LG[g]:
        if abs(tt-t)<=win:
            for kx,ky in (('leg_x','leg_y'),('dst_x','dst_y')):
                if kx in d and d2(d[kx],d[ky],cx,cy)<=1.0: out.append((tt-t,i,kx)); break
    return out
# bot positions after row
def posafter(g,t,cx,cy,span):
    r=ev("select t,x,y from event where guid=? and t>? and t<=? and x is not null order by t",g,t,t+span)
    best=None
    for tt,x,y in r:
        dd=d2(x,y,cx,cy)
        if best is None or dd<best[0]: best=(dd,tt-t)
    return best,len(r)
print("(b) launched 1 rows")
ok=bad=0
for i,t,g,x,y,z,p in P:
    if p.get('launched')==1:
        cx,cy=p['cut_x'],p['cut_y']
        l=legend(g,t,cx,cy,0)
        pa,n=posafter(g,t,cx,cy,15000)
        good=bool(l) or (pa and pa[0]<=1.0)
        ok+=good; bad+=not good
        print(" ",i,"bot",p.get('name'),"door",p['door_spawn'],"motion",p.get('motion'),"sameMsLeg",l[:1],"closest",pa and (round(pa[0],2),pa[1]),"rows",n,"OK" if good else "EXC")
print("(b) ok",ok,"exc",bad)
print("(c) launched 0 rows with launched leg ending at cut within +-50ms")
c0=0;viol=[]
for i,t,g,x,y,z,p in P:
    if p.get('launched')==0:
        l=legend(g,t,p['cut_x'],p['cut_y'],50)
        if l: viol.append((i,p.get('name'),l[:2]))
print(" violations",len(viol),viol[:20])
print("(d) spacing with same-ms door row")
sp=ev("select id,t,guid,type,payload from event where id>=? and feature='spacing' and type in ('step_back','step_aside')",first)
byk=collections.defaultdict(list)
for r in P: byk[(r[2])].append(r)
tot=collections.Counter()
for i,t,g,ty,pl in sp:
    pp=json.loads(pl)
    m=[r for r in byk[g] if abs(r[1]-t)<=1]
    if m:
        for r in m:
            tot[(ty,pp.get('what'),r[6].get('launched'),r[6].get('motion'))]+=1
            print(" ",i,ty,pp.get('what'),"door row",r[0],"launched",r[6].get('launched'),"motion",r[6].get('motion'))
print(" totals",dict(tot)); print(" spacing events:",collections.Counter((ty,json.loads(pl).get('what')) for i,t,g,ty,pl in sp))
print("(e) holds")
for door in (224816,224824):
    for lab,flt in (("launched",lambda p:p['launched']==1),("all",lambda p:True)):
        res=collections.defaultdict(float)
        for i,t,g,x,y,z,p in P:
            if p['door_spawn']!=door or not flt(p): continue
            cx,cy=p['cut_x'],p['cut_y']
            pos=ev("select t,x,y from event where guid=? and t>=? and t<=? and x is not null order by t",g,t,t+120000)
            ins=[tt for tt,xx,yy in pos if d2(xx,yy,cx,cy)<=2]
            if ins: res[(g,p.get('name'))]=max(res[(g,p.get('name'))],(max(ins)-min(ins))/1000)
        print(" door",door,lab,"bots",len(res),"max_s",max(res.values(),default=0),sorted(res.items(),key=lambda a:-a[1])[:6])
