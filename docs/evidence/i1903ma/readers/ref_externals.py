"""Every defensive one member casts on another (or on the group) in the log: when, on whom, the hits within its duration, the lowest health there. usage: ref_externals.py ref.json"""
import json, sys, collections as C
AB = {6940: ("Blessing of Sacrifice", 12), 1022: ("Blessing of Protection", 10), 204018: ("Blessing of Spellwarding", 10), 633: ("Lay on Hands", 8), 471195: ("Lay on Hands", 8), 31821: ("Aura Mastery", 8),
      51052: ("Anti-Magic Zone", 6), 97462: ("Rallying Cry", 10), 98008: ("Spirit Link Totem", 6), 108281: ("Ancestral Guidance", 10), 198103: ("Earth Elemental (own)", 30), 642: ("Divine Shield (own)", 8)}
G = {31821, 51052, 97462, 98008, 108281}
for r in json.load(open(sys.argv[1])):
    P = {int(k): v.split("-")[0] for k, v in r["P"].items()}; s0 = r["F"]["startTime"]; N = r["N"]
    hp = C.defaultdict(list); hits = C.defaultdict(list)
    for e in r["dt"]:
        g = e.get("targetID")
        if e["type"] != "damage" or g not in P: continue
        t = (e["timestamp"] - s0) / 1000; m = e.get("maxHitPoints") or 0
        if m and e.get("resourceActor") == 2: hp[g].append((t, 100 * e["hitPoints"] / m, m))
        hits[g].append((t, e.get("abilityGameID"), e.get("amount", 0) + (e.get("absorbed") or 0), e.get("sourceID"), m))
    for e in r["c"]:
        if e.get("resourceActor") == 1 and e.get("maxHitPoints") and e["sourceID"] in P: hp[e["sourceID"]].append(((e["timestamp"] - s0) / 1000, 100 * e["hitPoints"] / e["maxHitPoints"], e["maxHitPoints"]))
    for v in hp.values(): v.sort()
    def health(g, t):
        w = [x for x in hp[g] if x[0] <= t]; return w[-1][1] if w else 100.0
    pulls = [((p["startTime"] - s0) / 1000, (p["endTime"] - s0) / 1000, p["name"]) for p in r["F"]["dungeonPulls"] or []]
    rows = C.defaultdict(list)
    for e in r["c"]:
        a = e.get("abilityGameID")
        if a not in AB or e["type"] != "cast" or e.get("sourceID") not in P: continue
        t = (e["timestamp"] - s0) / 1000; name, dur = AB[a]; tg = e.get("targetID")
        who = [g for g in P] if a in G else [tg if tg in P else e["sourceID"]]
        cells = []
        for g in who:
            w = [h for h in hits[g] if t <= h[0] <= t + dur]; mx = next((x[2] for x in hp[g] if x[2]), 1)
            if a in G and sum(h[2] for h in w) < 0.25 * mx: continue
            big = sorted(w, key=lambda h: -h[2])[:2]; low = min([x[1] for x in hp[g] if t <= x[0] <= t + dur] or [health(g, t)])
            before = sum(h[2] for h in hits[g] if t - 3 <= h[0] < t)
            cells.append(f"{P[g]} at {health(g, t):.0f} %, taken 3 s before {100*before/mx:.0f} %, {dur} s after {100*sum(h[2] for h in w)/mx:.0f} % ({len(w)} hits), lowest {low:.0f} %, largest " + ", ".join(f"{N.get(str(h[1]), h[1])} {h[1]} {100*h[2]/mx:.0f} % after {h[0]-t:.1f} s" for h in big))
        pull = next((n for a0, b0, n in pulls if a0 <= t <= b0), "-")
        rows[name].append(f"| {t:.1f} | {pull} | {P[e['sourceID']]} | " + "; ".join(cells) + " |")
    print("# run length %.0f s, deaths %d" % ((r["F"]["endTime"] - s0) / 1000, len(r["de"])))
    for name in dict.fromkeys(v[0] for v in AB.values()):
        print(f"\n## {name}: {len(rows[name])} casts"); print("\n".join(rows[name]))
