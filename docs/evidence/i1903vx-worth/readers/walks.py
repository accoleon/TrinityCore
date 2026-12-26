#!/usr/bin/env python3
"""walks.py FILE.sqlite...: each walk over the edge for a heal: second, walker, toward whom, that member's health at the start, how long, how it ended, its lowest health and whether it died in the 8 s after."""
import sqlite3,sys,json
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); O={}; kept=0; n=0
    for t,g,p in c.execute("select t,guid,payload from event_row where payload like '%\"what\":\"crossing%' order by t").fetchall():
        d=json.loads(p); q=c.execute('select r.instance_id,r.started_ms,m.name,m.role,r.id from keystone_member m join keystone_run r on r.id=m.keystone_run where m.guid=?',(g,)).fetchone()
        if d['what']=='crossing': O[g]=(t,d); continue
        if g not in O: continue
        s,o=O.pop(g)
        if not o.get('heals'): continue
        other=c.execute('select guid from keystone_member where keystone_run=? and name=?',(q[4],o['toward'])).fetchone()[0]; low=other if q[3]=='healer' else g
        h=[100*a/b for a,b in c.execute('select hp,max_hp from member_sample where guid=? and t between ? and ? and max_hp>0 order by t',(low,s-500,s+8000))]
        dead=c.execute('select count(*) from damage_taken where killed=1 and guid=? and t between ? and ?',(low,s,s+8000)).fetchone()[0]; n+=1; kept+=not dead
        print(f"{q[0]:3} {(s-q[1])/1000:7.1f} {q[2]:11} ({q[3]}) toward {o['toward']:11} {o.get('yd',0):5.1f} yd | low member {h[0]:.0f} %, lowest in 8 s {min(h):.0f}, after 8 s {h[-1]:.0f} | {d.get('ms',0)} ms, {d.get('why')} | {'DIED' if dead else 'lives'}")
    print(f.split('/')[-1],'walks for a heal',n,'the member lives 8 s on in',kept)
