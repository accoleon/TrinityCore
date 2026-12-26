"""Size of Spoiled Supplies on a member, as a share of its full health: one hit, and the sum of all damage in the 3 s from a wave's first hit on it; health before it. Logs and keys by one rule."""
from split import *
import statistics as st, sys
SP=1234734
def out(label,ev,role):  # ev: (t,g,spell,taken incl. absorbed, removed, hp after, max)
    one=[(e[4]/e[6]*100,e[3]/e[6]*100) for e in ev if e[2]==SP and e[6]]
    ws=[];last={}
    for e in sorted(ev):
        if e[2]==SP and e[0]-last.get(e[1],-9)>4:
            last[e[1]]=e[0]; s=[x for x in ev if x[1]==e[1] and e[0]-.01<=x[0]<=e[0]+3]
            ws.append((sum(x[3] for x in s)/e[6]*100,sum(x[4] for x in s)/e[6]*100,min(100,(e[5]+e[4])/e[6]*100),role.get(e[1])))
    if not one: return print(label,'none')
    q=lambda v,p: sorted(v)[int(p*(len(v)-1))]
    print(f"{label:14s} a hit: with shields {st.median(x[1] for x in one):3.0f}%, health lost {st.median(x[0] for x in one):3.0f}% | 3 s: with shields median {st.median(w[0] for w in ws):3.0f} p90 {q([w[0] for w in ws],.9):3.0f}, health lost {st.median(w[1] for w in ws):3.0f} p90 {q([w[1] for w in ws],.9):3.0f} | health before median {st.median(w[2] for w in ws):3.0f} p10 {q([w[2] for w in ws],.1):3.0f}")
for run in ('23320902','23351536','24953478','24460440','22537757'):
    lay,r,d,s,L=log(run); a,b=s.boss[3207]; ev=[]
    for e in r.events('DamageTaken'):
        t=r.fs(e['timestamp'])
        if e['type']=='damage' and e.get('targetID') in L['members'] and a<=t<=b and e.get('maxHitPoints'):
            ev.append((t,e['targetID'],e.get('abilityGameID'),e.get('amount',0)+(e.get('absorbed') or 0),e.get('amount',0),e.get('hitPoints') or 0,e['maxHitPoints']))
    if not ev: print(run,'no health in the rows',[k for k in e][:20])
    else: out('log '+run,ev,{g:m['role'] for g,m in L['members'].items()})
for a in sys.argv[1:]:
    path,ps=a.split('@')
    for p in ps.split(','):
        db,k,rows,side,*_=key(path,p); lo,hi=side.boss[3207]
        ev=[((t-k.start_ms)/1000,g,s,(x or 0)+(ab or 0),x or 0,h or 0,m) for t,g,s,x,ab,h,m in db.con.execute('select t,guid,spell,health_removed,absorbed,hp,max_hp from damage_taken where run_id=? and instance_id=? and t between ? and ?',(k.run,k.instance,k.start_ms+lo*1000,k.start_ms+hi*1000))]
        out(path.split('/')[-2]+' '+p,ev,{g:m['role'] for g,m in k.members.items()})
