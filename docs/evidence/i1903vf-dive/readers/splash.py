"""splash.py FILE.sqlite...: the strikes of an area ability of one member at one moment. A strike opens a fight by its splash when it hits a creature that has had no contact with the party
together with one that has. Logs beside ours, up to The Hoardmonger; Death and Decay and Blood Boil, which a tank uses to draw, stand beside the procs."""
from dives import *
from lows import nm
AB=(1310088,1310209,1286970,52212,50842)
from math import comb
def row(n,L):
    c=C.Counter();sp=C.Counter();al=C.Counter()
    for K in L:
        seen={};ev=[(x[0],x[2],0,None) for x in K['taken']]+[(x[0],x[2],x[4],x[1]) for x in K['dealt']];ev=sorted((e for e in ev if e[0]<=K['end']),key=lambda e:e[0]);G=C.defaultdict(list)
        for t,u,s,g in ev:
            seen.setdefault(u,t)
        # contact: the first row either way; a creature the pack brings along counts from its first row
        for t,u,s,g in ev:
            if s in AB: G[s,g,round(t,1)].append((t,u))
        for (s,g,_),v in G.items():
            c[s]+=1;new=[u for t,u in v if seen[u]>=t-.02];old=[u for t,u in v if seen[u]<t-.02]
            if new and old: sp[s]+=1
            if new and not old: al[s]+=1
    print(n+': '+'; '.join(f"{nm(K,s)}: {c[s]} strikes, {sp[s]} open by splash ({sp[s]/max(1,c[s]):.2%}), {al[s]} hit new ones only" for s in AB))
    return c,sp
if __name__=='__main__':
    A=[log(r) for r in RUNS if r not in('22759760','27702609')];a=row('logs, all',A);row('logs +20 to +25',[K for K in A if K['level']>=20])
    for f in sys.argv[1:]: row(pathlib.Path(f).stem,keys(f))
