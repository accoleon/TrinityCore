"""Arcane Missiles over the stacked 60 s: channels (casts 5143), waves, hits, hits a channel and creatures a wave, ours beside the own log. python3 missiles.py <base of .pk>"""
from split import *
O=pickle.load(open(sys.argv[1]+'.pk','rb'))
def one(o,m,a,N):
    H=[h for h in o['hits'] if h[1]==m and a<=h[0]<a+60 and nm(h[2],N)=='Arcane Missiles']; g=[]
    for h in H:
        if g and h[0]-g[-1][0][0]<.06 and h[5] not in {x[5] for x in g[-1]}: g[-1].append(h)
        else: g.append([h])
    n=sum(1 for c in o['casts'] if c[1]==m and a<=c[0]<a+60 and nm(c[2],N)=='Arcane Missiles')
    C=Counter(len(x) for x in g)
    return f"channels {n:3} waves {len(g):3} hits {len(H):4} hits a channel {len(H)/max(1,n):5.1f} waves a channel {len(g)/max(1,n):4.1f} creatures a wave {len(H)/max(1,len(g)):4.1f} | waves on one creature {100*C[1]/max(1,len(g)):.0f} %, most {max(C,default=0)}"
for run in("24460440","23351536","23320902"):
    R=refside(run); S=sorted(R['members'].values()); m=next(g for g,s in R['members'].items() if s=='Mage-Arcane'); print(run); print('   log ',one(R,m,stack0(R['hits']),R['names']))
    for o in O:
        if sorted(o['members'].values())==S: print('   '+o['label']+'  ',one(o,next(g for g,s in o['members'].items() if s=='Mage-Arcane'),stack0(o['hits']),R['names']))
