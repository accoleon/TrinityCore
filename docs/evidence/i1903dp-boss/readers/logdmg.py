"""Party damage of the seven logs, millions: per 30 s from 180 s, and in the 60 s from the first blow on The Hoardmonger."""
from lib import *
for r in RUN:
    h=m.align.ref_side(ref(r),0,361)["hits"]; B=min(x[0] for x in h if x[4]==241812)
    print(r,"boss",round(B),"M per 30 s from 180",[round(sum(x[3] for x in h if t<=x[0]<t+30)/1e6) for t in range(180,360,30)],"60 s from the first blow",round(sum(x[3] for x in h if B<=x[0]<B+60)/1e6))
