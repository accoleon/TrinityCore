"""Distance between the Spirit (its position at the 1238760 cast bar) and the Effigy it summons."""
import collections,math
from table import O,R,md,pc
v=[]
for r in R:
    if not r['pos'] or not r['sum_known']: continue
    b=[z for z in O[r['d']]['SB'].get(r['k'],[]) if 0<=r['ts']-z[0]<=2600]
    if b: v.append(math.hypot(b[-1][2]-r['pos'][0],b[-1][3]-r['pos'][1]))
print('n',len(v),'median',md(v),'p10',pc(v,.1),'p90',pc(v,.9),collections.Counter(int(x) for x in v).most_common(16))
