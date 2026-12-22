"""Every first own position (at most 1.5 s after a unit's first combat event) of the stretch's enemies over the runs, clustered (2.5 yd) per entry; each cluster with runs, our nearest spawn; and our spawns with the nearest cluster.
Usage: clusters.py CREATURE.tsv UNITS.json [--hits-only]"""
import sys,json,math,statistics as st
from collections import defaultdict
rows=[l.split('\t') for l in open(sys.argv[1]).read().splitlines()];H=rows[0]
sp=[dict(zip(H,r)) for r in rows[1:]]
runs=json.load(open(sys.argv[2]))
if '--hits-only' in sys.argv: runs=[r for r in runs if r['hits']]
ids=[241808,241809,241813,241814,241816,241869,241872,241874,241876,241911,245139,245143,245145,245146,245190,250478]
def inr(x,y): return y<-5290 or (x>4600 and y>-5000)
for e in ids:
    pts=[(u['pos'][0],u['pos'][1],r['code'],u['name']) for r in runs for u in r['units'].values() if u['id']==e and u['pos'] and u['pos_dt']<=1.5 and inr(*u['pos'])]
    ours=[s for s in sp if int(s['e'])==e and inr(float(s['x']),float(s['y']))]
    left=pts[:];cl=[]
    while left:
        g=[left.pop(0)];f=g[:]
        while f:
            p=f.pop();n=[q for q in left if math.dist(p[:2],q[:2])<=1.2]
            for q in n:left.remove(q)
            g+=n;f+=n
        cl.append((len({q[2] for q in g}),st.median(q[0] for q in g),st.median(q[1] for q in g)))
    cl.sort(reverse=True)
    print(e,pts[0][3] if pts else '', 'points',len(pts))
    for n,x,y in cl:
        if n<2: continue
        d,s=min((math.dist((x,y),(float(s['x']),float(s['y']))),s['guid']) for s in ours)
        print('   retail %.1f,%.1f runs %d  nearest %s %.1f'%(x,y,n,s,d))
    for s in ours:
        d=[(math.dist((x,y),(float(s['x']),float(s['y']))),n,round(x,1),round(y,1)) for n,x,y in cl if n>=3]
        d=min(d) if d else None
        w=sum(1 for p in pts if math.dist(p[:2],(float(s['x']),float(s['y'])))<1.5)
        print('   ours %s %s,%s hits@1.5yd %d nearest %s'%(s['guid'],s['x'],s['y'],w,d if d and d[0]>1.5 else 'ok'))
