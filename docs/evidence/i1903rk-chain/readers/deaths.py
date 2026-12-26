"""Every death of a set: second, member, killer, the hits of the last 6 s, and the defensives and heals ready then. usage: deaths.py ARCHIVE [UNTIL_S]"""
import sys, pathlib; sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / 'i1903qz/readers'))
from lib import *
d=opendb(sys.argv[1]); LIM=float(sys.argv[2]) if len(sys.argv)>2 else 1e9; rn,=d.execute('select max(run_id) from keystone_run').fetchone()
U={u:(e,lo) for u,e,lo in d.execute('select id,entry,low from unit')}
tabs={r[0] for r in d.execute("select name from sqlite_master where type='table'")}
for k,I,st,route in d.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by instance_id',(rn,)).fetchall():
    m={g:(s,n,r) for g,s,n,r in d.execute('select guid,spec,name,role from keystone_member where keystone_run=?',(k,))}
    G=','.join(map(str,m)); end,=d.execute('select max(t) from member_sample where run_id=? and instance_id=?',(rn,I)).fetchone()
    D=d.execute(f'select t,guid,source,spell from damage_taken where run_id=? and killed=1 and guid in({G}) and t>=? order by t',(rn,st)).fetchall()
    print(f'== {I} {route}: seen {round((end-st)/1000)} s, deaths {sum((t-st)/1000<=LIM for t,*_ in D)}')
    for t,g,u,sp in D:
        if (t-st)/1000>LIM: continue
        print(f'  {(t-st)/1000:.1f} s {m[g]} killed by entry {U.get(u,("?",))[0]} spell {sp}')
        for tt,uu,s2,hr,ab,mh in d.execute('select t,source,spell,health_removed,absorbed,max_hp from damage_taken where run_id=? and guid=? and t between ? and ? order by t',(rn,g,t-6000,t)):
            print(f'     {(tt-t)/1000:5.1f} {U.get(uu,("?",))[0]}/{s2} {100*((hr or 0)+(ab or 0))/max(1,mh or 1):.0f}% (absorbed {100*(ab or 0)/max(1,mh or 1):.0f}%)')
        for tt,gg,f,ty,pl in d.execute(f"select t,guid,feature,type,payload from event_row where run_id=? and guid in({G}) and t between ? and ? order by t",(rn,t-6000,t+500)):
            if ty in('death','death_cause','defensive_ready','ready_at_death','unused') or 'death' in ty: print('    ',round((tt-t)/1000,1),m[gg][0],ty,pl[:900])
        c=m[g]; P={gg:d.execute('select x,y,hp,max_hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(rn,gg,t-300)).fetchone() for gg in m}
        me=P[g]; print('     party',[(m[gg][0],round(math.hypot(p[0]-me[0],p[1]-me[1])/100),f'{100*p[2]//max(1,p[3])}%') for gg,p in P.items() if p])
