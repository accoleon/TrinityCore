#!/usr/bin/env python3
"""phase.py PICKLE: seconds past its 45 s at which Goremaw's Bite goes out, seconds from a Bite to the next three Secret Techniques, and what the rogue casts in the 7 s
before a Bite; logs, ours."""
import sys, pickle, collections as C, statistics as S
D = pickle.load(open(sys.argv[1],'rb')); spec='Rogue-Subtlety'; N=D['names']
def dd(v,g=1):
    o=[]
    for t in sorted(v):
        if not o or t-o[-1]>g: o.append(t)
    return o
for g, ps in (('logs',[X[spec] for r,X in D['ref'].items() if spec in X]),('ours',[X[spec] for k,X in D['ours'].items() if k[0]==3 and spec in X])):
    late=[]; off=C.defaultdict(list); bef=C.Counter(); n=0
    for p in ps:
        b=dd(t for t,s in p['c'] if s==426591); t=dd(t for t,s in p['c'] if s==280719)
        late+=[y-x-45 for x,y in zip(b,b[1:]) if y-x<75]
        for x in b:
            n+=1; q=[y-x for y in t if y>=x-.1][:3]
            for i,y in enumerate(q): off[i].append(y)
            seen={}
            for u,s in sorted(p['c']):
                if x-7<=u<x and u-seen.get(s,-9)>.4: bef[N.get(s,s)]+=1; seen[s]=u
    print(g,n,'late',[round(z,1) for z in S.quantiles(late,n=8)],'| techniques after',{i:[round(z,1) for z in S.quantiles(v,n=4)] for i,v in off.items()},'| casts in the 7 s before:',{k:round(v/n,2) for k,v in bef.most_common(9)})
