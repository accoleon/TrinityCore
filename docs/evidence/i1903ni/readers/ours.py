"""ours.py EVENTS.sqlite OUT.pkl: every event of the party members inside each pull of The Hoardmonger (3 s before to 2 s after)."""
import sys, json, pickle, sqlite3
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); OUT = []
name = dict(db.execute('select guid,name from bot'))
for enc, inst, lo, hi, res in db.execute('select id,instance_id,opened_ms,ended_ms,result from encounter where encounter_id=3207 order by instance_id,opened_ms').fetchall():
    mem = {g: (n[-2:], r, s) for g, n, r, s in db.execute('select guid,name,role,spec from encounter_player where encounter=?', (enc,))}
    q = ','.join(map(str, mem)); ev = []
    for t, g, s, f, k, x, y, p in db.execute(f'select t,guid,subsystem,feature,type,x,y,payload from event where t between ? and ? and guid in ({q}) order by t,id', (lo - 3000, hi + 2000)):
        ev.append(((t - lo) / 1000, g, f, k, x, y, json.loads(p)))
    extra = [((t - lo) / 1000, None, f, k, None, None, json.loads(p)) for t, f, k, p in db.execute("select t,feature,type,payload from event where guid is null and t between ? and ?", (lo - 3000, hi + 2000))]
    party = next(iter(mem.values()))[0]
    OUT.append(dict(enc=enc, inst=inst, party=party, res=res, dur=(hi - lo) / 1000, t0=lo, mem=mem, names={g: name[g] for g in mem}, ev=ev, extra=extra)); print(enc, party, res, OUT[-1]['dur'], mem, len(ev), len(extra))
pickle.dump(OUT, open(sys.argv[2], 'wb'))
