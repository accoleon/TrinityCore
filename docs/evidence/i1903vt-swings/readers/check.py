"""check.py ARCHIVE ROUND,... : per party of the rounds: deaths, the boss's swings on members other than the tank in the first 10 s, the first blow, every fatal hit Purgatory took, time to the kill of the staged pack's Matriarchs, the boss's health lost at 60 s, server stalls."""
import sys,sqlite3,json,re
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); R=sys.argv[2].split(',')
u={i:(e,n) for i,e,n in c.execute('select id,entry,name from unit')}
tot={}
for rnd in R:
    T=dict(plays=0,deaths=0,dplays=0,sw=0,pulls=0,purg=0,pdead=0); print('== round',rnd)
    for kid,s,en in c.execute("select distinct k.id,k.started_ms,k.ended_ms from keystone_run k join keystone_member m on m.keystone_run=k.id where m.name like ? order by m.name",(f'%{rnd}_',)).fetchall():
        m={g:(n,sp) for g,n,sp in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(kid,))}; gs=','.join(map(str,m)); lab=next(iter(m.values()))[0][-1]; tk=[g for g in m if m[g][1]==250][0]; T['plays']+=1
        D=[((t-s)/1000,m[g][0],json.loads(p)) for t,g,p in c.execute(f"select t,guid,payload from event_row where guid in ({gs}) and feature='death' and type='died' and t>=? order by t",(s,))]
        T['deaths']+=len(D); T['dplays']+=bool(D)
        line=[f"{rnd}{lab} deaths {len(D)}"+''.join(f" [{t:.0f}s {n[:6]} by {d['killer_name'] or 'self'}]" for t,n,d in D[:5])]
        last=c.execute(f"select max(t) from member_sample where guid in ({gs})").fetchone()[0]
        z=None
        ids=','.join(str(i) for i,(e,_) in u.items() if e==244100) or '0'
        q=c.execute(f'select t,guid from damage_done where guid in ({gs}) and target in ({ids}) and t>? order by t limit 1',(s,)).fetchone()
        if q:
            z=q[0]; T['pulls']+=1
            tf=c.execute(f'select min(t) from damage_done where guid=? and target in ({ids}) and t>?',(tk,s)).fetchone()[0]
            sw=c.execute(f"select t,guid,health_removed+absorbed from damage_taken where guid in ({gs}) and guid<>? and spell=0 and source in ({ids}) and t between ? and ?",(tk,z-1000,z+10000)).fetchall(); T['sw']+=len(sw)
            h=c.execute(f"select hp,max_hp from creature_sample where unit in ({ids}) and instance_id=(select instance_id from keystone_run where id=?) and t between ? and ? order by t desc limit 1",(kid,z+50000,z+60000)).fetchone()
            hold=c.execute(f"select count(*) from event_row where guid in ({gs}) and type='left_to_tank' and payload like '%boss_opening%' and t between ? and ?",(z-3000,z+10000)).fetchone()[0]
            line.append(f"boss {(z-s)/1000:.0f}s first {m[q[1]][0][:5]} tank {'+%.1f'%((tf-z)/1000) if tf else None} swings {[(round((t-z)/1000,1),m[g][0][:5],a) for t,g,a in sw]} waits {hold} health at 60 s {100*h[0]/h[1]:.1f}%" if h else f"boss {(z-s)/1000:.0f}s swings {len(sw)}")
        else:
            mt=[i for i,(e,_) in u.items() if e==241808]
            k=c.execute(f"select d.target,min(d.t),max(d.t),max(d.flags&1) from damage_done d where d.guid in ({gs}) and d.target in ({','.join(map(str,mt)) or 0}) and d.t>? group by 1",(s,)).fetchall()
            line.append('Matriarchs '+' '.join(f"{(a-s)/1000:.0f}-{(b-s)/1000:.0f}{'+' if f else ' alive'}" for _,a,b,f in k)+f" | fight begins {(c.execute(f'select min(t) from damage_taken where guid=? and t>? and source is not null',(tk,s)).fetchone()[0]or s)-s} ms")
        lp=0
        for t,src,hr,ab,mx in c.execute("select t,source,health_removed,absorbed,max_hp from damage_taken where guid=? and t>? and killed=1 and absorbs like '%114556%' order by t",(tk,s)).fetchall()+c.execute("select t,source,health_removed,absorbed,max_hp from damage_taken where guid=? and t>? and absorbs like '%114556%' and killed=0 order by t",(tk,s)).fetchall():
            if t-lp<3100: continue
            lp=t; d=any(t<=s+x*1000<=t+3500 and n==m[tk][0] for x,n,_ in D); T['purg']+=1; T['pdead']+=d
            a=[x for x,_ in ((x,p) for x,p in c.execute("select t,payload from event_row where guid=? and type='cast_verified' and t between ? and ?",(tk,t,t+3300))) if json.loads(_)['spell']==49998]
            line.append(f"PURGATORY {(t-s)/1000:.1f}s {u.get(src,(0,'?'))[1]} -{hr} abs {ab} Death Strike {[round((x-t)/1000,1) for x in a]} {'DIES' if d else 'lives'}")
        print(' | '.join(line)+f" | seen to {(last-s)/1000:.0f}s")
    print(T); 
