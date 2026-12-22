# healing by the healer a second of the first pull until the first death (effective, overheal), by 40 s steps, its heal casts, and health of members going into bellow 6
import json,sqlite3,sys,collections,statistics as st
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=sys.argv[2]; seen=set(); E=collections.Counter(); S=collections.Counter(); CH=collections.Counter(); into=[]
for e,a,b,res in c.execute("select id,opened_ms,ended_ms,result from encounter where run_id=? and encounter_id=3207 order by opened_ms",(run,)).fetchall():
    m=dict(c.execute("select guid,name from encounter_player where encounter=?",(e,)))
    if not m or frozenset(m) in seen: continue
    seen.add(frozenset(m)); g=next(x for x,n in m.items() if n.startswith('Kuko')); q=','.join(map(str,m))
    d=c.execute(f"select min(t) from event where run_id=? and guid in({q}) and type='died' and t between ? and ?",(run,a,b)).fetchone()[0]; end=(d or b)
    for i in range(7): S[i]+=max(0,min(end-a,(i+1)*40000)-i*40000)/1e3
    for t,p in c.execute("select t,payload from event where run_id=? and guid=? and t between ? and ? and feature='heal' and type='done'",(run,g,a,end)):
        j=json.loads(p); E[int((t-a)//40000)]+=j['effective']
    for t,p in c.execute("select t,payload from event where run_id=? and guid=? and t between ? and ? and feature='rotation' and type in('cast_verified','cast_unverified')",(run,g,a,end)):
        s=json.loads(p)['spell']
        if s in(1064,77472,8004,61295): CH[int((t-a)//40000),s]+=1
    H={}
    for t,p in c.execute(f"select t,payload from event where run_id=? and guid in({q}) and t between ? and ? and type='taken' order by t",(run,a+195000,a+209000)):
        pass
print('==',run); 
for i in range(7):
    if S[i]>60: print(f"  {i*40}-{i*40+40} s: {E[i]/S[i]/1e3:.0f}k healed a second; a minute: "+", ".join(f"{n} {CH[i,s]/S[i]*60:.1f}" for s,n in((1064,'Chain Heal'),(77472,'Healing Wave'),(8004,'Healing Surge'),(61295,'Riptide'))))
