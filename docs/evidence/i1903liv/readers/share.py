# each wave: marks, dealers' places at the summon and the first order given -> stdin of the share binary
from q import *
import collections
tot={u:v for u,v in units.items() if v[0]==272074}
low={v[2]:u for u,v in tot.items()}
for k in sorted(K):
    i,t0=K[k]; ms=members(i,t0)
    w=[]
    for t,u,x,y in c.execute("select t,unit,x,y from creature_sample where instance_id=? order by t",(i,)):
        if u in tot and u not in [z[1] for g in w for z in g]:
            if not w or t-w[-1][0][0]>8000: w.append([])
            w[-1].append((t,u,x/100 if abs(x)>9000 else x,y/100 if abs(y)>9000 else y))
    for n,g in enumerate(w,1):
        t=g[0][0]; ids=[z[1] for z in g]
        d=[]
        for m in ms:
            if nm(m) not in('War','Rog','DH','Dru','Pri','Sha'): continue
            r=c.execute("select x,y,hp from member_sample where guid=? and t<=? order by t desc limit 1",(m,t)).fetchone()
            o=c.execute("select payload from event_row where instance_id=? and guid=? and type='order' and t between ? and ? and payload like '%272074%' and payload like '%kind\":\"target%' and payload like '%accepted%' order by t limit 1",(i,m,t-1500,t+2500)).fetchone()
            if not r or not r[2]: continue
            on=-1
            if o:
                q=json.loads(o[0])['target_guid']; on=ids.index(low[q]) if q in low and low[q] in ids else -1
            if on<0: continue
            X,Y=[v/100 if abs(v)>9000 else v for v in r[:2]]
            d.append((X,Y,on,int(nm(m)=='Pri'),nm(m)))
        print(f"{k}{n}",len(g),*[f"{a:.1f} {b:.1f}" for _,_,a,b in g],len(d),*[f"{a:.1f} {b:.1f} {o} {r} {s}" for a,b,o,r,s in d])
