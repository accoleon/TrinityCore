"""refcasts.py REFDIR KEY [SPEC]: seconds from the pull of every cast of a reference's members at Nalorakk that is no filler (at most one per 20 s), by member, and the healer's casts per minute."""
import sys, glob, json, collections as C
f = glob.glob(f"{sys.argv[1]}/{int(sys.argv[2]):02d}-*.json")[0]; d = json.load(open(f))
N = {}
for g in glob.glob("/home/accoleon/wowmidnight/docs/reference/wcl/12825-*.json"): N.update({int(k): v for k, v in json.load(open(g)).get("ability_names", {}).items() if v})
t0 = min(e["timestamp"] for e in d["boss"] if e.get("abilityGameID") == 1242860) - 5000; L = (d["win"][1] - t0) / 1000
cls = {a["id"]: a["subType"] for a in d["actors"] if a["type"] == "Player"}; H = C.Counter()
for e in d["heal"]: H[e.get("sourceID")] += e.get("amount", 0)
healer = max(d["players"], key=lambda p: H[p]); T = C.defaultdict(lambda: C.defaultdict(list))
for e in d["pcast"]:
    if e["type"] == "cast" and e.get("sourceID") in cls: T[e["sourceID"]][e["abilityGameID"]].append(round((e["timestamp"] - t0) / 1000))
print(f"== +{d['key']} {L:.0f} s; healing by member {[(cls[p], round(v / 1e6 / L * 1000)) for p, v in H.most_common(5) if p in cls]} k/s")
for p in d["players"]:
    if len(sys.argv) > 3 and cls[p] != sys.argv[3]: continue
    print(cls[p], "(healer)" if p == healer else "", "; ".join(f"{N.get(s, s)} {s} {v}" for s, v in sorted(T[p].items(), key=lambda q: q[1]) if len(v) <= L / 20 and s > 1))
    if p == healer: print("   per minute", {N.get(s, s): round(len(v) * 60 / L, 1) for s, v in sorted(T[p].items(), key=lambda q: -len(q[1]))[:14]})
