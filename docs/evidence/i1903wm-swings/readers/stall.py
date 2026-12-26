"""stall.py ARCHIVE: per key the gaps of 1000 ms and longer between two consecutive rows of the party in member_sample, damage_taken and damage_done, and each
death with the longest such gap that ended in the 6 s before it (0: none)."""
from common import *
touched=set(); tot=0
for k,(l,run,inst,a,b) in KEYS.items():
    G=','.join(map(str,guids(k)))
    ts=sorted({t for q in ('member_sample','damage_taken','damage_done') for t, in c.execute(f'select t from {q} where run_id={run} and guid in ({G}) and t between {a} and {b}')})
    g=[(y,y-x) for x,y in zip(ts,ts[1:]) if y-x>=1000]; tot+=len(g)
    d=[(f"{MEMBERS[x][1][:6]} {sec(k,t):.1f} s",max([w for e,w in g if t-6000<=e<=t+300],default=0)) for t,x,_ in rows(k,'death','died')]
    if any(w for _,w in d): touched.add(l)
    print(l,'gaps',[(round(sec(k,e)),w) for e,w in g],'| deaths',d)
print('gaps',tot,'| keys with a death after a stall',sorted(touched))
