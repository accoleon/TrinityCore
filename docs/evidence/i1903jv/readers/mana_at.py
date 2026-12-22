"""mana_at.py ARCHIVE.sqlite LETTER...: the healer's mana (thousands) at its last cast before 90, 120, 180 and 195 s of each first +24-named pull; '-' when it died before"""
import json,sqlite3,statistics as st,sys
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True)
for L in sys.argv[2:]:
    R=[]; seen=set()
    for i,run,a,b in c.execute("select id,run_id,opened_ms,ended_ms from encounter where name='The Hoardmonger' and ended_ms is not null order by opened_ms").fetchall():
        nm={g:x for g,x in c.execute('select guid,name from encounter_player where encounter=?',(i,))}; s=next(iter(nm.values()))[-2:]
        if s[0]!=L or s in seen or s[1]>'l': continue
        seen.add(s); K=next(g for g,n in nm.items() if n.startswith('Kuko'))
        dead=[t for t,p in c.execute("select t,payload from event indexed by event_guid_t where run_id=? and guid=? and t between ? and ? and feature='damage' and type='taken'",(run,K,a,b)) if json.loads(p).get('killed')]
        C=[(t,json.loads(p).get('power_before',0)) for t,p in c.execute("select t,payload from event indexed by event_guid_t where run_id=? and guid=? and t between ? and ? and feature='rotation' and type in ('cast_verified','cast_unverified') order by t",(run,K,a,b))]
        r=[]
        for at in(90,120,180,195):
            v=[m for t,m in C if t<=a+at*1000 and m>1000]; r.append(round(v[-1]/1000) if v and not(dead and dead[0]<a+at*1000) else None)
        R.append(r); print(s,r)
    print(L,'median',[st.median([r[k] for r in R if r[k] is not None]) for k in range(4)],'range',[(min(x),max(x)) for x in ([r[k] for r in R if r[k] is not None] for k in range(4))])
