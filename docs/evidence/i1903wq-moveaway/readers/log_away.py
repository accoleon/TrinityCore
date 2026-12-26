"""The stored logs: how often a creature that the party has struck, and that goes for the tank, comes further from it by its own way.
Positions stand in the log's events only (the creature's own casts and blows, and blows on it that carry its place): two of one creature at most 3 s apart."""
import sys; sys.path.insert(0,__file__.rsplit('/',1)[0])
from wl import *
from math import hypot
import collections
run=far=five=0; running=collections.Counter(); big=[]
tot=collections.Counter(); names=collections.Counter(); N=0; secs=0
for r in RUNS:
    try:
        f=ref(r); f.players(); A,ab=f.master(); pos=f.positions(); T=f.by_role('tank')[0]
    except Exception as e: print(r,'left out',type(e).__name__,str(e)[:60]); continue
    N+=1; n=0; pairs=0
    for q,s in pos.items():
        a=A.get(int(q.split('.')[0]),{})
        if a.get('type')!='NPC': continue
        for u,v in zip(s,s[1:]):
            dt=v[0]-u[0]
            if not .3<=dt<=3: continue
            p,w=f.near(f'{T}.0',u[0],1.2),f.near(f'{T}.0',v[0],1.2)
            if not p or not w: continue
            d=hypot(v[1]-u[1],v[2]-u[2])
            if d>60: continue
            away=min(hypot(v[1]-p[1],v[2]-p[2])-hypot(u[1]-p[1],u[2]-p[2]),hypot(v[1]-w[1],v[2]-w[2])-hypot(u[1]-w[1],u[2]-w[2]))
            pairs+=1; secs+=dt; run+=d>1; far+=away>=2 and hypot(u[1]-p[1],u[2]-p[2])>8; five+=away>=5
            if d>1: running[a["name"]]+=1
            if away>=2: big.append((away,a["name"],r,round(u[0],1),round(dt,1),round(d,1),round(hypot(u[1]-p[1],u[2]-p[2]))))
            if away>=2: n+=1; tot[a['name']]+=1
            names[a['name']]+=1
            if away>=2 and len(sys.argv)>1: print('   ',a['name'],'%.1f-%.1f'%(u[0],v[0]),'away %.1f way %.1f from %.0f'%(away,d,hypot(u[1]-p[1],u[2]-p[2])))
    print(r,level(r),'pairs',pairs,'away 2 yd and more',n)
print('logs',N,'seconds of creatures watched %.0f'%secs)
print("running",run,"away",sum(tot.values()),"%.2f%% of the running"%(100*sum(tot.values())/run),"from over 8 yd",far,"away 5 yd and more",five)
for k,v in tot.most_common(25): print(" ",k,v,"of",names[k],"running",running[k],"%.1f%% of the running"%(100*v/max(1,running[k])))
print("the widest of the first gathers creatures:",*[b for b in sorted(big,reverse=True) if b[1] in ("Keen-Eyed Striker","Curious Yearling","Territorial Matriarch","Thornclaw Gatherer","Spirit of Hunger","Earthwhisper Tender")][:14],sep="\n    ")
