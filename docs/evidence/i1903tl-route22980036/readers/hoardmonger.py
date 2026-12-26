"""hoardmonger.py ARCHIVE: from the cleared second gather to The Hoardmonger's pull, per key: the route pulls and wild packs fought on the way
(engaged creatures, pull.engaged), and the seconds in which the party struck something."""
from common import *
import statistics as S
SECOND = {"log-22980036": 16100, "blood": 1060}
T = {}
for k, (label, run, inst, start, end) in KEYS.items():
    r = ROUTE[k]
    boss = c.execute("select min(opened_ms) from encounter where run_id=? and instance_id=? and name='The Hoardmonger'", (run, inst)).fetchone()[0]
    g = [t for t, _, p in rows(k, "pull", "chain", hi=boss) if p.get("chain") == SECOND[r] and p.get("result") == "gathered"]
    done = [t for t, _, p in rows(k, "pull", "pull", hi=boss) if p.get("result") == "cleared" and t > g[-1]][0]
    b = [t for t in blows(k) if done <= t < boss]
    fight = sum(z - a for a, z in spans(b, 5000)) / 1000
    way = {}
    for t, _, p in rows(k, "pull", "engaged", done, boss): way.setdefault(p.get("spawn_id") or p["entry"], (sec(k, t), p["name"]))
    print(f"{label} {r}: cleared {sec(k, done):.0f}, boss {sec(k, boss):.0f}, between {(boss - done) / 1000:.0f} s, fighting {fight:.0f} s |", "; ".join(f"{s:.0f} {n} {i}" for i, (s, n) in way.items()))
    T.setdefault(r, []).append(((boss - done) / 1000, fight, (boss - start) / 1000, (done - start) / 1000))
for r, v in T.items(): print(r, "median cleared", S.median(x[3] for x in v), "boss", S.median(x[2] for x in v), "between", S.median(x[0] for x in v), "fighting", S.median(x[1] for x in v))
