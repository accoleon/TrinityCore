"""Escapes from Rotten Ground in the clean window: a minute, share of living time, share under 0.15 s, repeats within 1 s of the last clear, and pool ticks that dealt damage a minute."""
from common import *; from clean import window; import sys
for f in sys.argv[1:]:
    X=C.defaultdict(C.Counter)
    for s in ours(f):
        w=window(s)
        if not w: continue
        for p,sp in s['who'].items():
            if sp not in('Arms','Feral','Outlaw'): continue
            c=X[sp]; c['liv']+=sum(alive(s,p,q/10) for q in range(int(w[0]*10),int(w[1]*10)))/10; a=None; last=-9
            for t,g,ty,x,y,d in s['raw']['rows']:
                if g!=p or not w[0]<=t<w[1]: continue
                if ty=='damage.taken' and d.get('spell')==1297701 and d.get('outcome')!='miss': c['tick']+=1
                if ty!='avoid.hazard': continue
                if d.get('what')=='ground' and d.get('spell_id')==1297701 and a is None: a=t; c['rep']+=t-last<1
                elif d.get('what')=='clear' and a is not None: c['n']+=1; c['dur']+=t-a; c['short']+=t-a<.15; a=None; last=t
    print(f)
    for sp,c in X.items(): m=c['liv']/60; print('  %s living %.0f s: escapes %.1f a minute, %.2f of the time, under 0.15 s %.2f, begun within 1 s of the last %.2f, ticks %.1f a minute'%(sp,c['liv'],c['n']/m,c['dur']/c['liv'],c['short']/max(1,c['n']),c['rep']/max(1,c['n']),c['tick']/m))
