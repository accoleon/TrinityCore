"""Per key and stretch: the party's damage, and the area casts of members refused over a creature already in combat, by creature. refused.py ARCHIVE LO HI [ROUTE]"""
import sqlite3,sys,json,collections as C,statistics as st
a,lo,hi=sys.argv[1],float(sys.argv[2]),float(sys.argv[3]);R=sys.argv[4] if len(sys.argv)>4 else 'blood'
c=sqlite3.connect(f'file:{a}?mode=ro',uri=True);run=c.execute('select max(run_id) from keystone_run').fetchone()[0];T=C.defaultdict(C.Counter);Q=C.defaultdict(list)
for kid,ins,lv,s in c.execute('select id,instance_id,level,started_ms from keystone_run where run_id=? and route=? order by id',(run,R)).fetchall():
    M=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(kid,)));G=','.join(map(str,M));x,y=s+lo*1000,s+hi*1000
    d=dict(c.execute(f'select guid,sum(amount+coalesce(absorbed,0))/1e6 from damage_done where run_id=? and guid in ({G}) and t between ? and ? group by 1',(run,x,y)))
    n=C.Counter();who=C.Counter()
    for g,p in c.execute(f"select guid,payload from event_row where run_id=? and guid in ({G}) and feature='pull' and type='open_refused' and t between ? and ?",(run,x,y)):
        p=json.loads(p)
        if p['in_combat'] and p['role']!='tank': n[p['target']]+=p['refused'];who[M[g][:5]]+=p['refused']
    T[lv]+=n;Q[lv].append(sum(d.values()));print(f"+{lv} {next(iter(M.values()))[-2:]} damage {sum(d.values()):.0f}M",{M[g][:5]:round(v) for g,v in d.items()},'refused',sum(n.values()),dict(who),dict(n))
for lv in T: print(f'+{lv} median damage {st.median(Q[lv]):.0f}M refused a key {sum(T[lv].values())/len(Q[lv]):.1f}',dict(T[lv].most_common(8)))
