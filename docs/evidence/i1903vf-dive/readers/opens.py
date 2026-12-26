"""opens.py FILE.sqlite...: which ability is a creature's first contact with the party (nothing of it before, either way), and for the item procs that strike round their target how many of their
blows open a fight; logs beside ours, up to The Hoardmonger."""
from dives import *
from lows import nm
PROC=(1310088,1310209,1286970)
def row(n,L):
    first=C.Counter();hits=C.Counter();tog=C.Counter();casts=C.Counter();N=0
    for K in L:
        seen={};D=sorted([(x[0],x[2],x[4],'d') for x in K['dealt'] if x[0]<=K['end']]+[(x[0],x[2],0,'t') for x in K['taken'] if x[0]<=K['end']],key=lambda x:x[0])
        for t,u,s,w in D:
            if w=='d' and s in PROC:
                hits[s]+=1
            if u not in seen:
                seen[u]=t;N+=1
                if w=='d':
                    first[s]+=1
    print(f"{n}: creatures {N/len(L):.0f} a party; first contact by a proc: "+', '.join(f"{nm(K,s)} {s}: {hits[s]/len(L):.0f} blows a party, {first[s]} of {hits[s]} open a fight" for s in PROC)+' | most often: '+', '.join(f"{nm(K,s)} {v/N:.0%}" for s,v in first.most_common(6)))
A=[log(r) for r in RUNS if r not in('22759760','27702609')];row('logs +20 to +25',[K for K in A if K['level']>=20]);row('logs, all',A)
row('log 22980036',[K for K in A if K['route']=='22980036'])
for f in sys.argv[1:]: row(pathlib.Path(f).stem,keys(f))
