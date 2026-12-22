"""Extracts the periodic events of the cached Den of Nalorakk fights: ticks, casts and aura rows, deduplicated.
Usage: load.py OUT.pickle   (reads the Warcraft Logs response cache only)"""
import collections, gzip, json, pickle, re, sys
R = "/home/accoleon/wowmidnight-runtime/cache/"
ix = json.load(open(R + "mplus-compare/wcl-index.json"))["files"]
codes = set(re.findall(r"nalorakk-([A-Za-z0-9]{16})-\d+\.json", "\n".join(__import__("os").listdir("/home/accoleon/wowmidnight/docs/reference/wcl"))))
codes.add("Rq8vjW6TXLaMwYPA")
ev = collections.defaultdict(dict)
for n, q in ix.items():
    if "events(" not in q: continue
    m = re.search(r'code: "(\w+)"', q)
    if not m or m[1] not in codes: continue
    def walk(o):
        if isinstance(o, dict):
            if isinstance(o.get("data"), list) and o["data"] and isinstance(o["data"][0], dict) and "timestamp" in o["data"][0]:
                yield from o["data"]
            else:
                for v in o.values(): yield from walk(v)
        elif isinstance(o, list):
            for v in o: yield from walk(v)
    for e in walk(json.load(gzip.open(R + "warcraftlogs/" + n, "rt"))):
        k = (e["timestamp"], e.get("type"), e.get("sourceID"), e.get("sourceInstance", 0), e.get("targetID"), e.get("targetInstance", 0),
             e.get("abilityGameID"), e.get("amount"), e.get("packetID"))
        old = ev[m[1]].get(k)
        if not old or len(e) > len(old): ev[m[1]][k] = e
out = {c: sorted(d.values(), key=lambda e: e["timestamp"]) for c, d in ev.items()}
pickle.dump(out, open(sys.argv[1], "wb"))
for c, l in out.items(): print(c, len(l), collections.Counter(e.get("type") for e in l).most_common(8))
