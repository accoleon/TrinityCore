"""causes.py: why each finished Earth Bolt and Healing Breeze of ours finished (one cause a cast, the first that holds), by creatures and Tenders alive.
A member's interrupt counts as ready when it is back 0.65 s before the cast's end; its reach is 8 yd (Skull Bash 15, Wind Shear 32) between
centres at the cast's start or end (its last event's position); a melee member can step in when the yards left take less than the cast at 7 yd/s."""
import collections, pickle, statistics as st
O, _ = pickle.load(open("/tmp/fn/ours.pkl", "rb")); SP = {1241214: "Earth Bolt", 1297696: "Healing Breeze"}
REACH = {"Viad": 8, "Tret": 8, "Saed": 8, "Tufl": 15, "Kuko": 32}; MELEE = {119381: 8, 99: 12, 408: 8, 22570: 8, 46968: 12, 192058: 8, 5211: 8, 5246: 10, 115078: 22, 2094: 17, 107570: 22}
C = collections.defaultdict(collections.Counter); X = collections.Counter(); rd = collections.defaultdict(collections.Counter); used = collections.Counter(); ex = collections.defaultdict(list); tot = collections.Counter(); why = collections.Counter(); who = collections.Counter(); near = []
def cause(o):
    s = o["ms"] / 1000; m = {k: v for k, v in o["m"].items()}; ready = {}; fired = [x for x in o["orders"] if x[2] in ("fired", "landed")]
    for n, v in m.items():
        if v["up"] and v["cd"] <= s - .65: ready[n] = min([y for y in (v["yd"], v["yd2"]) if y is not None] or [99])
    o["ready"] = len(ready); inr = {n: d for n, d in ready.items() if d <= REACH[n[:4]]}; o["inr"] = len(inr)
    step = {n: d for n, d in ready.items() if n[:4] in ("Tret", "Saed", "Tufl") and n not in inr and (d - REACH[n[:4]]) / 7 + .65 <= s - m[n]["cd"]}
    acc = [x for x in o["orders"] if x[2] == "accepted"]; ref = [x for x in o["orders"] if x[2] in ("refused", "expired", "missed")]
    o["stopready"] = [k for n, v in m.items() if v["up"] for k, cd in v["stop"].items() if cd <= s - 1 and min(v["yd"] or 99, v["yd2"] or 99) <= MELEE[k]]
    here = [n for n, v in m.items() if v["up"] and min(v["yd"] or 999, v["yd2"] or 999) <= 60]; o["here"] = len(here)
    # a predicted order is accepted before the cast begins: its first state inside the cast is then its end
    acc = acc or [x for x in ref if x[3] in ("cooldown", "deadline") and x[0] >= o["ms"] - 500] or [x for x in ref if x[3] == "range"]
    if fired: return "a kick fired and did not stop it"
    if len(here) <= 2: return "three or more members dead or over 60 yd away"
    if acc: return "ordered, not carried out in time"
    if not ready: return "no interrupt ready"
    if inr and all(n[:4] == "Kuko" for n in inr): return "only the healer's in reach, not ordered"
    if inr: return "ready and in reach, not ordered"
    if step: return "ready, a step-in away, not ordered"
    return "ready, out of reach"
if __name__ == "__main__":
    fin = [o for o in O if o["how"] == "completed" and o["spell"] in SP]
    for o in fin:
        c = cause(o); o["cause"] = c
        for k in ("all", "Tenders " + str(min(o["casters"], 3)), "7+ creatures" if o["alive"] >= 7 else "1-6 creatures", SP[o["spell"]]): C[k][c] += 1; tot[k] += 1; X[k, "stop ready in reach"] += bool(o["stopready"]); X[k, "outside 15 yd of every living melee"] += min([v["yd"] or 99 for n, v in o["m"].items() if v["up"] and n[:4] != "Kuko"] or [99]) > 15
        rd[min(o["casters"], 3)][o["ready"]] += 1; ex[c].append(o)
        if o["why"]: why.update(x.split(":")[1].split("(")[0] for x in o["why"][1].split(",") if ":" in x)
    ks = ["all", "Earth Bolt", "Healing Breeze", "1-6 creatures", "7+ creatures", "Tenders 1", "Tenders 2", "Tenders 3"]
    print(f"{'finished casts':44s}" + "".join(f"{k:>15s}" for k in ks)); print(f"{'':44s}" + "".join(f"{tot[k]:15d}" for k in ks))
    for c, _ in C["all"].most_common(): print(f"{c:44s}" + "".join(f"{100 * C[k][c] / max(1, tot[k]):14.0f}%" for k in ks))
    for x in ("stop ready in reach", "outside 15 yd of every living melee"): print(f"{'  of these: ' + x:44s}" + "".join(f"{100 * X[k, x] / max(1, tot[k]):14.0f}%" for k in ks))
    print("interrupts ready before the cast's end, by Tenders alive", {k: dict(sorted(v.items())) for k, v in sorted(rd.items())})
    print("the controller's own reasons (kick_unassigned)", why.most_common())
    # the last use of the interrupts that were not ready
    lu = collections.Counter(); ov = collections.Counter()
    for o in fin:
        for n, v in o["m"].items():
            if v["cd"] > o["ms"] / 1000 - .65 and v["last"]: lu[SP.get(v["last"][1], str(v["last"][1]))] += 1
    print("what the interrupts on cooldown had stopped", lu.most_common(5))
    for c in ex:
        rs = collections.Counter((x[2], x[3]) for o in ex[c] for x in o["orders"] if x[2] not in ("issued", "accepted")); d = [min([v["yd"] or 99 for n, v in o["m"].items() if v["up"]] or [99]) for o in ex[c]]
        w = collections.Counter(x.split(":")[1].split("(")[0] for o in ex[c] if o["why"] for x in o["why"][1].split(",") if ":" in x)
        print(f"-- {c}: {len(ex[c])}; nearest living member {st.median(d):.0f} yd; last order states {rs.most_common(5)}; unassigned {w.most_common(5)}; since key start median {st.median(o['since'] for o in ex[c]):.0f} s; sets {dict(collections.Counter(o['set'] for o in ex[c]))}")
    # doubled effort
    al = [o for o in O if o["spell"] in SP]; two = sum(len({x[1] for x in o["orders"] if x[2] == "fired"}) > 1 for o in al); print("casts with two members' kicks fired", two, "of", len(al), "; casts with a kick and a control within the cast", sum(o["how"] == "interrupted" and bool(o["stops"]) for o in al))
    ov = [o for o in al if o["how"] != "completed"]; print("stopped by:", collections.Counter((o.get("by") or "-")[:4] for o in ov).most_common())
    lat = [(o["end"] - o["t"]) / 1000 for o in al if o["how"] == "interrupted"]; print("seconds into the cast, quartiles", [round(x, 2) for x in st.quantiles(lat, n=4)])
