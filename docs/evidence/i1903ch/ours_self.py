#!/usr/bin/env python3
"""Brewmaster at each party's first stand: self heals (count, effective, overheal, crit) and absorbs by spell, damage done
by spell, casts by spell, over WINDOW_S from the stand, cut at death. Usage: ours_self.py DB RUN WINDOW_S SUFFIX..."""
import collections, json, sqlite3, sys
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
run, win = int(sys.argv[2]), float(sys.argv[3])
inv = {n: g for g, n in db.execute("SELECT guid, name FROM bot")}
def member(base, suf):
    for cut in (len(base), 12 - len(suf)):
        g = inv.get((base[:cut] + suf)[:12])
        if g: return g, (base[:cut] + suf)[:12]
    return None, None
H = collections.defaultdict(lambda: [0, 0, 0, 0]); D = collections.defaultdict(lambda: [0, 0]); C = collections.Counter()
AB = collections.Counter(); alive = 0; deaths = []
for suf in sys.argv[4:]:
    tank, tname = member('Viadok', suf)
    if not tank: continue
    st = db.execute("SELECT t FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand' ORDER BY t LIMIT 1", (run, tank)).fetchone()
    if not st: print(suf, "no stand"); continue
    t0 = st[0]; tw = t0 + int(win * 1000)
    td = db.execute("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='death' AND type='died' AND t>=?", (run, tank, t0)).fetchone()[0]
    tl = min(tw, td or tw); alive += (tl - t0) / 1000; deaths.append((suf, round((td - t0) / 1000, 1) if td else None))
    for f, ty, p in db.execute("SELECT feature, type, payload FROM event WHERE run_id=? AND guid=? AND t BETWEEN ? AND ? AND feature IN ('heal','damage','rotation')", (run, tank, t0, tl)):
        if not p.startswith('{'): continue
        d = json.loads(p)
        if f == 'heal' and ty == 'done' and d.get('target') == tname:
            h = H[d['spell']]; h[0] += 1; h[1] += d.get('effective', 0); h[2] += d.get('overheal', 0); h[3] += d.get('crit', False)
        elif f == 'damage' and ty == 'done':
            x = D[d['spell']]; x[0] += 1; x[1] += d.get('amount', 0)
        elif f == 'damage' and ty == 'taken':
            for kv in (d.get('absorbs') or '').split(','):
                if ':' in kv:
                    s, a = kv.split(':'); AB[int(s)] += int(a)
        elif f == 'rotation' and ty == 'cast_verified' and d.get('why') != 'cancelled_by_core':
            C[d.get('spell')] += 1
print(f"deaths after stand: {deaths}; alive {alive:.1f} s")
print("self heals: spell n rate/s eff k/s per-event eff k, overheal k, crit")
for s, (n, e, o, c) in sorted(H.items(), key=lambda kv: -kv[1][1]):
    print(f"  {s} n={n} {n/alive:.2f}/s {e/alive/1000:.1f}k/s per={e/n/1000:.1f}k oh={o/n/1000:.1f}k crit={c}")
print("absorbs k/s: " + ", ".join(f"{s} {a/alive/1000:.1f}" for s, a in AB.most_common()))
print(f"damage done {sum(v[1] for v in D.values())/alive/1000:.0f}k/s:")
for s, (n, a) in sorted(D.items(), key=lambda kv: -kv[1][1])[:25]:
    print(f"  {s} n={n} {n/alive:.2f}/s {a/alive/1000:.1f}k/s per={a/n/1000:.1f}k")
print("casts per s: " + ", ".join(f"{s} {n/alive:.2f}" for s, n in C.most_common(30)))
