import sys; sys.path.insert(0,'/tmp/ob')
from d import *
import pickle
S=pickle.load(open('/tmp/ob/logev.pkl','rb')); own={a:x for a,x in S['act'].items()} if isinstance(S['act'],dict) else {}
pl=S['pl']
def own_of(i):
    if i in pl: return i
    a=own.get(i) or {}
    return a.get('petOwner') if isinstance(a,dict) else None
T=list(range(20,130,10))
r=C.defaultdict(lambda:C.Counter())
for e in S['dd']:
    o=own_of(e['sourceID']); 
    if o in pl: r[pl[o][0]][int(e['t']//10*10)]+=e.get('amount',0)+(e.get('absorbed') or 0)
for s in r: print('LOG',s.ljust(20),' '.join('%5.1f'%(r[s][t]/1e6) for t in T),'%.0f'%(sum(r[s][t] for t in T)/1e6))
print('LOG',''.ljust(20),' '.join('%5.1f'%(sum(r[s][t] for s in r)/1e6) for t in T),'%.0f'%(sum(sum(r[s][t] for t in T) for s in r)/1e6))
SP={268:'Brew',65:'Pal',62:'Arcane',261:'Sub',266:'Demo'}
for k in keys():
    tot=C.Counter()
    for g,(n,sp,ro) in sorted(k['M'].items(),key=lambda z:z[1][1]):
        q=C.Counter(dict(c.execute("select cast((t-?)/10000 as int)*10,sum(amount) from damage_done where run_id=? and instance_id=? and guid=? and t between ? and ? group by 1",(k['s'],k['run'],k['inst'],g,k['s']+20000,k['s']+130000))))
        tot+=q; print(k['name'],SP[sp].ljust(20),' '.join('%5.1f'%(q[t]/1e6) for t in T),'%.0f'%(sum(q[t] for t in T)/1e6))
    print(k['name'],'ALL'.ljust(20),' '.join('%5.1f'%(tot[t]/1e6) for t in T),'%.0f'%(sum(tot[t] for t in T)/1e6))
