"""Each key of the wave: how far it is, every Spirit's fight, patrols outside the pull that joined, deaths with what stood ready, holds for patrols, refused ways. wave.py DB"""
import sqlite3,sys,json,collections as C
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
rn=int(sys.argv[2]) if len(sys.argv)>2 else d.execute('select max(run_id) from keystone_run').fetchone()[0]
print('build',d.execute('select build from run where run_id=?',(rn,)).fetchone())
SP={250:'BloodDK',65:'HolyPal',71:'Arms',262:'Ele',261:'Sub',104:'Guardian',257:'HPriest',62:'Arcane',268:'Brew',266:'Demo',264:'RSham',269:'WW',263:'Enh'}
now=d.execute('select max(t) from member_sample where run_id=?',(rn,)).fetchone()[0]
for k,i,st,lv,rt in d.execute('select id,instance_id,started_ms,level,route from keystone_run where run_id=? order by route,id',(rn,)).fetchall():
    mem={g:(n,SP.get(s,s)) for g,n,s in d.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))}
    s=lambda t:round((t-st)/1000,1)
    ev=d.execute("select t,guid,feature,type,payload from event_row where run_id=? and instance_id=? and ((feature='death' and type='died') or (feature='pull' and type in ('patrol_pass','hold_aside','stand_reason','approach')))",(rn,i)).fetchall()
    sp=[f"..{g[-2:]} {s(b)}-{s(e) if e else '?'}" for g,b,e in d.execute("select u.guid,c.begin_ms,c.end_ms from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.name='Spirit of Hunger' order by c.begin_ms",(rn,i))]
    bo=d.execute("select min(c.begin_ms),max(c.end_ms) from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.name='The Hoardmonger'",(rn,i)).fetchone()
    print(f"\n{rt} +{lv} {sorted(n for n,_ in mem.values())[0][-3:]} inst {i} key {k}: at {s(now)} s; Spirits {sp}; boss {[s(x) if x else None for x in bo]}")
    for t,g,f,ty,pl in sorted(ev):
        q=json.loads(pl)
        if f=='death' and g in mem:
            r=q.get('ready') or {}
            print('   DEATH',s(t),mem[g][1],'by',q.get('killer_name'),'own',[x[0] for x in (r.get('own') or []) if not x[1]],'ext',[x[1] for x in (r.get('externals') or []) if not x[2]])
        elif ty=='patrol_pass' and q.get('result')=='goes' and (q.get('waited_ms') or 0)>3000: print('   waited',s(t),q.get('walk'),round(q['waited_ms']/1000),'s for',q.get('patrols'))
        elif ty=='hold_aside': print('   aside',s(t),q.get('spawn_id'),q.get('yd') and round(q['yd'],1))
        elif ty=='approach' and 'met by patrol' in (q.get('tried') or ''): print('   refused way',s(t),q['head'],q['result'],q['tried'][-70:])
        elif ty=='stand_reason' and q.get('was_ms',0)>10000 and q.get('was') in('none','patrol','healers'): print('   stood',s(t),q['was'],round(q['was_ms']/1000,1),'s')
