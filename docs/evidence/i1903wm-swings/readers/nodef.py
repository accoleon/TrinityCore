"""nodef.py ARCHIVE: swings at the tank by whether it faced the creature and whether it could defend itself; the instants of seven and more swings with the count of each; stuns of the tank."""
from common import *
import collections
u={i:(n,e) for i,n,e in c.execute("select id,name,entry from unit")}
tot=collections.Counter()
for k,(l,run,inst,s,e) in KEYS.items():
    g=guids(k,250)[0]
    R=c.execute("select t,source,outcome,front,parry_pct,dodge_pct,cast_no_defense,health_removed+absorbed,max_hp from damage_taken where guid=? and run_id=? and kind='melee' and t between ? and ? order by t",(g,run,s,e)).fetchall()
    for r in R: tot[(r[3],bool(r[4]),r[6])]+=1; tot[('avoid',r[3],bool(r[4]),r[6],r[2] in('parry','dodge','miss'))]+=1
    ctl=[(t,p) for t,_,p in rows(k,"facing","cast_refused",guid=g)]
    st=sorted({round((t-s)/1000,0) for t,p in ctl if (p.get("unit_state") or 0)&8})
    print(l,'stunned refusals at s',[int(x) for x in st])
    i=0
    while i<len(R):
        j=i
        while j+1<len(R) and R[j+1][0]-R[i][0]<=100: j+=1
        if j-i+1>=7:
            v=R[i:j+1]; print(f"   {sec(k,v[0][0]):.1f} k {len(v)} avoided {sum(r[2] in('parry','dodge','miss') for r in v)} behind {sum(r[3]==0 for r in v)} parry% {v[0][4]} dodge% {v[0][5]} no_defense {sum(bool(r[6]) for r in v)} share {sum(r[7] or 0 for r in v)/(v[-1][8] or 1):.2f}")
        i=j+1
for a,b in sorted(tot.items(),key=str): print(a,b)
