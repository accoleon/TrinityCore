import sqlite3,json,sys,collections,math
db=sys.argv[1]; enc=int(sys.argv[2]); w0,w1=float(sys.argv[3]),float(sys.argv[4]); ex,ey=float(sys.argv[5]),float(sys.argv[6])
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
o,e=c.execute('select opened_ms,ended_ms from encounter where id=?',(enc,)).fetchone()
pl={g:(n,r,s) for g,n,r,s in c.execute('select guid,name,role,spec from encounter_player where encounter=?',(enc,))}
dm=collections.defaultdict(collections.Counter); pos=collections.defaultdict(list); last={}
for t,g,f,typ,x,y,p in c.execute("select t,guid,feature,type,x,y,payload from event where t between ? and ? and guid is not null",(o+w0*1000,o+w1*1000)):
    if x is not None and g in pl: pos[g].append(math.hypot(x-ex,y-ey))
    if f=='damage' and typ in('done','white','pet_white'):
        p=json.loads(p); ent=p.get('target_entry'); a=p.get('amount',p.get('original',0)) or 0
        dm[g][{263050:'Echo',261509:'Amani',259927:'Nek'}.get(ent,'other')]+=a
tot=collections.Counter()
for g,(n,r,s) in sorted(pl.items(), key=lambda x:x[1][1]):
    d=pos[g]; dd=sorted(d)
    print(f"{n:14s} {r:6s} {s:4d} Echo {dm[g]['Echo']/(w1-w0)/1e3:7.0f}k/s Amani {dm[g]['Amani']/(w1-w0)/1e3:6.0f}k/s  dist-to-echo med {dd[len(dd)//2] if dd else -1:5.1f} min {dd[0] if dd else -1:5.1f} max {dd[-1] if dd else -1:5.1f} n{len(d)}")
    tot[r+'E']+=dm[g]['Echo']; tot[r+'A']+=dm[g]['Amani']
print({k:round(v/(w1-w0)/1e6,2) for k,v in tot.items()})
