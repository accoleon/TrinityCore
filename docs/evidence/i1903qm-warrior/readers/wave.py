from lib import *
# usage: wave.py <key> <archive>: per key its time and every death; the Warrior's damage; the changed rules' events
p,path=sys.argv[1],sys.argv[2]
DEF={118038:'Die by the Sword',386208:'Defensive Stance',23920:'Spell Reflection',97462:'Rallying Cry',202168:'Impending Victory',5277:'Evasion',31224:'Cloak of Shadows',1966:'Feint',108271:'Astral Shift',198103:'Earth Elemental',642:'Divine Shield',498:'Divine Protection',403876:'Divine Protection',48792:'Icebound Fortitude',55233:'Vampiric Blood',48707:'Anti-Magic Shell',185311:'Crimson Vial'}
dm=[]
for d,rn,i,st,en,m in keys(p,path=path):
    k=d.execute('select result,elapsed_ms,deaths,forces,forces_need,ended_ms from keystone_run where run_id=? and instance_id=?',(rn,i)).fetchone()
    N={g:(n,s) for g,s,_,n in m}; w=next(g for g,s,_,_ in m if s==71)
    dam=d.execute('select sum(amount) from damage_done where run_id=? and guid=? and t between ? and ?',(rn,w,st,en)).fetchone()[0] or 0
    dm.append(dam)
    print(f'## {p} inst {i}: {k[0]} {(k[1] or 0)/1000:.0f} s, forces {k[3]}/{k[4]}, Warrior damage {dam/1e9:.2f} bn')
    last=0
    for t,g,pl in d.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and type='died' and t between ? and ? order by t",(rn,i,st,en)):
        if g not in N: continue
        j=json.loads(pl); h=d.execute('select spell,health_removed,max_hp,t from damage_taken where run_id=? and guid=? and t between ? and ? order by t desc limit 5',(rn,g,t-3000,t+50)).fetchall()
        used={}
        for s,tt in d.execute("select json_extract(payload,'$.spell'),t from event_row where run_id=? and guid=? and type in ('cast_verified','defensive','cooldown') and t between ? and ?",(rn,g,t-200000,t)): 
            if s in DEF: used[DEF[s]]=round((t-tt)/1000)
        first='FIRST' if t-last>30000 else 'later'; last=t
        print(f'   {(t-st)/1000:7.1f} {first} spec {N[g][1]} {N[g][0]} max {j.get("bot_max_hp",0)/1000:.0f}k by {j.get("killer_name")} | hits '+', '.join(f'{(tt-t)/1000:.1f}s {s} -{(x or 0)/1000:.0f}k' for s,x,_,tt in reversed(h))+f' | last used s ago {used}')
    ev=C.Counter()
    for r, in d.execute("select json_extract(payload,'$.what') from event_row where run_id=? and instance_id=? and type='posture' and payload like '%swim_back%'",(rn,i)): ev[r]+=1
    print('  ',dict(ev))
print('Warrior damage median',S.median(dm)/1e9,'mean',S.mean(dm)/1e9)
