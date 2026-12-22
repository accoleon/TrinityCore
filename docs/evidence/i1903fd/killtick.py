"""Which blow took the tank's last health at each death at +24, and the logged Stagger ticks with overkill."""
from norm import *
for s in(['dd','df','dg','dn'],['dj']):
    K=collections.Counter()
    for r in load(s):
        for t,q in r['deaths']:
            L=[(abs(x['t']-t),x['src']+' '+(str(x['sp']) if x['sp'] else 'swing')) for x in r['hits'] if x['net']>0 and x.get('hp') is not None and t-.6<=x['t']<=t+.1]+[(abs(x[0]-t),'Stagger') for x in r['ticks'] if t-.6<=x[0]<=t+.1]
            K[min(L)[1] if L else '?']+=1
    print(s,sum(K.values()),K.most_common())
for r in load(['dg'])[:3]:
    for t,q in r['deaths']: print(t,q); print([x for x in r['ticks'] if abs(x[0]-t)<.7])
