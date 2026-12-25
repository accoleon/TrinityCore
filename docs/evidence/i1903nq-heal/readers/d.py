"""Each death before 260 s: second of the fall (killed=1 in damage_taken or the health sample at 1), the last 12 s: hits, heals by healer/self/others, healer's casts, the victim's defensives."""
import sqlite3,sys,json,collections
DB,RUN,LIM=sys.argv[1],int(sys.argv[2]),260
c=sqlite3.connect(f'file:{DB}?mode=ro',uri=True)
GU={l:i for i,l in c.execute('select id,low from unit where entry=0')}
UE={i:(e,n) for i,e,n in c.execute('select id,entry,name from unit')}
only=sys.argv[3:] 
for k,inst,s0,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,instance_id',(RUN,)).fetchall():
    M={g:(n,s,r) for g,n,s,r in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(k,))}
    h=[g for g in M if 'heal' in M[g][2]][0]
    D=c.execute(f"select t,guid from event_row where run_id=? and t between ? and ? and type='died' and guid in ({','.join(map(str,M))}) order by t",(RUN,s0,s0+LIM*1000)).fetchall()
    for t,g in D:
        # the real fall: last damage row with hp<=1 or killed
        q=c.execute('select t,spell,health_removed,hp,max_hp,killed,source from damage_taken where run_id=? and guid=? and t between ? and ? order by t',(RUN,g,t-40000,t+50)).fetchall()
        kk=[r for r in q if r[5]] ; ft=kk[-1][0] if kk else t
        L=[r for r in q if ft-10000<=r[0]<=ft]; mx=max([r[4] or 1 for r in L] or [1])
        by=collections.Counter(); 
        for r in L: by[(r[1],UE.get(r[6],('?','?'))[1][:18])]+=100*(r[2] or 0)/mx
        H=collections.Counter()
        for by_,sp,ef in c.execute('select guid,spell,effective from heal_done where run_id=? and target=? and t between ? and ?',(RUN,GU.get(g),ft-10000,ft)):
            H['healer' if by_==h else 'self' if by_==g else 'oth']+=100*(ef or 0)/mx
        print(f"{rt[-8:]} i{inst} died-row {(t-s0)/1000:.1f} fall {(ft-s0)/1000:.1f} {M[g][0]} spec {M[g][1]} | 10 s: "+' '.join(f'{a[0]}/{a[1]}:{v:.0f}' for a,v in by.most_common(4))+' || '+' '.join(f'{a}:{v:.0f}' for a,v in H.items()))
