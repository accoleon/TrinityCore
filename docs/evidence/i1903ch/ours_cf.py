import collections, json, sqlite3, sys
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2])
inv = {n: g for g, n in db.execute("SELECT guid, name FROM bot")}
src = collections.Counter(); cnt = collections.Counter()
for suf in sys.argv[3:]:
    name = ('Viadok' + suf)[:12]; tank = inv.get(name)
    st = db.execute("SELECT t FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand' ORDER BY t LIMIT 1", (run, tank)).fetchone()
    if not st: continue
    rows = []
    for g, t, p in db.execute("SELECT guid, t, payload FROM event WHERE run_id=? AND feature='heal' AND type='done' AND t BETWEEN ? AND ? AND payload LIKE ?", (run, st[0], st[0] + 30000, f'%"target":"{name}"%')):
        d = json.loads(p); rows.append((t, g, d))
    for i, (t, g, d) in enumerate(rows):
        if d['spell'] != 216521:
            cnt[(g == tank, d['spell'], d.get('periodic'))] += 1; continue
        raw = d['amount']
        c = [x for x in rows[max(0, i-8):i+8] if x[2]['spell'] != 216521 and abs(x[0]-t) <= 5]
        b = min(c, key=lambda x: abs(x[2]['amount']*0.7 - raw), default=None)
        src[(b[1] == tank, b[2]['spell'], b[2].get('periodic')) if b else 'none'] += 1
print("CF by source (self?, spell, periodic): n / heals of kind")
for k, n in src.most_common(20): print(" ", k, n, "/", cnt.get(k, 0))
print("top heal kinds:", cnt.most_common(20))
