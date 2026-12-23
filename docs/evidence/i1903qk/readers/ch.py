from pulls import *
KEY={'qf':lambda i:20 if i<=4 else 24,'po':lambda i:20 if i<=4 else 24,'no':lambda i:20 if i<=4 else 24}
import itertools
for s,r in SETS:
    db=opendb(s)
    encs=db.execute("select id,instance_id,name,opened_ms,ended_ms,result from encounter where run_id=? and map=2825",(r,)).fetchall()
    ks=1798011705530 if s=='qf' else db.execute("select min(t) from event where run_id=? and map=2825",(r,)).fetchone()[0]
    J=[(t,g,json.loads(p)) for t,g,p in db.execute("select t,guid,payload from event where run_id=? and subsystem='Group' and feature='pull' and type='leftover' and payload like '%boss_joined%'",(r,))]
    for t,g,d in J:
        c=[e for e in encs if abs(e[3]-t)<5000 and e[2]==d['name'] and db.execute("select 1 from encounter_player where encounter=? and guid=?",(e[0],g)).fetchone()]
        if not c or d['name']=='Nalorakk': 
            if d['name']!='Nalorakk': print('??',s,t,d['name'])
            continue
        e=c[0]; mem={x[0]:(x[1],x[2]) for x in db.execute("select guid,name,role from encounter_player where encounter=?",(e[0],))}
        fits=None; ov=None
        for t2,p in db.execute("select t,payload from event where run_id=? and guid=? and subsystem='Group' and feature='pull' and type in('carry','leftover') and t between ? and ? order by t",(r,g,t-400000,t)):
            q=json.loads(p)
            if q['result'] in('fits','refused','too_heavy') and 'chance' in q and q.get('boss')==d['entry']: fits=(q['result'],round((t2-t)/1000),round(q['chance'],2),round(q['added_chance'],2),q.get('proj_kill_s'))
            if q['result']=='overlap' and q.get('boss'): ov=q
        # pack: damage done with target killed, targets of the pack: creatures engaged earlier; last death of non boss creature hit in the 6 s after pull
        hit={}; 
        for t2,p in db.execute("select t,payload from event where run_id=? and subsystem='Combat' and feature='damage' and type='done' and guid in (%s) and t between ? and ?"%','.join(map(str,mem)),(r,t-8000,e[4])):
            q=json.loads(p); k=q.get('target_guid'); en=q.get('target_entry') or q.get('entry')
            if t2<t+4000: hit.setdefault(k,[q.get('target') or q.get('target_name'),en,None])
            if q.get('killed') and k in hit: hit[k][2]=(t2-t)/1000
        pack=[v for v in hit.values() if v[1]!=d['entry']]
        dead=sorted([v[2] for v in pack if v[2] is not None])
        D=[]
        for t2,g2,ty,p in db.execute("select t,guid,type,payload from event where run_id=? and feature='death' and guid in (%s) and t between ? and ? order by t"%','.join(map(str,mem)),(r,t-2000,e[4]+3000)):
            if ty in('died','death','killed'): D.append(f"{mem[g2][0][:6]}@{(t2-t)/1000:.0f}")
        print(f"{s} i{e[1]} {(t-ks)/1000:.0f}s {d['name'][:12]} {e[5]} {(e[4]-e[3])/1000:.0f}s | asked {fits} proj_kill {ov and ov['proj_kill_s']} | n={d['creatures']} hp={d['health_pct']:.0f}% | packdead {[round(x) for x in dead]} of {len(pack)} | deaths {D}")
    print(db.execute("select subsystem,feature,type,count(*) from event where feature='death' group by 1,2,3").fetchall())
