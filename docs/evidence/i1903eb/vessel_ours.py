"""Distinct members our Soulcoiler Ritual Vessel shielded per use, and its uses at The Hoardmonger. usage: vessel_ours.py DB..."""
import sqlite3,json,sys,collections
for db in sys.argv[1:]:
    c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); nm=dict(c.execute('select guid,name from bot')); d=collections.Counter(); at=0; n=0; pc=collections.Counter()
    for run,g,t in c.execute("select run_id,guid,t from event where subsystem='Items' and feature='trinket' and type='used' and json_extract(payload,'$.spell')=1291894").fetchall():
        n+=1; party=[k for k,v in nm.items() if v[-2:]==nm[g][-2:]]
        at+=bool(c.execute("select 1 from encounter x join encounter_player p on p.encounter=x.id and p.guid=? where x.run_id=? and x.encounter_id=3207 and ? between x.opened_ms and x.ended_ms",(g,run,t)).fetchone())
        got=set()
        for v,x in c.execute(f"select guid,payload from event where run_id=? and guid in({','.join(map(str,party))}) and type='taken' and t between ? and ? and payload like '%1307578:%'",(run,t,t+23000)):
            got.add(v); x=json.loads(x); a=dict(y.split(':') for y in x['absorbs'].split(',') if y); 
            pre=x['damage']+x['absorbed']; pc[round(int(a['1307578'])/pre,1) if pre else None]+=1
        d[len(got)]+=1
    print(db.split('/')[-1],'uses',n,'in a Hoardmonger pull',at,'members whose barrier absorbed something, per use',dict(sorted(d.items())),'| barrier share of a hit',pc.most_common(4))
