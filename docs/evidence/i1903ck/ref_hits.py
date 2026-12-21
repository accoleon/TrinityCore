"""Reference hits per cast: each player's damage events of one ability within 250 ms of the first form one cast.
Usage: ref_hits.py FROM_S TO_S  (fight seconds; the first stand is 31 s)."""
import sys; sys.path.insert(0, "/home/accoleon/wowmidnight/docs/evidence/i1903-survival24")
import wcl
from collections import defaultdict
T0, T1 = float(sys.argv[1]), float(sys.argv[2])
W = (int(wcl.FIGHT_START + T0 * 1000), int(wcl.FIGHT_START + T1 * 1000))
A, B = wcl.master()
ev, cov = wcl.events("DamageDone", "Friendlies", W, extra_ok=True)
print(f"window {T0}-{T1} s covered={cov} n={len(ev)}")
casts = defaultdict(list)  # (src, ability) -> [(t0, set(targets))]
for e in ev:
    if e.get("type") != "damage" or e.get("tick"):
        continue
    k = (e.get("sourceID"), e.get("abilityGameID"))
    c = casts[k]
    if c and e["timestamp"] - c[-1][0] <= 250:
        c[-1][1].add((e.get("targetID"), e.get("targetInstance")))
    else:
        c.append([e["timestamp"], {(e.get("targetID"), e.get("targetInstance"))}])
for (src, sid), c in sorted(casts.items()):
    if src not in wcl.PLAYERS or not c:
        continue
    hits = sorted(len(s) for _, s in c)
    mean = sum(hits) / len(hits)
    if mean < 1.5 and sid not in (100780, 121253):
        continue
    print(f"{wcl.PLAYERS[src]:11} {sid:8} {B.get(sid, str(sid))[:28]:28} casts {len(c):3} hits/cast {mean:5.1f} median {hits[len(hits)//2]:3} max {hits[-1]}")
