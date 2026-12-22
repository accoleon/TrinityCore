#!/usr/bin/env python3
"""ticks.py LOG START_MS [MINUTES=20]: world updates over 300 ms and 1 s, and per source, of the BOTPERF_STALL lines of a window"""
import re,sys,collections
log,a=sys.argv[1],int(sys.argv[2]); b=a+int(sys.argv[3] if len(sys.argv)>3 else 20)*60000
R=re.compile(r'BOTPERF_STALL (\S+)(?: map=(\d+))? end_ms=(\d+) wall_ms=(\d+) cpu_ms=(\d+)(?: queued_ms=\d+)? waits=(\d+) preempted=(\d+)(.*)')
rows=set()
for l in open(log,errors='replace'):
    m=R.search(l)
    if m and a<=int(m[3])<=b: rows.add(m.groups())
def show(n,v):
    if v: print(f"{n:44s} n>=150 {len(v):3d}  >=300 {sum(x>=300 for x,_ in v):3d}  >=1000 {sum(x>=1000 for x,_ in v):3d}  longest {max(v)[0]:5d}  wall sum {sum(x for x,_ in v):6d}  cpu sum {sum(c for _,c in v):6d}")
t=[r for r in rows if r[0]=='world_tick']; print('window',a,b); show('world_tick',[(int(r[3]),int(r[4])) for r in t])
S=collections.defaultdict(list)
for r in rows:
    if r[0]=='world_maps': continue
    ph=re.findall(r'(\w+)=(\d+)',r[7])
    if not ph: continue
    k,ms=max(ph,key=lambda p:int(p[1]))
    if k=='maps': continue
    wall,cpu,waits=int(r[3]),int(r[4]),int(r[5])
    why='' if cpu*2>=wall else (' [blocked]' if waits and int(r[6])<20 else ' [waits for a processor]')
    S[f"{r[0]}{' '+r[1] if r[1] else ''} {k}{why}"].append((wall,cpu))
for k,v in sorted(S.items(),key=lambda x:-sum(w for w,_ in x[1])): show('  '+k,v)
