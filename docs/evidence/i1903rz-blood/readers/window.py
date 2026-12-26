"""Each key from its first second to the death of Sentinel of Winter: when the boss is pulled and dies, the deaths, the party's damage (absorbed damage counted)
over the seconds in which a creature fights the party, to the pull, to the boss's death and to second 900. window.py ARCHIVE [ROUTE]"""
import sqlite3,sys,statistics as st
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True);want=sys.argv[2] if len(sys.argv)>2 else 'blood'
R=[]
for kid,run,ins,lv,s,rt,end in c.execute('select id,run_id,instance_id,level,started_ms,route,ended_ms from keystone_run where run_id=(select max(run_id) from keystone_run) order by id').fetchall():
    if want not in (rt or ''): continue
    M={g:(n,ro) for g,n,ro in c.execute('select guid,name,role from keystone_member where keystone_run=?',(kid,))};G=','.join(map(str,M))
    last=c.execute('select max(t) from member_sample where run_id=? and instance_id=?',(run,ins)).fetchone()[0];end=min(end or last,last)
    E=c.execute("select opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and name like 'Sentinel of Winter%' and opened_ms>=? order by opened_ms",(run,ins,s)).fetchall()
    pull=E[0][0] if E else None;kill=next((b for a,b,r in E if r=='kill'),None);stop=kill or end
    fights=c.execute('select begin_ms,coalesce(end_ms,?) from creature_combat where run_id=? and instance_id=? and begin_ms>=? order by begin_ms',(end,run,ins,s)).fetchall()
    def rate(to):
        a,L=None,[]
        for x,y in fights:
            y=min(y,to)
            if x>=to: continue
            if L and x<=L[-1][1]: L[-1][1]=max(L[-1][1],y)
            else: L.append([x,y])
        sec=sum(y-x for x,y in L)/1000
        return c.execute(f'select sum(amount+coalesce(absorbed,0)) from damage_done where run_id=? and guid in ({G}) and t between ? and ?',(run,s,to)).fetchone()[0]/sec/1e6,sec
    D=[(round((t-s)/1000,1),M[g][0],M[g][1]) for t,g in c.execute(f"select t,guid from event_row where run_id=? and guid in ({G}) and feature='death' and type='died' and t between ? and ? order by t",(run,s,stop))]
    r=[rate(x) if x else (0,0) for x in (pull,stop,s+900000)];T=lambda t:f'{(t-s)/1000:.0f}' if t else '-'
    pre=[d for d in D if not pull or d[0]<=(pull-s)/1000]
    print(f"{next(iter(M.values()))[0][-2:]} +{lv} pull {T(pull)} dead {T(kill)} | deaths to the pull {len(pre)}, to the end {len(D)} {D} | M a fight second: to the pull {r[0][0]:.3f} over {r[0][1]:.0f} s, to the end {r[1][0]:.3f} over {r[1][1]:.0f} s, to 900 {r[2][0]:.3f}")
    R.append((lv,(pull-s)/1000 if pull else None,(kill-s)/1000 if kill else None,len(D),r[0][0],r[1][0],r[2][0]))
for lv in sorted({x[0] for x in R}):
    Q=[x for x in R if x[0]==lv];m=lambda i:(lambda v:f'median {st.median(v):.3f} least {min(v):.3f} most {max(v):.3f} n {len(v)}' if v else '-')([x[i] for x in Q if x[i]])
    print(f'+{lv}: pull {m(1)} | dead {m(2)} | deaths a key {sum(x[3] for x in Q)/len(Q):.2f} | to the pull {m(4)} | to the end {m(5)} | to 900 {m(6)}')
