"""projection.py PICKLES LITE: the pulls the projection refused beside a fight (`N:projection`, `N:party_spikes`), counted by route pull, and for each `decide` row at +20 the
projected chance of a death and kill seconds beside the seconds until the gather's last creature died and the deaths meanwhile."""
import sys,re,pickle,json,collections as C
sys.path.insert(0,'/tmp/qt/docs/evidence/i1903qf/readers'); import mj
L=pickle.load(open(sys.argv[2],'rb')); R=C.Counter(); K=C.defaultdict(set)
for P in mj.load(sys.argv[1]):
    if P['lv']!=20: continue
    for e in P['ev']:
        d=e[4]
        if e[2]=='pull' and e[3]=='leftover' and d.get('result')=='refused':
            for m in re.findall(r'(\d+):([a-z_]+)',d.get('why') or ''): R[m]+=1; K[m].add(P['s'])
print('rows and keys by route pull and reason'); by=C.Counter()
for (n,w),v in R.items(): by[w]+=v
print('by reason',by.most_common())
for m,v in R.most_common(25): print(f"{m[0]:>10}:{m[1]:16} {v:4} rows in {len(K[m])} keys")
