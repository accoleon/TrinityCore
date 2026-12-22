"""unplanned.py DB RUN: per gather the creatures that engaged and were in neither its pack nor its counted joiners, with the second after the choice, the victim and its last movement owner; then the deaths with what took the member's last 10 s."""
import sqlite3,json,sys,collections as C
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2]); n=dict(c.execute('select guid,name from bot')); g_={v:k for k,v in n.items()}
ev=C.defaultdict(list); key={}
for t,g,f,y,p in c.execute("select t,guid,feature,type,payload from event where run_id=? and ((feature='run' and type='keystone') or (feature='pull' and type in ('capacity','engaged')) or (feature='death' and type='died')) order by id",(run,)):
    d=json.loads(p); s=(n.get(g) or '??')[-2:]
    if y=='engaged': s=(d.get('victim') or n.get(g) or '??')[-2:]
    if y=='keystone' and d['result']=='running': key[s]=t
    ev[s].append((t,y,d,g))
for s in sorted(key):
    cur=None
    for t,y,d,g in ev[s]:
        if t<key[s]: continue
        x=(t-key[s])/1000
        if y=='capacity' and d['result']=='decide':
            cur=(t,{int(a.split(':')[0]) for a in d['patrols'].split(',') if a}); print(s,f'{x:.0f} s chain',d['chain'],'chosen',d['chosen'],d['route_pulls'])
        elif y=='capacity' and d['result']=='outcome': print(s,f'{x:.0f} s   outcome',d['outcome'])
        elif y=='engaged' and cur and not d['in_pack'] and d['entry']!=245567:
            v=g_.get(d['victim']); w=c.execute("select t,payload from event where guid=? and t between ? and ? and feature='owner' and type='claim' order by t desc limit 1",(v,t-3000,t+100)).fetchone()
            print(s,f'{x:.0f} s   ',d['spawn_id'],d['entry'],'counted' if d['spawn_id'] in cur[1] else 'UNPLANNED',f'+{(t-cur[0])/1000:.0f}',d['victim'],json.loads(w[1]).get('caller') if w else '-')
        elif y=='died':
            q=C.Counter()
            for p, in c.execute("select payload from event where guid=? and t between ? and ? and feature='damage' and type='taken'",(g,t-10000,t+50)):
                j=json.loads(p); q[(j['source_entry'],j['spell'])]+=100*(j['health_removed']+j.get('overkill',0))/j['max_hp']
            print(s,f'{x:.0f} s   DIED',n[g],[(k,round(v)) for k,v in q.most_common(3)])
    print(s,'log ends',f"{(c.execute('select max(t) from event where run_id=? and guid=?',(run,g_.get('Viadok'+s))).fetchone()[0]-key[s])/1000:.0f} s")
