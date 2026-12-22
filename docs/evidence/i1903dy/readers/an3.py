from cmp import *
import sqlite3,json,bisect
R,meta=norm_ref(); O=norm_ours()
dec=collections.defaultdict(list)
for d,runs in (('dd','3,5'),('df','2,3'),('dn','3')):
    c=sqlite3.connect(f'{d}.sqlite'); hold={}
    for r,p in c.execute(f"select run_id,payload from event where run_id in ({runs}) and feature='run' and type='keystone' and payload like '%running%'"):
        p=json.loads(p); hold[(r,p['group'])]=p['holder'][-2:]
    for r,t,p in c.execute(f"select run_id,t,payload from event where run_id in ({runs}) and feature='pull' and type='capacity'"):
        p=json.loads(p)
        if p.get('result') in('decide','outcome') and (r,p['group']) in hold: dec[(d,r,hold[(r,p['group'])])].append((t,p))
def size(x):
    L=dec[(x['set'],x['run'],x['party'])]; best=None
    for t,p in L:
        if t>x['t0']: break
        if p['result']=='decide': best=p
    if not best: return None
    return best['chosen']
NT=[x for x in O if x['cls']!='Monk']
def m1(x):
    H=[p for t,p,a,b in x['r']['dmg'] if t>=x['t0']-300 and p['spell']==1238725 and p['max_hp']>1e4]
    return H[0]['max_hp']/BASE[x['cls']] if H else None
for x in O: x['m1']=m1(x); x['sz']=size(x)
def grp(L,key,lab):
    G=collections.defaultdict(list)
    for x in L: G[key(x)].append(x)
    print('--',lab)
    for k in sorted(G,key=str): show(G[k],str(k))
def st1(v):
    if v is None: return None
    s=[(abs(v-.85**n),n,'AV') for n in range(9)]+[(abs(v-.909*.85**n),n,'noAV') for n in range(9)]
    b=min(s); return (b[1],b[2]) if b[0]<.02 else ('other',round(v,1))
grp(NT,lambda x:st1(x['m1']),'Insatiable stacks and Ancestral Vigor at first tick')
grp(NT,lambda x:x['sz'] if x['sz'] is None else min(x['sz'],12)//3*3,'chosen creatures')
T=collections.Counter(st1(x['m1']) for x in NT); print(T)
print('ref stacks at first tick:')
for x in R:
    if x['role']!='tank':
        h=[e for e in x['r']['dmg'] if e['timestamp']>=x['r']['t0']-300 and e.get('maxHitPoints')]
        x['m1']=h[0]['maxHitPoints']/x['M'] if h else None
print(collections.Counter(st1(x['m1']) for x in R if x['role']!='tank'))
pickle.dump([{k:v for k,v in x.items() if k!='r'} for x in O],open('o3.pkl','wb'))
