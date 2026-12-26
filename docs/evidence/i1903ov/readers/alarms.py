# alarms.py <archive> <run>: choices by worth of members other than the tank: did a cast that was under a kick order, or a creature's swings, make the prediction
import sqlite3,json,sys,collections as C,statistics as S
d=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); rn=int(sys.argv[2]); now=d.execute('select max(t) from damage_taken where run_id=?',(rn,)).fetchone()[0]
inst={}; K=C.defaultdict(list); E=C.defaultdict(list)
party={}
for g,i in d.execute('select distinct guid,instance_id from member_sample where run_id=?',(rn,)): inst[g]=i
for g,t,p in d.execute("select guid,t,payload from event_row where run_id=? and feature='controller' and type='order' and payload like '%\"kind\":\"kick\"%' and payload like '%\"state\":\"issued\"%'",(rn,)): K[inst.get(g)].append(t)
heal=C.defaultdict(list)
U={i:l for i,l,gg in d.execute('select id,low,guid from unit') if 'Player' in str(gg)}
for m,t,me,ca,pe,ar,ra in d.execute('select member,t,melee_pct,cast_pct,periodic_pct,arriving_pct,rate_loss_pct from heal_projection where run_id=?',(rn,)): heal[U.get(m)].append((t,(me or 0)/1000,(ca or 0)/1000,(pe or 0)/1000,(ar or 0)/1000,(ra or 0)/1000))
G=C.defaultdict(list)
for g,t,p in d.execute("select guid,t,payload from event_row where run_id=? and type='defensive_worth' and t<?",(rn,now-9000)):
    p=json.loads(p)
    if p['tank'] or p['deadly']: continue
    a=d.execute('select coalesce(sum(health_removed+absorbed),0),max(max_hp) from damage_taken where run_id=? and guid=? and t>=? and t<?',(rn,g,t,t+8000)).fetchone(); arr=100*a[0]/(a[1] or 1)
    k=any(-3000<=x-t<=2500 for x in K[inst.get(g)]); near=min(heal[g],key=lambda x:abs(x[0]-t),default=None)
    b=near[1:] if near and abs(near[0]-t)<700 else None
    G['false' if arr<.25*p['ahead_pct'] else 'true',k].append((p['ahead_pct'],arr,b,p['spell']))
for k,v in sorted(G.items()):
    B=[x[2] for x in v if x[2]]
    print(k[0],'alarm, a kick issued in the instance near it' if k[1] else 'alarm, no kick near it',len(v),'predicted %.0f arrived %.0f'%(S.median(x[0] for x in v),S.median(x[1] for x in v)),'| projection of 2.5 s beside it: melee, cast, periodic, arriving, rate',[round(S.mean(b[i] for b in B),1) for i in range(5)] if B else '-',len(B))
