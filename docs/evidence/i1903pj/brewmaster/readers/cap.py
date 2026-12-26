import sys
from pblog import *
def capped(cs,bob,a,b):
    # the longest recharge at which the casts never lack a charge (1 in 12 may), and the share of time with both banked at it
    best=None
    for R10 in range(20,200,2):
        R=R10/10; ch=2.0;pt=a;cap=0;bad=0;ev=sorted([(t,0) for t in bob if a<=t<b]+[(t,1) for t in cs if a<=t<b])
        for t,k in ev+[(b,2)]:
            if t-pt>45: ch=2.0
            full=max(0,(t-pt)-(2-ch)*R) ; cap+=full if t-pt<=45 else 0; ch=min(2,ch+(t-pt)/R); pt=t
            if k==0: ch=2.0
            if k==1:
                if ch<.93: bad+=1
                ch=max(0,ch-1)
        if bad<=len(cs)/12: best=(R,cap/(b-a))
    return best
for ref in('24460440','26019547','26582959'):
    r=mc.resolve_ref(ref,cache); tk=next(g for g,p in r.players().items() if p['role']=='tank')
    C1={q:sorted(r.fs(e['timestamp']) for e in r.events('Casts','Friendlies',check=False) if e['type']=='cast' and e.get('sourceID')==tk and e['abilityGameID']==q) for q in(119582,115399)}
    # fights: windows of 90 s in which the tank is struck all along
    sw=sorted(r.fs(e['timestamp']) for e in r.events('DamageTaken','Friendlies',check=False) if e.get('targetID')==tk and e['abilityGameID']==1)
    W=[];a=sw[0];p=a
    for t in sw[1:]+[1e9]:
        if t-p>8:
            if p-a>40: W.append((a,p))
            a=t
        p=t
    o=[(b-a,capped(C1[119582],C1[115399],a,b)) for a,b in W]; o=[x for x in o if x[1]]
    T=sum(x[0] for x in o); print(ref,'fights',len(o),'seconds',round(T),'recharge at most',round(sum(x[0]*x[1][0] for x in o)/T,1),'both banked',round(sum(x[0]*x[1][1] for x in o)/T,2),'casts/min',round(60*sum(sum(a<=t<b for t in C1[119582]) for a,b in W)/T,1))
for db in('oq','or','pc')+tuple(sys.argv[1:]):
    d=sqlite3.connect(db+'.sqlite');o=[]
    for ki,inst,st,ru in d.execute("select id,instance_id,started_ms,run_id from keystone_run where route='log-24460440'").fetchall():
        g=d.execute('select guid from keystone_member where keystone_run=? and spec=268',(ki,)).fetchone()[0]
        k=d.execute('select min(t) from damage_taken where run_id=? and guid=? and killed=1',(ru,g)).fetchone()[0] or st+130000; e=(min(k,st+130000)-st)/1e3
        cs=[(t-st)/1e3 for t, in d.execute("select t from event_row where run_id=? and guid=? and type='stagger_cleared' and payload like '%:119582,%' order by t",(ru,g))]
        bo=[(t-st)/1e3 for t, in d.execute("select t from event_row where run_id=? and guid=? and type in('cast_verified','cast_unverified') and payload like '%:115399,%' order by t",(ru,g))]
        x=capped([c for c in cs if c<130],bo,38,e)
        if x: o.append((e-38,x,sum(38<=c<e for c in cs)))
    T=sum(x[0] for x in o); print(db,'keys',len(o),'recharge at most',round(sum(x[0]*x[1][0] for x in o)/T,1),'both banked',round(sum(x[0]*x[1][1] for x in o)/T,2),'casts/min',round(60*sum(x[2] for x in o)/T,1))
