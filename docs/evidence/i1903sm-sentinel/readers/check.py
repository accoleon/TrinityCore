"""check.py DB: the wave against its criteria: Banish orders and their end, Raging Squall strikes a fight, the second of its cycle in which the boss leaves the Raging Squalls (10 yd from where it
stood as they were cast), Glacial Torment ticks a minute and their damage, Rimeshatter circles soaked and Rime Detonation waves."""
import sqlite3,sys,math,json,collections as C,statistics as S
from dl import fights
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); O=C.Counter(); G=[]; late=[]; allq=[]; rd=0; sk=0; run=d.execute('select max(run_id) from encounter').fetchone()[0]
for eid,r,inst,a,e,res,ks in fights(d,3208):
    if r!=run: continue
    who=f'i{inst} {ks[2]} +{ks[1]}'
    st=C.defaultdict(list)
    for t,g,p in d.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and type='order' and t between ? and ? and payload like '%\"boss_add\"%' order by t",(r,inst,a,e)):
        q=json.loads(p); st[q['order_id']].append((round((t-a)/1000,1),q['state'],q.get('reason'),q.get('target_entry')))
    ends=C.Counter()
    for v in st.values():
        k=v[-1]; lab=k[1]+(':'+k[2] if k[2] else ''); ends[lab]+=1; O[lab]+=1
        if k[1] not in('landed',): print('   order',who,v)
    n=d.execute('select count(*) from damage_taken where run_id=? and instance_id=? and spell=1235641 and t between ? and ?',(r,inst,a,e)).fetchone()[0]
    B=d.execute('select cs.t,cs.x/100.0,cs.y/100.0 from creature_sample cs join unit u on u.id=cs.unit where cs.run_id=? and cs.instance_id=? and u.entry=244100 and cs.t between ? and ? order by cs.t',(r,inst,a,e)).fetchall()
    def at(s):
        x=[q for q in B if q[0]<=s]; return x[-1][1:] if x else None
    lv=[]
    for c in range(6):
        s=a+13100+c*63100
        if s+15000>e or not at(s): break
        p=at(s); k=next((i/4 for i in range(0,200) if (lambda q:q and math.hypot(q[0]-p[0],q[1]-p[1])>10)(at(s+i*250))),None)
        lv.append(round(13.1+k,1) if k is not None else 99)
    allq+=lv; late+=[(who,c,x) for c,x in enumerate(lv) if x>24]
    T=d.execute('select count(*),sum(health_removed+absorbed) from damage_taken where run_id=? and instance_id=? and spell=1235549 and t between ? and ?',(r,inst,a,e)).fetchone(); m=(e-a)/60000
    w=[x for x, in d.execute('select t from damage_taken where run_id=? and instance_id=? and spell=1263597 and t between ? and ? order by t',(r,inst,a,e))]; w=[x for i,x in enumerate(w) if not i or x-w[i-1]>1500]
    s1=[x for x, in d.execute('select t from damage_taken where run_id=? and instance_id=? and spell=1263590 and t between ? and ? order by t',(r,inst,a,e))]; s1=[x for i,x in enumerate(s1) if not i or x-s1[i-1]>700]
    rd+=len(w); sk+=len(s1); G.append((T[0]/m,(T[1] or 0)/m/1e6,n))
    print(who,res,'%.0f s'%((e-a)/1000),'Banish',dict(ends),'squall strikes',n,'boss leaves at',lv,'Glacial Torment %.1f a minute, %.2fM a minute'%(T[0]/m,(T[1] or 0)/m/1e6),'soaked',len(s1),'Rime Detonation',['%.1f'%((x-a)/1000) for x in w])
print('Banish orders',dict(O)); print('boss leaves: median',S.median(allq),'latest',max(allq),'later than 24 s',late)
print('squall strikes a fight',sorted(x[2] for x in G)); print('Glacial Torment ticks a minute: median %.1f, damage %.2fM'%(S.median(x[0] for x in G),S.median(x[1] for x in G))); print('Rimeshatter soaks',sk,'Rime Detonation waves',rd)
