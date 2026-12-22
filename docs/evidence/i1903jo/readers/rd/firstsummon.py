"""firstsummon.py: every stored reference: seconds from a Spirit of Hunger's first event (struck, swing or cast) to its Effigy and Feast casts."""
from common import *
from lib import ref, RUNS
al = []
for x, lvl in sorted(RUNS.items(), key=lambda v: v[1]):
    try:
        r = ref(x); ACT, AB = r.master(); ent = lambda a: ACT.get(a, {}).get("gameID")
        first = {}; cast = C.defaultdict(list)
        for dt, tt in (("DamageTaken", "Enemies"), ("DamageTaken", "Friendlies"), ("Casts", "Enemies"), ("Casts", "Friendlies"), ("Debuffs", "Enemies")):
            for e in r.events(dt, tt, check=False):
                for a, i in (("sourceID", "sourceInstance"), ("targetID", "targetInstance")):
                    if ent(e.get(a)) == SPIRIT:
                        k = e.get(i) or 0; t = r.fs(e["timestamp"]); first[k] = min(first.get(k, 1e9), t)
                        if a == "sourceID" and tt == "Enemies" and dt == "Casts" and e["type"] in ("cast", "begincast"): cast[k].append((t, e["abilityGameID"], e["type"]))
    except Exception as err: print(x, lvl, repr(err)[:80]); continue
    for k in sorted(first, key=first.get):
        c = [(round(t - first[k], 1), AB.get(s, {}).get("name") if isinstance(AB.get(s), dict) else AB.get(s), y) for t, s, y in sorted(cast[k])]
        s = next((q[0] for q in c if "melee" not in str(q[1]).lower()), None); al.append(s)
        print(x, f"+{lvl}", "Spirit", k, "first at", round(first[k], 1), c[:4])
