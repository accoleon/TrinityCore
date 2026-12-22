"""gap_trace.py DB RUN NAMEPREFIX LO HI: each gap of over 2.5 s without a cast that starts LO..HI s after a bellow: what the member logged in it."""
import collections, json, math, sqlite3, sys
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2]); who, lo, hi = sys.argv[3], float(sys.argv[4]), float(sys.argv[5]); nm = dict(c.execute("select guid,name from bot")); seen = set(); tot = collections.Counter(); n = 0; out = []
for e, inst, o, z in c.execute("select id,instance_id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3207 order by opened_ms", (run,)).fetchall():
    g = [x for x, in c.execute("select guid from encounter_player where encounter=?", (e,))]; k = nm[g[0]][-2:]
    if k in seen: continue
    seen.add(k); x = next(y for y in g if nm[y].startswith(who)); q = ",".join(map(str, g)); b = []
    for t, in c.execute(f"select t from event where run_id=? and guid in({q}) and t between ? and ? and type='taken' and (payload like '%\"spell\":1235125,%' or payload like '%\"spell\":1234681,%') order by t", (run, o, z)):
        if not b or t - b[-1] > 15000: b.append(t)
    end = c.execute("select min(t) from event where run_id=? and guid=? and type='died' and t>?", (run, x, o)).fetchone()[0] or z
    ev = [(t, ty, X, Y, json.loads(p)) for t, ty, X, Y, p in c.execute("select t,type,x,y,payload from event where run_id=? and guid=? and t between ? and ? and type not in('done','aura','projection','deadly','planned','white','entry','release','claim','cast') order by t,id", (run, x, o, min(z, end)))]
    ct = [t for t, ty, X, Y, p in ev if ty == "cast_verified"]
    for a, d in zip(ct, ct[1:]):
        r = [a - v for v in b if v <= a]
        if d - a < 2500 or not r or not lo <= min(r) / 1000 <= hi: continue
        n += 1; w = [(t, ty, X, Y, p) for t, ty, X, Y, p in ev if a < t < d]
        lab = [f"{ty}:{p.get('what') or p.get('why') or p.get('reason') or p.get('state') or ''}{(':' + str(p.get('spell') or p.get('source') or p.get('kind') or '')) if ty in ('hazard', 'order', 'taken', 'refused', 'cast_unverified') else ''}" for t, ty, X, Y, p in w]
        for l in set(lab): tot[l] += (d - a) / 1000
        out.append(f"{k} bellow+{min(r) / 1000:.1f} for {(d - a) / 1000:.1f}s moved {math.dist(w[0][2:4], w[-1][2:4]) if w and w[0][2] and w[-1][2] else 0:.0f} yd: " + " ".join(f"{(t - a) / 1000:.1f}{l}" for (t, *_), l in zip(w, lab))[:420])
print(who, "gaps", n); print([(k, round(v)) for k, v in tot.most_common(16)]); print("\n".join(out[: int(sys.argv[6]) if len(sys.argv) > 6 else 8]))
