import sys; sys.path.insert(0, "/home/accoleon/wowmidnight/docs/evidence/i1903-survival24")
import wcl
from collections import defaultdict
T0, T1 = float(sys.argv[1]), float(sys.argv[2])
W = (int(wcl.FIGHT_START + T0*1000), int(wcl.FIGHT_START + T1*1000)); D = T1-T0
A, B = wcl.master()
def ab(s): return "Melee" if s == 1 else B.get(s, str(s))
for dt in ("Healing", "DamageDone", "Casts", "Buffs"):
    ev, cov = wcl.events(dt, "Friendlies", W, extra_ok=True)
    print(f"== {dt} covered={cov} n={len(ev)}")
    agg = defaultdict(lambda: [0, 0.0, 0.0, 0, 0])
    for e in ev:
        if e.get("sourceID") != 1: continue
        if dt == "Healing" and e.get("targetID") != 1: continue
        if dt == "Buffs" and e["type"] not in ("applybuff", "refreshbuff", "removebuff"): continue
        k = (e.get("abilityGameID"), e["type"])
        a = agg[k]; a[0] += 1; a[1] += e.get("amount", 0) + e.get("absorbed", 0); a[2] += e.get("overheal", 0)
        if e.get("hitType") == 2: a[3] += 1
        if dt == "Casts" and e["type"] == "cast": pass
    for (sid, t), (n, amt, oh, crit, _) in sorted(agg.items(), key=lambda kv: -kv[1][1]-kv[1][0]):
        print(f"  {sid} {ab(sid)} {t} n={n} rate={n/D:.2f}/s amt={amt/D/1000:.1f}k/s per={amt/max(n,1)/1000:.1f}k oh/ev={oh/max(n,1)/1000:.1f}k crit={crit}")
