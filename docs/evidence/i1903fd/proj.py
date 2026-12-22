"""Projection at each Fortifying Brew cast against what the tank then took: projected loss in 6 s, real loss (net hits + ticks, max hp), by attackers."""
import sqlite3,json,collections,statistics as st
from norm import *
def near6(r,t): 
    m=[h['mx'] for h in r['hits'] if h['mx'] and abs(h['t']-t)<30]; m=m[0] if m else 9e5
    return (sum(h['net'] for h in r['hits'] if t<h['t']<=t+6)+sum(x[1] for x in r['ticks'] if t<x[0]<=t+6))/m
if __name__=='__main__':
    for s in('dd','df','dg','dn','dj'):
        c=sqlite3.connect(f'file:{s}.sqlite?mode=ro',uri=True)
        P=[json.loads(p) for p,in c.execute("select payload from event where feature='timeline' and type='defensive' and payload like '%\"spell\":115203%'")]
        L=[near6(r,t) for r in load([s]) for t in r['fbc']]
        pr=[p['hp_pct']-p['projection_pct'] for p in P]
        q=lambda v:[round(x,2) for x in st.quantiles(v,n=4)]
        print(s,len(P),'by projection of',len(L),'| health at cast',q([p['hp_pct'] for p in P]),'| projected loss % of max in the horizon',q(pr),'| taken in the next 6 s (max hp, with the brew up)',q(L),'| at <=60% health',sum(p['hp_pct']<=60 for p in P),collections.Counter(p['drivers'].split("'")[1] for p in P).most_common(4))
