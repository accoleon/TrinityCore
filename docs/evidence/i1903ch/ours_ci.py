import json, sqlite3, sys, collections
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2])
inv = {n: g for g, n in db.execute("SELECT guid, name FROM bot")}
N = {121253: 'KS', 100780: 'TP', 205523: 'BoK', 115181: 'BoF', 322729: 'SCK', 1241059: 'CI', 115399: 'BoB', 119582: 'PB', 132578: 'Niu', 115203: 'Fort', 322101: 'EH', 123986: 'ChiB'}
for suf in sys.argv[3:]:
    name = ('Viadok' + suf)[:12]; g = inv.get(name)
    st = db.execute("SELECT t FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand' ORDER BY t LIMIT 1", (run, g)).fetchone()
    if not st: continue
    t0 = st[0]
    td = db.execute("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='death' AND type='died' AND t>=?", (run, g, t0)).fetchone()[0]
    out = []
    for t, ty, p in db.execute("SELECT t, type, payload FROM event WHERE run_id=? AND guid=? AND feature='rotation' AND type IN ('cast_verified','cast_refused','cast_unverified') AND t BETWEEN ? AND ? ORDER BY t", (run, g, t0 - 40000, t0 + 40000)):
        d = json.loads(p); s = d.get('spell')
        if s in N and ty != 'cast_refused':
            out.append(f"{N[s]}{'' if ty=='cast_verified' else '?'}@{(t-t0)/1000:.1f}")
    print(suf, "dies", round((td-t0)/1000,1) if td else None, " ".join(out))
