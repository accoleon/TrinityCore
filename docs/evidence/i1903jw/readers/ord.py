"""ord.py PKL PARTY:EFFIGY..: the orders on one Effigy (member, state, reason) and what it loses"""
import sys; sys.path.insert(0,'rd')
from common import *
gid=lambda k:int(k.split('-')[-1],16) if isinstance(k,str) else int(k)
O=pickle.load(open(sys.argv[1],'rb'))
for a in sys.argv[2:]:
    s,g=a.split(':'); g=int(g); P=O[s]; print('==',a); ids=set()
    for t,m,k,d in P['other']:
        if k!='controller.order' or d.get('kind')!='target': continue
        if gid(d.get('target_guid') or 0)==g or (m,d['order_id']) in ids:
            ids.add((m,d['order_id'])); print(f"  {t:6.1f} {m:7} {d['state']:9} {d.get('reason') or ''}")
    v=[x for x in P['done'] if gid(x[5])==g]; q=C.defaultdict(float)
    for x in v: q[int(x[0]//2*2)]+=x[3]/2e3
    print('  loss k/s per 2 s',{k:round(z) for k,z in sorted(q.items())})
