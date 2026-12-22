"""Changes between block_wait and block_clear of each member in each Echoing Fury, and what changed with them. usage: flips.py ARCHIVE RUN [spec]"""
import sqlite3, json, sys, collections as C
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2])
per = C.defaultdict(list)
for t, g, p in c.execute("select t,guid,payload from event where run_id=? and type='hazard' and (payload like '%block%') order by t", (run,)):
    d = json.loads(p)
    w = d.get('what')
    if w in ('block_wait', 'block_clear', 'block'): per[g].append((t, w, d))
spec = {}
for g, s in c.execute("select guid,spec from encounter_player"): spec.setdefault(g, s)
out = []; why = C.Counter(); n = 0
for g, rows in per.items():
    fury = [[]]
    for r in rows:
        if fury[-1] and r[0] - fury[-1][-1][0] > 20000: fury.append([])
        fury[-1].append(r)
    for f in fury:
        k = 0
        for a, b in zip(f, f[1:]):
            if {a[1], b[1]} == {'block_wait', 'block_clear'}:
                k += 1; n += 1
                sa, sb = a[2].get('shares', 0), b[2].get('shares', 0)
                why['shares ' + ('gone' if sa and not sb else 'new' if sb and not sa else 'same count' if sa == sb else 'other count')] += 1
        out.append((k, spec.get(g), len(f)))
out.sort(reverse=True, key=lambda x: x[0])
print('member-Furies', len(out), 'switches', n, 'with 3 or more', sum(k >= 3 for k, _, _ in out)); print(dict(why)); print(out[:8])
