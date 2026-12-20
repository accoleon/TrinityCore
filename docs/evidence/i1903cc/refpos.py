"""Reference positions and facings from every cached Warcraft Logs page of Rq8vjW6TXLaMwYPA fight 1 that carries
resources (x, y, facing on the event's resource actor: 1 = source, 2 = target). Cached as JSON in the scratch dir.
Coordinates: Warcraft Logs x, y / 100 (yards); facing / 100 (radians)."""
import gzip, json, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "i1903-survival24"))
import wcl

OUT = "/home/accoleon/wowmidnight-runtime/scratch/i1903-gather24/refpos.json"


def build():
    seen, pos = set(), {}
    for h in wcl.queries():
        r = wcl.page(h)["data"]["reportData"]["report"]
        ev = r.get("events")
        if not ev:
            continue
        for e in ev["data"]:
            if "x" not in e or "resourceActor" not in e:
                continue
            if e["resourceActor"] == 1:
                a, i = e.get("sourceID"), e.get("sourceInstance", 0)
            else:
                a, i = e.get("targetID"), e.get("targetInstance", 0)
            k = (e["timestamp"], a, i)
            if k in seen:
                continue
            seen.add(k)
            pos.setdefault(f"{a}.{i}", []).append([round(wcl.fight_s(e["timestamp"]), 3), e["x"] / 100, e["y"] / 100,
                                                   e.get("facing", 0) / 100, e.get("hitPoints", 0), e.get("maxHitPoints", 0)])
    for v in pos.values():
        v.sort()
    json.dump(pos, open(OUT, "w"))
    return pos


def load():
    if os.path.exists(OUT):
        return json.load(open(OUT))
    return build()


if __name__ == "__main__":
    p = build()
    print(len(p), "units", sum(len(v) for v in p.values()), "samples")
