"""How near the tank passes the place a pack stood (its first contacts within 2.5 s of each other and 25 yd), and the way of our draws: as recorded, and with the run in after a strike"""
import pickle,math,statistics as S,sys
from collections import defaultdict
from atl import at
sys.argv=['x']; G=pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903ru/gathers-blows.pkl','rb')); O=pickle.load(open('slim.pkl','rb'))
POS={}
for o in O.values():
    for t,g,y,d,x,z in o['pull']:
        if y=='engaged' and d.get('spawn_id'): POS.setdefault(d['spawn_id'],[]).append((d.get('home_x',d['x']),d.get('home_y',d['y'])))
POS={k:(S.median(a for a,b in v),S.median(b for a,b in v)) for k,v in POS.items()}
q=lambda v,p:round(sorted(v)[int(len(v)*p)],1)
# logs: nearest pass
def packs(g):
    c=[]
    for k,t in sorted(g['first'].items(),key=lambda x:x[1]):
        p=[x for x in g['pos'].get(k,[]) if abs(x[0]-t)<2]
        if not p: continue
        p=min(p,key=lambda x:abs(x[0]-t))[1:3]
        for z in c:
            if t-z['t']<2.5 and math.dist(p,z['p'][0])<20: z['p'].append(p); break
        else: c.append(dict(t=t,p=[p]))
    return c
near=defaultdict(list)
for g in G:
    if g['side']!='logs': continue
    P=packs(g)
    for i,z in enumerate(P):
        c=(sum(a for a,b in z['p'])/len(z['p']),sum(b for a,b in z['p'])/len(z['p']))
        tr=[x for x in g['track'] if z['t']-4<=x[0]<=min(g['stand'],z['t']+6)]
        if len(tr)<4: continue
        near['first' if i==0 else 'last' if i==len(P)-1 else 'middle'].append(min(math.dist(c,x[1:3]) for x in tr)); near['all'].append(near['first' if i==0 else 'last' if i==len(P)-1 else 'middle'][-1])
for k,v in near.items(): print('logs nearest pass',k,len(v),'p25/50/75',q(v,.25),q(v,.5),q(v,.75))
# ours
nr=[]; W=defaultdict(float); n=0; sec=defaultdict(float); extra=[]
def walk(start,heads,stand,tag,runin):
    p=start; yd=0; 
    for i,h in enumerate(heads):
        d=math.dist(p,h); go=max(0,d-tag); 
        if d>0: p=(p[0]+(h[0]-p[0])*go/d,p[1]+(h[1]-p[1])*go/d); yd+=go
        last=i==len(heads)-1
        if runin and not (last and stand):
            d=math.dist(p,h); go=min(runin,max(0,d-3))
            if d>0: p=(p[0]+(h[0]-p[0])*go/d,p[1]+(h[1]-p[1])*go/d); yd+=go
    if stand: yd+=math.dist(p,stand)
    return yd
for g in G:
    if g['side']!='ours': continue
    dr=[(t,d) for t,d in g['rows'] if d.get('result')=='draw' and not d.get('cast_result') and g['contact']-2<=t<g['stand']]
    for t,d in dr:
        h=POS.get(d['spawn_id']); tr=[x for x in g['track'] if t-1<=x[0]<=min(g['stand'],t+6)]
        if h and tr: nr.append(min(math.dist(h,x[1:3]) for x in tr))
    heads=[]
    for t,d in g['rows']:
        if g['contact']-4<=t<g['stand'] and d.get('result') in('draw','target') and d.get('spawn_id') in POS:
            h=POS[d['spawn_id']]
            if not heads or min(math.dist(h,x) for x in heads)>12: heads.append(h)
    if len(heads)<1: continue
    a=at(g['track'],g['contact']) or min(g['track'],key=lambda x:abs(x[0]-g['contact']))[1:3]; st=next((d for t,d in g['rows'] if d.get('result')=='regroup' and g['contact']<=t<=g['stand']+1),None); st=(st['wait_x'],st['wait_y']) if st else None
    real=sum(math.dist(x[1:3],y[1:3]) for x,y in zip([x for x in g['track'] if g['contact']<=x[0]<=g['stand']],[x for x in g['track'] if g['contact']<=x[0]<=g['stand']][1:]))
    n+=1; o=walk(a,heads,st,35,0); W['recorded']+=real; W['drawn from 35 yd']+=o
    for r in(0,8,12,17,30): W[f'strike at 28, run in {r}']+=walk(a,heads,st,28,r)
    W['packs']+=len(heads); W['to a party stand']+=st is not None
print('ours nearest pass of a drawn head',len(nr),q(nr,.25),q(nr,.5),q(nr,.75)); print(n,'gathers; a gather:',{k:round(v/n,1) for k,v in W.items()})
