import sqlite3,json,sys,collections,math
db=sys.argv[1]; enc=int(sys.argv[2]); w0,w1,step=float(sys.argv[3]),float(sys.argv[4]),float(sys.argv[5])
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
o,e=c.execute('select opened_ms,ended_ms from encounter where id=?',(enc,)).fetchone()
pl={g:(n,r,s) for g,n,r,s in c.execute('select guid,name,role,spec from encounter_player where encounter=?',(enc,))}
pos=collections.defaultdict(list); dm=collections.defaultdict(collections.Counter)
for t,g,f,typ,x,y,p in c.execute("select t,guid,feature,type,x,y,payload from event where t between ? and ? and guid is not null order by t",(o+w0*1000,o+w1*1000)):
    tt=(t-o)/1000
    if x is not None: pos[g].append((tt,x,y))
    if f=='damage' and typ in('done','white','pet_white'):
        p=json.loads(p)
        if p.get('target_entry')==263050: dm[g][int((tt-w0)//step)]+=(p.get('amount',p.get('original',0)) or 0)
ts=[w0+i*step for i in range(int((w1-w0)/step))]
print(' '*22+''.join(f"{t:>14.0f}" for t in ts))
for g,(n,r,s) in sorted(pl.items(), key=lambda x:x[1][1]):
    row=[]
    for i,t in enumerate(ts):
        pp=[q for q in pos[g] if q[0]<=t+step]; q=pp[-1] if pp else None
        row.append(f"{q[1]:4.0f},{q[2]:4.0f}|{dm[g][i]/step/1e3:3.0f}k" if q else ' '*14)
    print(f"{n:12s}{r:6s}{s:4d}"+''.join(f"{x:>14s}" for x in row))
