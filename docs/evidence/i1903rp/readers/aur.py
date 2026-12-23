import pickle,math
from collections import Counter,defaultdict
from norm import at
import refs_lib as R
sp=R.mc.Spells(); nm=sp.name
G=[g for g in pickle.load(open('gathers.pkl','rb')) if g['stand'] and g['stand']-g['contact']>=5]
for side in('logs','ours'):
    up=defaultdict(float); tot=0; vs=defaultdict(list)
    for g in G:
        if g['side']!=side: continue
        # intervals
        on={};iv=defaultdict(list)
        for r in sorted(g['auras'],key=lambda r:r[0]):
            t,w,s=r[0],r[1],r[2]
            if w in('applybuff','apply'): on.setdefault(s,t)
            elif w in('removebuff','remove'): iv[s].append((on.pop(s,g['contact']-20),t))
        for s,t in on.items(): iv[s].append((t,1e19))
        t=g['contact']
        while t+.5<=g['stand']:
            a,b=at(g['track'],t),at(g['track'],t+.5); v=math.dist(a,b)*2 if a and b else None
            act={s for s,l in iv.items() if any(x<=t<y for x,y in l)}
            for s in act: up[s]+=.5
            if v and v>=5 : vs[frozenset(x for x in act if x in(48265,212552,192082,77764,434029,444347,1229746,391546,456370,2825,32182,1269279))].append(v)
            tot+=.5; t+=.5
    print(side,tot); print([(nm(s),s,round(100*u/tot)) for s,u in sorted(up.items(),key=lambda z:-z[1])[:75]])
    for k,v in sorted(vs.items(),key=lambda z:-len(z[1]))[:10]: v.sort(); print('  ',[nm(s) for s in k],len(v),'p25/50/75/95',[round(v[int(len(v)*q)],1) for q in(.25,.5,.75,.95)])
