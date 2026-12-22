"""Deaths of each party before The Hoardmonger's first hit, and seconds from its first hit taken to the boss.  usage: deaths.py STORE:RUN:LETTER ..."""
import sqlite3, json, sys, collections as C
for a in sys.argv[1:]:
    f, run, w = a.rsplit(':', 2); db = sqlite3.connect('file:%s?mode=ro' % f, uri=True); run = int(run); print('##', a.split('/')[-1])
    for s in 'abcdef':
        bots = {g: n for g, n in db.execute("select guid, name from bot where name like ?", ('%' + w + s,)) if n[:3] in ('Via', 'Kuk', 'Tuf', 'Tre', 'Sae')}
        q = ','.join(map(str, bots)); t0 = db.execute(f"select min(t) from event where run_id=? and guid in ({q}) and feature='damage' and type='taken' and payload not like '%fall%'", (run,)).fetchone()[0]
        end = db.execute(f"select min(t) from event where run_id=? and guid in ({q}) and feature='damage' and type='taken' and json_extract(payload,'$.source_entry')=241812", (run,)).fetchone()[0]
        d = [(round((t - t0) / 1000), bots[g][:3], (json.loads(p).get('killer') or json.loads(p).get('source') or '?'), str(json.loads(p).get('spell'))) for t, g, p in db.execute(f"select t, guid, payload from event where run_id=? and guid in ({q}) and type='died' and t<? order by t", (run, end or 9e15))]
        print(' ', s, 'boss at', round((end - t0) / 1000) if end else None, 's, deaths', len(d), d)
