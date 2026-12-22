"""Earthwhisper Tender per party: start to start of any cast bar, and the first Healing Breeze after the engage.
Usage: parties.py OURS.json ..."""
import json,sys,collections as C, casts_lib as L
for f in sys.argv[1:]:
    D=json.load(open(f)); G=C.defaultdict(list);H=C.defaultdict(list)
    for x in D['units']:
        if x['entry']!=241814: continue
        b=sorted(c[0] for c in x['casts'] if c[2]=='begin'); G[x['run']]+=[z-a for a,z in zip(b,b[1:]) if z-a<60]
        h=[c[0] for c in x['casts'] if c[2]=='begin' and c[1]==1297696]
        if h and x['engaged']: H[x['run']].append(round(min(h)-min(x['engaged']),1))
    for r in sorted(G): print(f.split('/')[-1],'party',r+1,'any start to start',L.show(G[r]),'first Healing Breeze',sorted(H[r]))
    m=sorted(L.q(v,.5) for v in G.values()); a=sum(G.values(),[]); h=sum(H.values(),[])
    print(f.split('/')[-1],'pooled',L.show(a),'party medians',round(m[0],2),'to',round(m[-1],2),'first Healing Breeze',L.show(h))
