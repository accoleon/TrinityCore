import sys,json
sys.argv=[sys.argv[0],sys.argv[1] if len(sys.argv)>1 else '/tmp/sr/sg/bots-events.sqlite']
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903sg/tree/docs/evidence/i1903sg-plus21/readers')
from common import *
C={}
for k,(l,*_) in KEYS.items():
    for t,g,p in rows(k,'pull','capacity'):
        if p.get('chain')==1100 and p.get('result')=='decide': C.setdefault(l,p)
ks=list(C)
for f in C[ks[0]]:
    v=[C[l].get(f) for l in ks]
    if len(set(map(str,v)))>1 and f not in('members','seed_damage','group','instance_id'):
        print(f, ' | '.join(f"{x:.3g}" if isinstance(x,float) else str(x) for x in v))
for l in ks: print(l,C[l]['members'][:400]); print('  ',C[l]['seed_damage'])
