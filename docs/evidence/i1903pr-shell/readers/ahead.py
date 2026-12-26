# ahead.py <archive> <run>: every hit of a carried circle beside the first moment its landing was in the timeline for that member (event `carried_ahead`)
import sqlite3,json,sys,collections as C
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); R=int(sys.argv[2]); L=C.defaultdict(list); bad=[]
sp=[s for s,in d.execute("select distinct json_extract(payload,'$.spell') from event_row where run_id=? and type='carried_ahead'",(R,))]; print('circles',sp)
for g,s in d.execute('select distinct guid,spec from keystone_member where keystone_run in(select id from keystone_run where run_id=?)',(R,)).fetchall():
    E=[(t,json.loads(p)) for t,p in d.execute("select t,payload from event_row where run_id=? and guid=? and type='carried_ahead' order by t",(R,g))]
    for t,spell,hr,killed in d.execute(f"select t,spell,100.0*(health_removed+coalesce(absorbed,0))/max_hp,killed from damage_taken where run_id=? and guid=? and spell in({','.join(map(str,sp)) or 0}) order by t",(R,g)):
        w=[a for a,j in E if j['spell']==spell and a<=t and abs(a+j['lands_in_ms']-t)<900]; l=(t-min(w))/1000 if w else 0; L[spell].append(l)
        if l<1: bad.append((t,g,s,spell,round(hr),killed,round(l,2)))
for x,l in sorted(L.items()): l.sort(); print('spell',x,'hits',len(l),'known at least 1 s ahead',sum(v>=1 for v in l),'lead median',l[len(l)//2],'least',l[0])
for b in [b for b in bad if b[3]!=1239871][:30]: print('  less than 1 s: t, guid, specialization, spell, percent of health, killed, lead',b)
