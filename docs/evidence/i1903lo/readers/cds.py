import sqlite3,json,collections as C,pickle
c=sqlite3.connect('file:kd.sqlite?mode=ro',uri=True)
# locate the seven fights by engage with 244889 of Arms
NA=json.load(open('../../i1903kd/bot-names-by-run.json')); print(list(NA)[:5], str(NA)[:200])
rows=c.execute("select run_id,guid,t,payload from event where type='engage' and payload like '%244889%' and run_id in(12,13,15)").fetchall()
arms={(r,g) for r,g in c.execute("select distinct run_id,guid from event where run_id in(12,13,15) and type='cast_verified' and payload like '%\"spell\":281000,%'")}
S={107574:'Avatar',167105:'CS',446035:'BS',260708:'SS',100:'Charge'}
for r,g,t,p in sorted(rows):
    if (r,g) not in arms: continue
    d=json.loads(p)
    ev=[]
    for u,ty,q in c.execute("select t,type,payload from event where run_id=? and guid=? and t between ? and ? and type in('cast_verified','cast_unverified','used','fight_end','engage')",(r,g,t-150000,t+45000)):
        x=json.loads(q)
        if ty.startswith('cast'):
            if x['spell'] in(107574,167105,446035): ev.append((round((u-(x.get('read_ms') or 0)-t)/1000,1),S[x['spell']]))
        elif ty=='used' and x.get('category')=='damage_potion': ev.append((round((u-t)/1000,1),'POT'))
        elif ty=='fight_end' : ev.append((round((u-t)/1000,1),f"|end {x['entry']}"))
    ex=[round((u-t)/1000,1) for u,q in c.execute("select t,payload from event where run_id=? and guid=? and t between ? and ? and type='cast_verified' and payload like '%\"spell\":281000,%'",(r,g,t-90000,t+20000))]
    print(r,g,'dist',round(d['distance']),ev,'EX',ex)
