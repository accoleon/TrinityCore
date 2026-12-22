"""One party's clock from the telemetry: clock_party.py DB RUN [--detail] [--party SFX]
Every second is from the keystone's `running` row. A route pull's row: first `engaged` of a spawn of it to its last kill is not
used; the `route_pull` / `chain` / `pull` rows are printed as they are with --detail."""
import sqlite3,sys,json,collections
a=[x for x in sys.argv[1:] if not x.startswith('--')]; DB,R=a[0],int(a[1]); only=a[2] if len(a)>2 else None
c=sqlite3.connect(f"file:{DB}?mode=ro",uri=True,timeout=30)
names=dict(c.execute("select guid,name from bot"))
keys={}
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and subsystem='Group' and feature='run' and type='keystone' and json_extract(payload,'$.result')='running'",(R,)):
    d=json.loads(p); keys.setdefault(d['group'],(t,d['level'],names[g][-2:],d.get('instance_id')))
end=c.execute("select max(t) from event where run_id=?",(R,)).fetchone()[0]
BOSS={241812:'Hoardmonger',244100:'Sentinel',241816:'x',250478:'WinterSquall'}
enc=list(c.execute("select id,instance_id,encounter_id,name,start_t,end_t,result from encounter where run_id=?",(R,))) if 0 else None
cols=[r[1] for r in c.execute("pragma table_info(encounter)")]
if '--cols' in sys.argv: print(cols); print(c.execute("select * from encounter where run_id=? limit 3",(R,)).fetchall()); sys.exit()
for grp,(t0,lv,sfx,inst) in sorted(keys.items(),key=lambda x:(x[1][1],x[1][2])):
    if only and sfx!=only: continue
    mem=[g for g,n in names.items() if n.endswith(sfx)]; q=','.join(map(str,mem)); ev=[]
    f=lambda t:(t-t0)/1000
    for t,g,k,p in c.execute(f"select t,guid,feature||'.'||type,payload from event where run_id=? and guid in ({q}) and t>=? and subsystem in ('Group','Combat') and "
        "((feature='death' and type='died') or (feature='wipe' and type='wipe') or (feature='run' and type in('keystone','keystone_penalty','keystone_forces','keystone_complete','end')) or (feature='pull' and type in('route_pull','chain','carry','leftover','engaged')) or (feature='recovery' and type in('resume','start')))",(R,t0)):
        ev.append((f(t),names[g],k,json.loads(p)))
    ev.sort(key=lambda x:x[0])
    D=[e for e in ev if e[2]=='death.died']; W=[e for e in ev if e[2]=='wipe.wipe' and e[3]['result']=='detected']
    F=[e for e in ev if e[2]=='run.keystone_forces']
    RP=[e for e in ev if e[2]=='pull.route_pull']
    en=[]
    for r in c.execute("select * from encounter where run_id=? and instance_id=? and start_t>=? order by start_t" if 0 else "select * from encounter where run_id=? and instance_id=? and opened_ms>=? order by 1",(R,inst,t0)): en.append(dict(zip(cols,r)))
    print(f"== {sfx} +{lv} now {f(end):.0f}s deaths {len(D)} wipes {[round(w[0]) for w in W]} forces {F[-1][3]['forces'] if F else 0}")
    for e in en: 
        s=e['opened_ms']; z=e['ended_ms']
        print('   enc',e.get('encounter_id'),e.get('name'),round(f(s)) if s else None,round(f(z)) if z else None,e.get('result') or e.get('outcome'),{k:v for k,v in e.items() if 'pct' in k or 'kill' in k})
    print('   deaths',' '.join(f"{e[0]:.0f}:{e[1][:4]}<{e[3].get('killer_name','?')}" for e in D))
    if '--detail' in sys.argv:
        for e in ev:
            if e[2] in('pull.route_pull','pull.chain','pull.carry','pull.leftover','wipe.wipe','recovery.resume','recovery.start'):
                print(f"     {e[0]:7.1f} {e[2]}",{k:v for k,v in e[3].items() if k not in('group','instance_id','x','y','z')})
