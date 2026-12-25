"""Tanks, Holy Paladins and every other specialization over the stacked 60 s of the first gather beside the own log; the spells of tanks and paladins;
Arcane Missiles: creatures struck per wave (hits within 60 ms). python3 tanks.py <base of .sqlite/.pk (build.py)>"""
from split import *
import statistics as st
O=pickle.load(open(sys.argv[1]+'.pk','rb')); RUNS=("24953478","23351536","24460440","23320902","27677950")
who=lambda o,s:next(g for g,x in o['members'].items() if x==s)
tot=lambda o,m,a:sum(h[3] for h in o['hits'] if h[1]==m and a<=h[0]<a+60)/6e4
def waves(H):
    g=[]
    for h in sorted(H,key=lambda h:h[0]):
        if g and h[0]-g[-1][0][0]<.06 and h[5] not in {x[5] for x in g[-1]}: g[-1].append(h)
        else: g.append([h])
    return g
def part(o,m,a,N):
    T=defaultdict(list)
    for h in o['hits']:
        if h[1]==m and a<=h[0]<a+60: T[nm(h[2],N)].append(h)
    return T
def stat(H):
    nc=[h[3] for h in H if not h[6]]; W=waves(H)
    return sum(h[3] for h in H)/6e4,len(H),sum(nc)/len(nc)/1e3 if nc else 0,len(H)/max(1,len(W))
seen={}
for run in RUNS:
    R=refside(run); N=R['names']; S=sorted(R['members'].values()); a=stack0(R['hits']); 
    K=[o for o in O if sorted(o['members'].values())==S and stack0(o['hits'],8) is not None]
    if a is None: a=stack0(R['hits'],6); K=[o for o in O if sorted(o['members'].values())==S and stack0(o['hits'],6) is not None]; n=6
    else: n=8
    print(f"\n# {run}: log stand {a} s, keys {[(o['label'],stack0(o['hits'],n)) for o in K]}")
    for rm,spec in sorted(R['members'].items(),key=lambda x:x[1]):
        L=tot(R,rm,a); v=[tot(o,who(o,spec),stack0(o['hits'],n)) for o in K]; md=st.median(v) if v else 0
        print(f"{spec:22} log {L:6.0f} ours {[round(x) for x in v]} median {md:5.0f} ratio {md/L if L else 0:.2f} each {[round(x/L,2) for x in v]}")
        if not(spec in("Druid-Guardian","Monk-Brewmaster","Paladin-Holy") or spec=="Mage-Arcane") or not K: continue
        l=part(R,rm,a,N); T=[part(o,who(o,spec),stack0(o['hits'],n),N) for o in K]
        for k in sorted(set(l)|{x for t in T for x in t},key=lambda k:-sum(h[3] for t in T for h in t.get(k,[]))):
            x=stat(l.get(k,[])); y=[stat(t.get(k,[])) for t in T]; m=[st.mean(z[i] for z in y) for i in range(4)]
            if spec=="Mage-Arcane" and 'Missiles' not in k: continue
            if max(x[0]/L,m[0]/md if md else 0)<.02 and k not in('Mangle','Vicious Brambles'): continue
            print(f"     {k[:28]:28} log {x[0]:6.1f} k/s {x[1]:4.0f} hits nc {x[2]:6.1f} per wave {x[3]:4.1f} | ours {m[0]:6.1f} k/s {m[1]:4.0f} hits nc {m[2]:6.1f} per wave {m[3]:4.1f}")
