"""Every death to second 620: member, killer, distance to the healer, the last 6 s and what stood ready. deaths.py DB"""
from sh import *; import json, math
db=sys.argv[1]; d=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
for r in ROUTES:
    for s in load_ours(db,r):
        h=[g for g,m in s.mem.items() if m[0] in (65,257,256,264,270,105,1468)][0]
        for t,g,pl in d.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='death' and type='died' and t between ? and ? order by t",(s.run,s.inst,s.st,s.st+W*1000)):
            p=json.loads(pl); pos=lambda q:d.execute('select x/100.,y/100.,hp from member_sample where guid=? and t<=? order by t desc limit 1',(q,t)).fetchone()
            a,b_=pos(g),pos(h); k=d.execute('select u.name,x.spell,sum(x.health_removed) v from damage_taken x left join unit u on u.id=x.source where x.guid=? and x.t between ? and ? group by 1,2 order by v desc limit 3',(g,t-6000,t)).fetchall()
            q={i:j for i,j in p.items() if any(w in i for w in('ready','defens','extern')) and j not in ('',[],None)}
            print(f'{r} {s.name} {(t-s.st)/1000:.0f} s {s.mem[g][1]} ({mc.SPEC_NAMES.get(s.mem[g][0])}) killer {p.get("killer_name")}; healer {round(math.dist(a[:2],b_[:2])) if a and b_ else None} yd'+(' (dead)' if b_ and not b_[2] and g!=h else '')+'; last 6 s:',', '.join(f'{n} {SPELLS.name(x) if x else "melee"} {v/1e3:.0f}k' for n,x,v in k),'| ready:',str(q)[:420])
