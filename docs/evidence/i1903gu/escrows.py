import sqlite3,sys,json,bisect,math,collections as C
f=sys.argv[1]; c=sqlite3.connect('file:%s?mode=ro'%f,uri=True); run=int(sys.argv[2]) if len(sys.argv)>2 else c.execute("select max(run_id) from event").fetchone()[0]
E=[(t,g,k,x,y,json.loads(p) if p else {}) for t,g,k,x,y,p in c.execute("select t,guid,subsystem||'/'||feature||'/'||type,x,y,payload from event where run_id=? order by t",(run,))]
t0=next(t for t,g,k,x,y,p in E if k=='Group/pull/stand_pack'); tank=[g for t,g,k,x,y,p in E if k=='Group/pull/stand_pack'][0]
tp=[(t,x,y) for t,g,k,x,y,p in E if g==tank and x]; tt=[a[0] for a in tp]
def tk(t): return tp[max(0,bisect.bisect(tt,t)-1)]
low=C.defaultdict(list)
for t,g,k,x,y,p in E:
    s=(t-t0)/1000
    if s<0: continue
    if k=='Group/controller/order' and p.get('target_entry')==241814 and '"escort"' in json.dumps(p): print('%.1f ORDER %s %s target %s %s'%(s,p['bot'],p['state'],p['target_guid'],p['reason']))
    if k=='Combat/timeline/enemy_cast_begin' and p['caster_entry']==241814:
        a=tk(t); print('%.1f cast by %s, tank %.0f yd, nearest %s %.0f'%(s,p['caster_guid'],math.hypot(a[1]-p['caster_x'],a[2]-p['caster_y']),p['nearest'],p['nearest_yd']))
    if k=='Combat/rotation/interrupt_outcome' and p['victim_entry']==241814: print('%.1f   %s of %s by %s'%(s,p['result'],p['victim_guid'],g))
    if k.startswith('death/') or '/death/' in k: print('%.1f DEATH %s %s %s'%(s,k,g,json.dumps(p)[:160]))
    if k=='Group/pull/stand' and p['result'] in('stack_between','stack_caster','stack_immobile','stack_blocked'): print('%.1f stand %s %s %.0f yd'%(s,p['result'],p.get('entry'),p.get('creature_yd') or 0))
