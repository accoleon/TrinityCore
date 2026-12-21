import sys; sys.path.insert(0, "/home/accoleon/wowmidnight/docs/evidence/i1903-survival24")
import wcl
from collections import Counter, defaultdict
T0, T1 = float(sys.argv[1]), float(sys.argv[2])
W = (int(wcl.FIGHT_START + T0*1000), int(wcl.FIGHT_START + T1*1000))
A, B = wcl.master()
ev, _ = wcl.events("Healing", "Friendlies", W, extra_ok=True)
ev = [e for e in ev if e.get("targetID") == 1 and e["type"] in ("heal",)]
src = Counter(); cnt = Counter(); ratio = defaultdict(list)
for i, e in enumerate(ev):
    if e.get("abilityGameID") != 216521:
        cnt[(e.get("sourceID"), e.get("abilityGameID"), e.get("tick", False))] += 1; continue
    raw = e.get("amount", 0) + e.get("overheal", 0)
    # the heal it came from: same timestamp, raw*100/70
    cands = [x for x in ev[max(0, i-6):i+6] if x is not e and x.get("abilityGameID") != 216521 and abs(x["timestamp"] - e["timestamp"]) <= 5]
    best = min(cands, key=lambda x: abs((x.get("amount",0)+x.get("overheal",0))*0.7 - raw), default=None)
    if best:
        k = (best.get("sourceID"), best.get("abilityGameID"), best.get("tick", False)); src[k] += 1
        ratio[k].append(raw / max(1, best.get("amount",0)+best.get("overheal",0)))
    else: src["none"] += 1
print("CF events by matched source heal (source actor, spell, tick): n, of heals of that kind, ratio")
for k, n in src.most_common(20):
    nm = B.get(k[1], k[1]) if k != "none" else "none"
    r = sorted(ratio.get(k, [0])); print(f"  {k} {nm} {n} / {cnt.get(k, 0)} ratio med {r[len(r)//2]:.2f}")
print("all non-CF heal kinds on tank:", [(B.get(k[1],k[1]), k[0], k[2], n) for k, n in cnt.most_common(25)])
