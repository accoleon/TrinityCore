import sqlite3,json,sys,statistics as st
db=sqlite3.connect('file:'+sys.argv[1]+'?mode=ro',uri=True)
since=int(sys.argv[3]) if len(sys.argv)>3 else 0
for sp in [int(x) for x in sys.argv[2].split(',')]:
    rows=db.execute("select t,type,payload from event where t>? and type in ('enemy_timer','spellhit') order by t",(since,)).fetchall()
    hits=[t for t,ty,p in rows if ty=='spellhit' and (lambda d:d.get('spell')==sp and d.get('caster_entry') and d.get('kind')=='dmg')(json.loads(p))]
    out=[]
    for t,ty,p in rows:
        d=json.loads(p)
        if ty!='enemy_timer' or d.get('spell')!=sp or d.get('source')!='boss_event': continue
        land=t+d['land_ms']
        near=min(hits,key=lambda h:abs(h-land)) if hits else None
        if near is None or abs(near-land)>3000: out.append((t,d['land_ms'],None,d['cast_ms'])); continue
        out.append((t,d['land_ms'],land-near,d['cast_ms']))
    ok=[o[2] for o in out if o[2] is not None]
    print('spell',sp,'predictions',len(out),'matched to a hit within 3 s',len(ok),'hits logged',len(hits))
    for o in out: print('   pred t=%d lead_to_start %d ms lead_to_hit %d ms  err %s'%(o[0],o[3],o[1],'-' if o[2] is None else '%+d ms'%o[2]))
    if ok: print('   error ms: min %d  max %d  median %d  within +-500: %d/%d'%(min(ok),max(ok),st.median(ok),sum(abs(x)<=500 for x in ok),len(ok)))
