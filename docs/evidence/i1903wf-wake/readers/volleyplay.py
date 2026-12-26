"""volleyplay.py ARCHIVE [PAUSES]: how long after a Poison Spear Volley's landing (begin + 3 s) the members of the plays are back within 5.5 yd of the place they stood at as it began, read as volleyback.py reads the logs;
PAUSES (pause.py's file): the same for the casts a pause fell into (from the begin to 1 s after the landing; the landing itself is then up to that pause later), with the strikes of the 6 s after the begin."""
from common import *
from bisect import bisect
P = [(float(l.split()[0]) * 1000, float(l.split()[1]) * 1000) for l in open(sys.argv[2])] if len(sys.argv) > 2 else []
back = {0: [], 1: []}; left = {0: 0, 1: 0}; casts = {0: 0, 1: 0}; hits = {0: 0, 1: 0}
for k, v in KEYS.items():
    run, inst = v[1:3]; B = []
    for t, g, p in rows(k, "avoid", "hazard"):
        if p.get("spell_id") == 1247030 and p.get("cast_left_ms", 0) > 100 and p.get("what") == "ground":
            b = t + p["cast_left_ms"] - 3000
            if not any(abs(b - x) < 700 for x in B): B.append(b)
    pos = {g: c.execute("select t,x/100.0,y/100.0 from member_sample where run_id=? and guid=? and hp>0 order by t", (run, g)).fetchall() for g in guids(k)}
    def at(g, t):
        r = pos[g]; i = bisect(r, (t,))
        if not 0 < i < len(r): return None
        a, b = r[i - 1], r[i]; s = (t - a[0]) / max(b[0] - a[0], 1); return a[1] + (b[1] - a[1]) * s, a[2] + (b[2] - a[2]) * s
    for b in B:
        q = int(any(b - 200 < s + d and s < b + 4000 for s, d in P)); casts[q] += 1
        hits[q] += c.execute(f"select count(*) from damage_taken where run_id=? and spell=1247030 and guid in ({','.join(map(str, pos))}) and t between ? and ?", (run, b, b + 6000)).fetchone()[0]
        for g in pos:
            s, e = at(g, b), at(g, b + 3000)
            if not s or not e or math.dist(s, e) < 5.5: continue
            left[q] += 1; r = next((n / 10 for n in range(101) if (p := at(g, b + 3000 + n * 100)) and math.dist(p, s) < 5.5), None)
            if r is not None: back[q].append(r)
for q, name in ((0, "no pause"), (1, "a pause in it")):
    x = sorted(back[q]); print(name, "casts", casts[q], "struck", hits[q], "left", left[q], "back within 10 s", len(x), "p1 p10 p25 median", [x[int(len(x) * p)] for p in (.01, .1, .25, .5)] if x else "-")
