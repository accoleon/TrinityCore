import sqlite3,json,sys,collections as C
db=sys.argv[1]; W=float(sys.argv[2]); only=[int(x) for x in sys.argv[3:]]
d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]
un=dict(d.execute('select id,name from unit'))
cols=[c[1] for c in d.execute('pragma table_info(heal_done)')]
for ki,inst,st in d.execute("select id,instance_id,started_ms from keystone_run where run_id=? and route='log-24460440' order by 2",(run,)).fetchall():
    M={s:g for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(ki,))}; g=M[268]; h=M[65]
    dead=d.execute('select min(t) from damage_taken where run_id=? and guid=? and killed=1 and t>?',(run,g,st)).fetchone()[0]
    if not dead or (only and inst not in only): continue
    L=[]
    for t,sp,rem,stg,src,hp,mx in d.execute('select t,spell,health_removed,staggered,source,hp,max_hp from damage_taken where run_id=? and guid=? and t between ? and ?',(run,g,dead-W*1000,dead+50)):
        L.append((t,f"{'STAG' if sp==124255 else 'melee '+un.get(src,'?')[:12] if not sp else sp} -{(rem or 0)/1000:.0f} (stg {(stg or 0)/1000:.0f}) hp {100*(hp or 0)/(mx or 1):.0f}"))
    tid=d.execute('select id from unit where low=?',(g,)).fetchone()
    for t,sp,e,src in d.execute('select t,spell,effective,guid from heal_done where run_id=? and target in(?,?) and t between ? and ?',(run,g,tid[0] if tid else -1,dead-W*1000,dead)):
        if (e or 0)>20000: L.append((t,f'    heal {sp} +{e/1000:.0f} by {"pal" if src==h else "tank" if src==g else src}'))
    for x,n in((g,'TANK'),(h,'PAL')):
        for t,f,ty,p in d.execute("select t,feature,type,payload from event_row where run_id=? and guid=? and t between ? and ?",(run,x,dead-W*1000,dead)):
            j=json.loads(p)
            if ty in('cast_verified','cast_unverified','blow_heal','external_cast','external_wait','guard_spent','defensive') or f=='tank_relief' or 'relief' in ty or ty=='cast' and j.get('what') in('not_cast',):
                L.append((t,f'        {n} {f}.{ty} '+' '.join(f'{k}={v}' for k,v in j.items() if k in('spell','what','gate','target','why','hp_pct','reason','ahead_pct','loss_pct','attackers','cast_ms','short','heals','land_in_ms','answer','action'))))
            elif ty=='order' and j.get('kind') in('guard','external','defensive','blow') and not(j.get('kind')=='blow' and j.get('state') in('accepted','expired')): L.append((t,f"        {n} order {j['kind']} {j.get('spell')} {j.get('target','')} {j['state']} {j.get('reason')} {j.get('held','')}"))
    print('KEY',inst,'dead',(dead-st)/1000)
    for t,x in sorted(L,key=lambda z:z[0]): print(f'  {(t-dead)/1000:6.2f} {x}')
