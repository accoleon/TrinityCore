"""Every death of a set: second, member, killer, the hits of its last 5 s, and the interrupts and defensives last used. usage: deaths.py DB"""
from lib import *
NAMES={1297778:'Arc Lightning',1241214:'Earth Bolt',1246687:'Lightning Bolt'}
d=opendb(sys.argv[1]); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
U={u:(e,n) for u,e,n in d.execute('select id,entry,name from unit')}
for k,i,st,en,route,res in d.execute('select id,instance_id,started_ms,ended_ms,route,result from keystone_run where run_id=? order by instance_id',(rn,)).fetchall():
    m={g:(sp,n) for g,sp,n in d.execute('select guid,spec,name from keystone_member where keystone_run=?',(k,))}; gu=','.join(map(str,m))
    D=d.execute(f'select t,guid,source,spell,health_removed,max_hp from damage_taken where run_id=? and guid in({gu}) and killed>0 and t>=? order by t',(rn,st)).fetchall()
    last=d.execute(f'select max(t) from member_sample where run_id=? and guid in({gu})',(rn,)).fetchone()[0]
    print(f'== {i} {route} seen {round((last-st)/1000)} s result {res} deaths {len(D)}')
    for t,g,u,sp,hr,mh in D:
        h=d.execute('select t,source,spell,health_removed,absorbed from damage_taken where run_id=? and guid=? and t between ? and ? order by health_removed desc limit 4',(rn,g,t-5000,t)).fetchall()
        bad=d.execute(f'select count(*) from damage_taken where run_id=? and guid=? and t between ? and ? and spell in(1297778,1241214)',(rn,g,t-5000,t)).fetchone()[0]
        cd={}
        for tt,pl in d.execute("select t,payload from event_row where run_id=? and guid=? and type in('defensive','external_cast') and t between ? and ? order by t",(rn,g,t-120000,t)):
            j=json.loads(pl); cd[j.get('spell_name') or j.get('spell')]=round((t-tt)/1000)
        f=lambda u,s:f"{U.get(u,('?','?'))[1]}/{NAMES.get(s,s)}"
        print(f"  {round((t-st)/1000,1)} spec {m[g][0]} by {f(u,sp)} | two casts in 5 s: {bad} | "+'; '.join(f"-{(t-x[0])/1000:.1f} {f(x[1],x[2])} {100*(x[3] or 0)//max(1,mh or 1)}%" for x in h)+f" | defensives s ago {cd}")
