#!/usr/bin/env python3
"""Healing on the four members other than the tank by how much health they miss: the raw healing they get a second (their own healing in,
Frenzied Regeneration, Crimson Vial, potions and Healing Tide out) and the exponent a of `share of the healing ~ (missing share)^a`.
usage: heal_need.py heal.json kills.json DB:RUNS      (heal.json: 26582959's healing events)"""
import collections, json, math, os, statistics as st, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "i1903ev"))
import hoardlib as h
EDGE = (.15, .30, .45, .60)
def report(name, secs):
    """secs: [(missing share by member {m: x}, healing by member {m: k})] of consecutive seconds"""
    b = collections.defaultdict(list)
    for miss, heal in secs: b[sum(st.mean(miss.values()) >= e for e in EDGE)].append(sum(heal.values()))
    print(name, {f"mean missing {([0] + list(EDGE))[k]:.0%}+": f"{st.mean(v):.0f}k/s, {len(v)} s" for k, v in sorted(b.items())})
    best = None
    for a in (0, .5, 1, 1.5, 2, 2.5, 3, 4):
        err = 0; n = 0
        for miss, heal in secs:
            tot = sum(heal.values()); w = {m: max(x, .01) ** a for m, x in miss.items()}
            if tot <= 0 or st.mean(miss.values()) < .15: continue
            for m in miss: err += (heal[m] / tot - w[m] / sum(w.values())) ** 2 * tot; n += tot
        err /= max(n, 1); best = min(best or (9, 0), (err, a)); print(f"   exponent {a}: error {err:.4f}", end=";")
    print("\n   best exponent", best[1])
    one = collections.defaultdict(list)
    for miss, heal in secs:
        for m, x in miss.items(): one[sum(x >= e for e in EDGE)].append(heal[m])
    print("   one member's healing by its own missing health", {f"{([0] + list(EDGE))[k]:.0%}+": f"{st.mean(v):.0f}k/s" for k, v in sorted(one.items())})
def smooth(rows): return [({m: r[0][m] for m in r[0]}, r[1]) for r in rows]
H = json.load(open(sys.argv[1]))["26582959"]; K = next(k for k in json.load(open(sys.argv[2])) if k["run"] == 26582959)
ids = [i for i, s in H["players"].items() if "Brew" not in s]; hp = {i: 1.0 for i in ids}; heal = collections.defaultdict(lambda: {i: 0 for i in ids}); state = {}
ev = sorted([(e["t"], str(e["targetID"]), e, 1) for e in H["heal"] if str(e["targetID"]) in ids] + [(e["t"], str(e["targetID"]), e, 0) for e in K["taken"] if str(e["targetID"]) in ids], key=lambda x: x[0])
at = 0
OUT = ("Frenzied Regeneration", "Crimson Vial", "Healing Tide", "Concentrated Silvermoon Health Potion")
for t, i, e, is_heal in ev:
    while at < t: state[at] = dict(hp); at += 1
    if e.get("maxHitPoints"): hp[i] = e["hitPoints"] / e["maxHitPoints"]
    if is_heal and e["type"] == "heal" and H["abilities"].get(str(e["abilityGameID"])) not in OUT and t >= 0: heal[int(t)][i] += ((e["amount"] or 0) + (e["overheal"] or 0)) / 1e3
report("26582959", [({m: 1 - x for m, x in state[s].items()}, heal[s]) for s in range(1, 236)])
con, runs = h.connect(sys.argv[3]); secs = []
for p in h.pulls(con, runs):
    who = {g: s for g, s in p["members"].items() if s != "Brew"}; guid = {f"Player-1-{g:08X}": g for g in who}; hp = {g: 1.0 for g in who}; heal = collections.defaultdict(lambda: {g: 0 for g in who}); state = {}; at = 0
    alive = min([a for a, _, _ in p["deaths"]] or [(p["end"] - p["start"]) / 1000])
    rows = [(t, g, json.loads(pl), 1) for t, g, pl in con.execute("select t, guid, payload from event where t between ? and ? and subsystem='Combat' and feature='heal' and type='done'", (p["start"], int(p["start"] + alive * 1000)))]
    for g in who: rows += [(t, g, d, 0) for t, *_, d in h.rows(con, g, p["start"], p["start"] + alive * 1000, ["Combat.damage.taken"])]
    for t, g, d, is_heal in sorted(rows, key=lambda x: x[0]):
        t = (t - p["start"]) / 1000
        while at < t: state[at] = dict(hp); at += 1
        if is_heal:
            g = guid.get(d["target_guid"])
            if g is None: continue
            hp[g] = d["target_hp"] / max(1, d["target_max_hp"]); heal[int(t)][g] += d["amount"] / 1e3
        elif d.get("max_hp"): hp[g] = d["hp"] / d["max_hp"]
    secs += [({m: 1 - x for m, x in state[s].items()}, heal[s]) for s in range(1, int(alive)) if s in state]
report("ours, five alive", secs)
