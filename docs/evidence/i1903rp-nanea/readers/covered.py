"""Distances from each Volatile Totem at its summon to the patches lying then: logs and wave."""
import pickle,sqlite3,sys,math,collections as C
def near(V,P):
    r=[]
    for a,x,y in V:
        q=[math.hypot(x-px,y-py) for t,px,py in P if t<a+1 and t+30>a]
        if q: r.append((min(q),len(q)))
    return r
allr=[]; S={}
for x in ('24460440','23351536','23320902','24953478','26582959','26019547','27677950'):
    d=pickle.load(open(f'/tmp/qe/log-{x}.pkl','rb')); act=d['act']; T=d['T']; z=d['zero']; ts=lambda e:(e['timestamp']-z)/1000
    ids={i for i,a in act.items() if a.get('gameID')==272074}
    born={(e['targetID'],e.get('targetInstance',0)):ts(e) for e in T['Summons','Enemies'] if e.get('targetID') in ids}
    V={}
    for e in T['DamageDone','Friendlies']:
        k=(e.get('targetID'),e.get('targetInstance',0))
        if k[0] in ids and e.get('resourceActor')==2 and 'x' in e: V.setdefault(k,(born.get(k,ts(e)-1),e['x']/100,e['y']/100))
    # patches at casts too: hits (1247366), position of the member struck
    P=[(ts(e),e['x']/100,e['y']/100) for e in T['DamageTaken','Friendlies'] if e.get('abilityGameID')==1247366 and 'x' in e]
    S[x]=(V,P); r=near(V.values(),P); allr+=r; print(x,sorted(round(a,1) for a,_ in r))
print('logs',sorted(round(a,1) for a,_ in allr),'patches lying',sum(n for _,n in allr)/len(allr))
w=[]
d=sqlite3.connect('file:rk.sqlite?mode=ro',uri=True)
for i,s0 in d.execute('select instance_id,started_ms from keystone_run where run_id=(select max(run_id) from keystone_run)').fetchall():
    V=[((a-s0)/1e3,x/100,y/100) for a,x,y in d.execute('select min(t),x,y from creature_sample c join unit u on u.id=c.unit where u.entry=272074 and instance_id=? group by unit',(i,))]
    P=[((t-s0)/1e3,x/100,y/100) for t,x,y in d.execute('select t,x,y from damage_taken where instance_id=? and spell=1247366',(i,))]
    w+=near(V,P)
print('wave',sorted(round(a,1) for a,_ in w),sum(n for _,n in w)/len(w))
for c in(3.5,5,7.5): print('<',c,'logs %d of %d'%(sum(a<c for a,_ in allr),len(allr)),'wave %d of %d'%(sum(a<c for a,_ in w),len(w)))
