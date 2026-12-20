"""Casts per minute on the boss: the reference player (ref-casts.json, 236 s window; Pistol Shot counted per volley of
Fan the Hammer shots within 500 ms, as Warcraft Logs logs each bullet as a cast) against our bot's rotation
cast_verified events in the encounter window (telemetry).
usage: census.py REF_CASTS_JSON TELEMETRY_SQLITE ENCOUNTER_ID"""
import json, collections, sys, sqlite3
sys.path.insert(0, '/home/accoleon/wowmidnight/dev-tools/wowdb2')
import wowdb2
T = wowdb2.open_table("SpellName", directory="/home/accoleon/wowmidnight/data/dbc/enUS")
def nm(s):
    r = T.by_id.get(s); return r['Name'] if r else '?'
ref_path, db_path, enc = sys.argv[1], sys.argv[2], int(sys.argv[3])
SPEC = {268: 1, 103: 2, 264: 3, 71: 4, 260: 5}
ref = json.load(open(ref_path))
db = sqlite3.connect(db_path)
run, t0, t1 = db.execute("select run_id, opened_ms, ended_ms from encounter where id=?", (enc,)).fetchone()
dur = (t1 - t0) / 60000
for guid, name, spec in db.execute("select guid, name, spec from encounter_player where encounter=? order by spec", (enc,)).fetchall():
    src = SPEC.get(spec)
    casts = sorted(e['timestamp'] for e in ref if e['sourceID'] == src and e['type'] == 'cast' and e['abilityGameID'] != 185763)
    c = collections.Counter(e['abilityGameID'] for e in ref if e['sourceID'] == src and e['type'] == 'cast' and e['abilityGameID'] != 185763)
    ps = sorted(e['timestamp'] for e in ref if e['sourceID'] == src and e['type'] == 'cast' and e['abilityGameID'] == 185763)
    c[185763] = sum(1 for i, t in enumerate(ps) if i == 0 or t - ps[i - 1] >= 500)
    o = collections.Counter()
    for (p,) in db.execute("select payload from event where run_id=? and guid=? and feature='rotation' and type='cast_verified' and t between ? and ?", (run, guid, t0, t1)):
        o[json.loads(p)['spell']] += 1
    print(f"\n{name} spec {spec} ({(t1 - t0) / 1000:.1f} s)")
    for s in sorted(set(c) | set(o), key=lambda s: -(c[s] / 3.94 + o[s] / dur))[:14]:
        print(f"  {s:>8} {nm(s)[:24]:24} ref {c[s] / 3.94:5.1f}  ours {o[s] / dur:5.1f}")
