"""Per stretch region: enemies engaged per run (max / median over runs), Mythic Dungeon Tools clones, our spawns; then a per-region affine fit of the clones to our spawns (Hungarian assignment, entries kept) with each residual over 12 yd.
Usage: regions.py CREATURE.tsv UNITS.json"""
import sys,json,math,re
import numpy as np
from collections import defaultdict,Counter
from scipy.optimize import linear_sum_assignment
sys.argv=[sys.argv[0]]+sys.argv[1:]
import builtins,io,contextlib
with contextlib.redirect_stdout(io.StringIO()):
    import mdt
REG={'valley g26-g42,g76 (first valley + bear valley)':(lambda x,y:-5700<y<-5290 and x<4375, set(range(26,43))|{76}),
 'Enduring Winter g43-g60,g77':(lambda x,y:4375<=x and y<-5270, set(range(43,58))|{59,60,77}),
 'Heart of Rage g67-g72':(lambda x,y:x>4600 and y>-5000, set(range(67,73)))}
runs=json.load(open(sys.argv[2]))
ids=[241808,241809,241813,241814,241816,241869,241872,241874,241876,241911,245139,245143,245145,245146,245190,250478]
for rn,(f,gs) in REG.items():
    print('==',rn)
    ours=[s for s in mdt.sp if int(s['e']) in ids and f(*s['xy'])]
    cl=[c for c in mdt.clones if c['g'] in gs and c['e'] in ids]
    per=defaultdict(list)
    for r in runs:
        n=Counter(u['id'] for u in r['units'].values() if u['pos'] and f(*u['pos']))
        for i in ids: per[i].append(n[i])
    o=Counter(int(s['e']) for s in ours); m=Counter(c['e'] for c in cl)
    for i in ids:
        if o[i] or m[i] or max(per[i])>0: print('  %d %-24s ours %d mdt %d  engaged/run max %d median %.0f p90 %d'%(i,mdt.names[i],o[i],m[i],max(per[i]),np.median(per[i]),sorted(per[i])[int(.9*len(per[i]))]))
    P=np.array([c['xy'] for c in cl]);Q=np.array([s['xy'] for s in ours])
    big=np.array([[0 if c['e']==int(s['e']) else 1e5 for s in ours] for c in cl])
    best=None
    for rot in range(0,360,15):
        for mir in (1,-1):
            a=math.radians(rot);R=np.array([[math.cos(a),-math.sin(a)],[math.sin(a),math.cos(a)]])@np.diag([1,mir])
            p=(P-P.mean(0))@R.T; k=math.sqrt(((Q-Q.mean(0))**2).sum()/len(Q)/((p**2).sum()/len(p))); W=p*k+Q.mean(0)
            for _ in range(15):
                D=np.minimum(np.linalg.norm(W[:,None]-Q[None],axis=2),60)+big
                i,j=linear_sum_assignment(D); ok=D[i,j]<1e4; i,j=i[ok],j[ok]
                d=D[i,j]; keep=d<=np.percentile(d,80)
                A=np.c_[P[i[keep]],np.ones(keep.sum())]; M=np.linalg.lstsq(A,Q[j[keep]],rcond=None)[0]; W=np.c_[P,np.ones(len(P))]@M
            D=np.linalg.norm(W[:,None]-Q[None],axis=2)+big; i,j=linear_sum_assignment(np.minimum(D,60)+big); d=D[i,j];ok=d<1e4
            score=np.median(d[ok])
            if best is None or score<best[0]: best=(score,W,i[ok],j[ok],d[ok])
    s,W,i,j,d=best
    print('  affine median residual %.1f p90 %.1f'%(s,np.percentile(d,90)))
    G=defaultdict(list)
    dm=dict(zip(i,zip(j,d)))
    for a,c in enumerate(cl):
        G[c['g']].append((mdt.names[c['e']],ours[dm[a][0]]['guid'],round(dm[a][1]),ours[dm[a][0]]['ldr']) if a in dm else (mdt.names[c['e']],'NONE at %.0f,%.0f'%tuple(W[a])))
    for g in sorted(G): print('  g',g,G[g])
    print('  ours unmatched',[(ours[k]['guid'],mdt.names[int(ours[k]['e'])],ours[k]['xy']) for k in range(len(ours)) if k not in set(j)])
