import re
s=open('/tmp/lt-bcn.py').read().split("print(r.execute(\"select kind")[0]
exec(s.replace('print(','(lambda *a:None)('))
import statistics as st,collections as C
# transfer shares against the source heal, by whether a low share went out at the same time (both beacons)
G=C.defaultdict(dict)
for p in P: G[round(p[5],2),p[2]][p[1]]=p[0]
D=C.Counter()
for k,v in G.items():
    hi=[x for x in v.values() if .2<x<.4]; lo=[x for x in v.values() if .05<x<.13]
    for h in hi: D[round(h/ (lo[0] if lo else 1),2),'lo' if lo else 'none',round(h,3)]+=1
for k,n in sorted(D.items(),key=lambda x:-x[1])[:25]: print(k,n)
