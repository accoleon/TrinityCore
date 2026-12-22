"""Median first-hit time over the units of each Heart of Rage pack per run (one brushed unit does not date the pack; packs matched by the first own position within 18 yd), Loa Speaker Nanea and Nalorakk. Usage: heart_order.py UNITS.json"""
import sys,json,math,statistics
P={'g67':(4618.5,-4894),'g68':(4670.7,-4888.6),'g69':(4740,-4880.7),'g70':(4814,-4869),'g71':(4855,-4864),'g72':(4900,-4860)}
E={245139,245143,245145,245146,245190}
from collections import Counter
C=Counter();n=0
for r in json.load(open(sys.argv[1])):
    if not r['hits']: continue
    n+=1;T={};N={}
    for u in r['units'].values():
        if u['id']==244889: T['Nanea']=min(T.get('Nanea',9e9),u['first'])
        if u['id']==246404: T['Nalorakk']=min(T.get('Nalorakk',9e9),u['first'])
        if u['id'] in E and u['pos'] and u['pos'][0]>4560:
            d,g=min((math.dist(u['pos'],p),g) for g,p in P.items())
            if d<18: N.setdefault(g,[]).append(u['first'])
    for g,v in N.items(): T[g]=statistics.median(v)
    o=sorted(T,key=T.get); print('+%d'%r['key'],' '.join('%s@%d'%(g,T[g]) for g in o))
    for g in P: C[g]+= g in T
    if 'g70' in T and 'g71' in T: C['g70 before g71' if T['g70']<T['g71'] else 'g70 after g71']+=1
    if 'g70' in T and 'Nanea' in T and T['g70']>T['Nanea']: C['g70 after Nanea']+=1
print(n,dict(C))
