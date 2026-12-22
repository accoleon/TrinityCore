"""Each stretch spawn: its navmesh layer nearest its z, and whether a corridor joins it to its stretch's anchor (disconnected layers are unreachable spawns). Usage: reach.py CREATURE.tsv"""
import sys
import os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import zz
rows=[l.split('\t') for l in open(sys.argv[1]).read().splitlines()];H=rows[0]
ids={241808,241809,241813,241814,241816,241869,241872,241874,241876,241911,245139,245143,245145,245146,245190,250478,244889}
for r in rows[1:]:
    s=dict(zip(H,r)); x,y,z=float(s['x']),float(s['y']),float(s['z'])
    if int(s['e']) not in ids: continue
    if y<-5290: A=(4246.8,-5452.5,75.85)
    elif x>4600 and y>-5000: A=(4621.5,-4894.0,-22.0)
    else: continue
    L=zz.layers(x,y); near=min(L,key=lambda h:abs(h-z)) if L else None
    v=[]
    # two hops: via the region's mid walk points, the polygon cap is per path
    hubs=[A]+([(4297.6,-5627.8,73.31),(4410.9,-5557.9,94.64),(4462.3,-5453.7,97.38),(4503.0,-5367.7,84.43)] if y<-5290 else [(4721,-4885.3,-26.5),(4825.2,-4868.4,-55.09),(4910.2,-4863.9,-50.41)])
    ok=False
    for h in sorted(hubs,key=lambda h:(h[0]-x)**2+(h[1]-y)**2)[:2]:
        t=zz.path(h,(x,y,z)); v.append(t[0]); ok|=t[0]=='NORMAL'
    if not ok or near is None or abs(near-z)>1.0: print(s['guid'],s['n'],x,y,z,'layers',L,v)
