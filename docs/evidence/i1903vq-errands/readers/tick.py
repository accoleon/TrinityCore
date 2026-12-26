"""tick.py ARCHIVE PERF TICK: the world update of the keys from the first second (tick.txt: longest update since the last sample, host load) and the world updates of each minute (perf.txt: the calls of
the row that is written once an update)."""
import sys, re, statistics as S
from common import *
first=min(v[3] for v in KEYS.values())/1000; last=first+400
rows_=[tuple(map(float,l.split()[:3])) for l in open(sys.argv[3]) if len(l.split())>=3]
v=sorted(r[1] for r in rows_ if first<=r[0]<=last)
print(f"update ms from the first key's start: {len(v)} samples, median {S.median(v):.0f}, p95 {v[int(.95*(len(v)-1))]:.0f}, longest {v[-1]:.0f}; host load {min(r[2] for r in rows_ if first<=r[0]<=last):.0f}-{max(r[2] for r in rows_ if first<=r[0]<=last):.0f}")
D={}
for l in open(sys.argv[2]):
    m=re.match(r'(\d+) BOTPERF (\S+) .*?window_s=(\d+) calls=(\d+)',l)
    if m: D.setdefault(int(m[1]),{})[m[2]]=(int(m[4]),int(m[3]))
for t in sorted(D):
    if first-60<=t<=last+60: print(f"  {t-first:5.0f} s:",', '.join(f"{n} {c}/{w}s" for n,(c,w) in sorted(D[t].items()) if re.search('world|tick|map_update|mgr_update$',n))[:200])
