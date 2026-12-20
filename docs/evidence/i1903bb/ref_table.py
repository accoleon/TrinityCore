#!/usr/bin/env python3
"""The reference's big-pull table from ref_fetch.py's JSON: per player damage done by ability (total, k/s, hits, casts,
targets per volley = distinct targets of one source and ability within 0.4 s, non-tick hits), healing by ability (with
overheal), and for the tank damage taken (amount, absorbed, mitigated, unmitigated), hit types of melee, healing
received by source ability. Usage: ref_table.py REF.json"""
import collections, json, sys
d = json.load(open(sys.argv[1]))
N, A = d["names"], d["abilities"]
pets = {int(k): int(v) for k, v in d["pets"].items()}
PL = {1: "Brewmaster", 2: "Feral", 3: "Restoration", 4: "Arms", 5: "Outlaw"}
def owner(i): return pets.get(i, i)
for key, w in d["windows"].items():
    a, b = min(e["t_s"] for e in w["Casts"]), max(e["t_s"] for e in w["Casts"])
    span = {"spirit1": 41, "pull10": 46}[key]
    print(f"===== reference window {key} ({span} s)")
    dd = collections.defaultdict(lambda: collections.defaultdict(lambda: [0, 0, []]))
    for e in w["DamageDone"]:
        o = owner(e.get("sourceID"))
        if o not in PL or e.get("type") != "damage" or str(e.get("targetID")) in ("1", "2", "3", "4", "5"): continue
        r = dd[o][e["abilityGameID"]]; r[0] += e.get("amount", 0) + e.get("absorbed", 0); r[1] += 1
        if not e.get("tick"): r[2].append((e["t_s"], e.get("targetID"), e.get("targetInstance")))
    casts = collections.defaultdict(collections.Counter)
    for e in w["Casts"]:
        if e.get("type") == "cast" and e.get("sourceID") in PL: casts[e["sourceID"]][e["abilityGameID"]] += 1
    for p in PL:
        tot = sum(r[0] for r in dd[p].values())
        print(f"-- {PL[p]}: damage {tot/1e6:.1f}M = {tot/span/1e3:.0f}k/s")
        for ab, r in sorted(dd[p].items(), key=lambda kv: -kv[1][0])[:12]:
            vol, cur = [], None
            for t, tg, ti in sorted(r[2]):
                if cur and t - cur[0] <= 0.4: cur[1].add((tg, ti))
                else: cur = [t, {(tg, ti)}]; vol.append(cur)
            tpv = sum(len(v[1]) for v in vol) / len(vol) if vol else 0
            print(f"   {A.get(str(ab), ab)[:24]:24s} {ab:>8} {r[0]/1e6:7.2f}M {r[0]/span/1e3:6.0f}k/s hits {r[1]:4d} casts {casts[p].get(ab, 0):3d} volleys {len(vol):3d} targets/volley {tpv:4.1f}")
        print("   casts/min:", ", ".join(f"{A.get(str(k), k)} {v*60/span:.0f}" for k, v in casts[p].most_common(12)))
    hd = collections.defaultdict(lambda: collections.defaultdict(lambda: [0, 0]))
    for e in w["Healing"]:
        o = owner(e.get("sourceID"))
        if o in PL and e.get("type") in ("heal", "absorbed"):
            r = hd[o][e["abilityGameID"]]; r[0] += e.get("amount", 0); r[1] += e.get("overheal", 0)
    for p in (1, 3):
        tot = sum(r[0] for r in hd[p].values())
        print(f"-- {PL[p]} healing {tot/span/1e3:.0f}k/s: " + ", ".join(f"{A.get(str(k), k)} {v[0]/span/1e3:.0f}k/s (oh {v[1]/max(1,v[0]+v[1])*100:.0f}%)" for k, v in sorted(hd[p].items(), key=lambda kv: -kv[1][0])[:10]))
    rec = collections.Counter()
    for e in w["Healing"]:
        if e.get("targetID") == 1 and e.get("type") in ("heal", "absorbed"): rec[(PL.get(owner(e.get("sourceID")), "?"), A.get(str(e["abilityGameID"]), e["abilityGameID"]))] += e.get("amount", 0)
    print(f"-- tank healing received {sum(rec.values())/span/1e3:.0f}k/s: " + ", ".join(f"{k[0]}:{k[1]} {v/span/1e3:.0f}k/s" for k, v in rec.most_common(10)))
    tk = collections.defaultdict(lambda: [0, 0, 0, 0, 0]); ht = collections.Counter()
    for e in w["DamageTaken"]:
        if e.get("targetID") != 1 or e.get("type") != "damage": continue
        k = A.get(str(e["abilityGameID"]), e["abilityGameID"]); r = tk[k]
        r[0] += e.get("amount", 0); r[1] += e.get("absorbed", 0); r[2] += e.get("mitigated", 0); r[3] += e.get("unmitigatedAmount", 0); r[4] += 1
        if e["abilityGameID"] == 1: ht[e.get("hitType")] += 1
    for k, r in sorted(tk.items(), key=lambda kv: -kv[1][3]):
        print(f"   tank taken {str(k)[:22]:22s} amount {r[0]/span/1e3:6.0f}k/s absorbed {r[1]/span/1e3:6.0f}k/s mitigated {r[2]/span/1e3:6.0f}k/s unmitigated {r[3]/span/1e3:6.0f}k/s n {r[4]}")
    print("   tank melee hitType counts:", dict(ht))
