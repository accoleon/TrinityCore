"""Ours: seconds from a creature's entry in combat (`pull engaged`) to its first blow on the tank, and the share of the stand's rate it deals the tank from entry to stand."""
import pickle,json,sqlite3,statistics as S,math
from collections import defaultdict
from atl import at
G=[g for g in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903ru/gathers-blows.pkl','rb')) if g['side']=='ours']
c=sqlite3.connect('file:'+__import__('os').environ['EVENTS']+'?mode=ro',uri=True)
nm={r[0]:r[1] for r in c.execute('select guid,name from bot')}
E=defaultdict(dict); k0=None
for u,t,x,y,p in c.execute("select guid,t,x,y,payload from event where run_id=2 and feature='pull' and type='engaged' and map=2825 order by t"):
    d=json.loads(p)
    if k0 is None: print(nm[u],p[:900]); k0=1
    s=nm[u][-2:]; k=d.get('guid') or d.get('creature_guid')
    if k and k not in E[s]: E[s][k]=(t/1000,d)
mult=lambda k:1.07**max(min(k,10)-1,0)*1.1**max(k-10,0)
def life(g,k,a,b): return max(0,min(b,g['dead'].get(k,1e18))-a)
R=defaultdict(lambda:[0,0])
for g in G:
    for k in g['first']: R[g['ent'][k]][1]+=life(g,k,g['stand'],g['stand']+10)
    for t,k,d,_ in g['T']:
        if g['stand']<=t<g['stand']+10: R[g['ent'][k]][0]+=d/mult(g['lv'])
rate={k:v[0]/v[1] for k,v in R.items() if v[1]>20}
B=defaultdict(lambda:[0,0,[],0]); n=0
for g in G:
    draws=[(t,d) for t,d in g['rows'] if d.get('result')=='draw' and not d.get('cast_result')]
    for k,t1 in g['first'].items():
        e=E[g['id']].get(k)
        if not e: n+=1; continue
        t0=e[0]
        if t0>=g['stand'] or t1-t0>30: continue
        r=rate.get(g['ent'][k]); 
        if not r: continue
        by='drawn from range' if any(-0.5<=t0-t<=3 for t,_ in draws) else 'walked in'
        bl=[x[0] for x in g['T'] if x[1]==k]
        for key in(by,'all',g['lv']):
            v=B[key]; v[3]+=1; v[1]+=life(g,k,t0,g['stand'])*r; v[0]+=sum(x[2] for x in g['T'] if x[1]==k and t0-1<=x[0]<g['stand'])/mult(g['lv'])
            if bl: v[2].append(bl[0]-t0)
print('no engaged row',n)
for k,v in B.items(): q=sorted(v[2]); print(k,'creatures',v[3],'share from entry in combat %.2f'%(v[0]/v[1]),'s to the first blow p25/50/75',[round(q[int(len(q)*p)],1) for p in(.25,.5,.75)])
