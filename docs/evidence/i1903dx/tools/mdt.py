"""Mythic Dungeon Tools packs in world coordinates against our Mythic Keystone spawns: each clone matched one to one to a spawn of its entry; the unmatched on both sides, the patrol clones, enemy forces per entry.
Usage: mdt.py CREATURE.tsv [--all]"""
import re,sys,math,itertools
import numpy as np
from collections import defaultdict,Counter
LUA="/home/accoleon/wowmidnight/client/_retail_/Interface/AddOns/MythicDungeonTools/Midnight/DenOfNalorakk.lua"
src=open(LUA).read(); body=src[src.index("MDT.dungeonEnemies"):]
clones=[];forces={};names={}
for m in re.finditer(r'\["name"\] = "([^"]*)",\s*\["id"\] = (\d+),',body):
    e=int(m[2]); nx=body.find('["name"] =',m.end()); seg=body[m.end():nx if nx>0 else None]
    names[e]=m[1]; c=re.search(r'\["count"\] = (\d+)',seg); forces[e]=int(c[1]) if c else 0
    s=seg.find('["clones"]')
    for cm in re.finditer(r'\n      \[(\d+)\] = \{(.*?)\n      \}',seg[s:],re.S):
        b=cm[2]; x=re.search(r'\["x"\] = ([-\d.]+)',b); y=re.search(r'\["y"\] = ([-\d.]+)',b)
        if not x: continue
        g=re.search(r'\["g"\] = (\d+)',b)
        clones.append(dict(e=e,i=int(cm[1]),xy=(float(x[1]),float(y[1])),g=int(g[1]) if g else None,pat='patrol' in b,extra=re.findall(r'\["(\w+)"\] =',b)))
rows=[l.split('\t') for l in open(sys.argv[1]).read().splitlines()]; H=rows[0]
sp=[dict(zip(H,r)) for r in rows[1:]]
sp=[s for s in sp if '8' in s['d'].split(',')]
spawns=defaultdict(list)
for s in sp: s['xy']=(float(s['x']),float(s['y'])); spawns[int(s['e'])].append(s)
def fit(P,Q):
    P,Q=np.array(P),np.array(Q); pc,qc=P.mean(0),Q.mean(0); A,B=P-pc,Q-qc
    U,S,Vt=np.linalg.svd(A.T@B); R=(U@Vt).T
    if np.linalg.det(R)<0: Vt[-1]*=-1; R=(U@Vt).T
    k=S.sum()/(A**2).sum(); return lambda p:k*(R@(np.array(p)-pc))+qc
def assign(lim,T):
    pr=[]
    for a,c in enumerate(clones):
        w=T[a]
        for s in spawns[c['e']]: pr.append((math.dist(w,s['xy']),a,s['guid']))
    pr.sort(); ua,us,o=set(),set(),{}
    for d,a,g in pr:
        if d>lim or a in ua or g in us: continue
        ua.add(a);us.add(g);o[a]=(d,g)
    return o
by={s['guid']:s for s in sp}
def main():
    cu=Counter(c['e'] for c in clones)
    seeds=[e for e in spawns if len(spawns[e])==1 and cu[e]==1]
    # The map texture places the floors apart, so each region gets its own transform (x>4615 y>-5000 = Heart of Rage).
    seedpairs=[(next(c['xy'] for c in clones if c['e']==e),spawns[e][0]['xy']) for e in seeds]
    print('seeds',seeds)
    best=None
    for t in itertools.combinations(seedpairs,2):
        T=fit([p[0] for p in t],[p[1] for p in t]); W=[T(c['xy']) for c in clones]
        n=len(assign(15,W))
        if best is None or n>best[0]: best=(n,T)
    T=best[1]
    for _ in range(8):
        W=[T(c['xy']) for c in clones]; o=assign(25,W)
        T=fit([clones[a]['xy'] for a in o],[by[g]['xy'] for d,g in o.values()])
    W=[T(c['xy']) for c in clones]
    # local correction: median residual of the 12 nearest matched clones
    for _ in range(4):
        o=assign(30,W); W2=[]
        for a,c in enumerate(clones):
            nb=sorted(o,key=lambda b:math.dist(W[a],W[b]))[:12]
            r=np.median([np.array(by[o[b][1]]['xy'])-W[b] for b in nb],axis=0); W2.append(W[a]+r)
        W=W2
    o=assign(30,W)
    print('clones',len(clones),'matched',len(o),'median',np.median([d for d,_ in o.values()]))
    print('entry name forces mdt ours')
    for e in sorted(set(cu)): print(e,names[e],forces[e],cu[e],len(spawns[e]))
    print('MDT clones with no spawn:')
    for a,c in enumerate(clones):
        if a not in o: print(' ',c['e'],names[c['e']],'g',c['g'],'world %.0f,%.0f'%tuple(W[a]),'near',sorted((round(math.dist(W[a],s['xy'])),s['guid']) for s in spawns[c['e']])[:2])
    used={g for _,g in o.values()}
    print('spawns with no clone:',[ (s['guid'],names[int(s['e'])],s['x'],s['y']) for s in sp if int(s['e']) in cu and s['guid'] not in used])
    print('patrol clones',[(c['e'],names[c['e']],c['g'],o.get(a)) for a,c in enumerate(clones) if c['pat']])
    G=defaultdict(list)
    for a,c in enumerate(clones): G[c['g']].append(a)
    print('packs (g: members guid/dist; our formation leaders)')
    for g in sorted(G,key=lambda z:(z is None,z)):
        L=[(names[clones[a]['e']],o[a][1],round(o[a][0]),by[o[a][1]]['ldr'],by[o[a][1]]['m']) if a in o else (names[clones[a]['e']],None) for a in G[g]]
        c=np.mean([W[a] for a in G[g]],axis=0)
        print(g,'%.0f,%.0f'%tuple(c),'ldrs',sorted({l[3] for l in L if l[1]}),L)
if __name__=="__main__": main()
