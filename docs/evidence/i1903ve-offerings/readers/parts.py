"""parts.py ARCHIVE...: per archive and route the medians of the second gather's clear, the first errand after it, the sixth offering gathered, the sixth placed, the carried pack gathered, the gate done and the
boss, and the parts between. An offering's second is its use_end row, or its click where the archive has none (it counted at the click then)."""
import subprocess,sys
if len(sys.argv)>2:
    for a in sys.argv[1:]: subprocess.run([sys.executable,__file__,a])
    sys.exit()
from common import *
import statistics as S
T={}
for k,(l,run,inst,start,end) in KEYS.items():
    b=boss_at(k)
    if not b: print(l,'no boss'); continue
    chains=[t for t,_,p in rows(k,'pull','chain',hi=b) if p.get('result')=='gathered']
    cl=[t for t,_,p in rows(k,'pull','pull',hi=b) if p.get('result')=='cleared']
    second=chains[1] if len(chains)>1 else 0
    clear=next((t for t in cl if t>second),None); pack=chains[-1]
    ends=[(t,p) for t,_,p in rows(k,'gate','use_end',hi=b) if p.get('result')=='landed'] or [(t,p) for t,_,p in rows(k,'gate','use',hi=b) if p.get('result')=='used']
    g=[t for t,p in ends if p.get('use_entry')!=245821]; pl=[t for t,p in ends if p.get('use_entry')==245821]
    if len(g)<6 or not clear: print(l,'sixth not seen',len(g)); continue
    first=next((t for t,_,p in rows(k,'gate','errand',lo=clear-6000,hi=b) if p.get('use_entry') in(245638,245698)),clear)
    T.setdefault(ROUTE[k],[]).append([sec(k,x) for x in(clear,first,g[5],pl[-1],pack,b)])
print(sys.argv[1].split('/')[-2])
for r,v in T.items():
    m=[S.median(c) for c in zip(*v)]
    print(f"  {r} n={len(v)}: cleared {m[0]:.0f}, first pool errand {m[1]:.0f}, sixth in hand {m[2]:.0f}, last placed {m[3]:.0f}, carried pack at the stand {m[4]:.0f}, boss {m[5]:.0f}; median of boss - last placed {S.median(x[5]-x[3] for x in v):.0f}, last placed - sixth {S.median(x[3]-x[2] for x in v):.0f}, sixth - cleared {S.median(x[2]-x[0] for x in v):.0f}")
