#!/usr/bin/env python3
"""The healer's last 4 s before a death within 32 s of the first stand: its health then, the tank's death time and the four largest (source, spell, k health removed). Usage: ours_deaths.py DB RUN SUFFIX..."""
import sqlite3,json,collections,sys
db=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2]); inv={n:g for g,n in db.execute("select guid,name from bot")}
for suf in sys.argv[3:]:
    hn="Kukokarn"[:12-len(suf)]+suf; h=inv[hn]; tank=inv["Viadok"[:12-len(suf)]+suf]
    st=db.execute("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand'",(run,tank)).fetchone()[0]
    if not st: continue
    td=db.execute("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='death' AND type='died' AND t>=?",(run,h,st)).fetchone()[0]
    tkd=db.execute("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='death' AND type='died' AND t>=?",(run,tank,st)).fetchone()[0]
    if not td or td>st+32000: continue
    rows=db.execute("SELECT t,payload FROM event WHERE run_id=? AND guid=? AND feature='damage' AND type='taken' AND t>=? AND t<=? ORDER BY t",(run,h,td-4000,td)).fetchall()
    c=collections.Counter()
    for t,p in rows:
        d=json.loads(p); c[(d.get('source'),d['spell'])]+=d.get('health_removed',0)
    first=json.loads(rows[0][1]) if rows else {}
    print(suf, f"healer +{(td-st)/1000:.1f}s tank {'+%.1f'%((tkd-st)/1000) if tkd else 'alive'}", f"hp 4s before {100*first.get('hp',0)/max(1,first.get('max_hp',1)):.0f}%", [(k[0],k[1],v//1000) for k,v in c.most_common(4)])
