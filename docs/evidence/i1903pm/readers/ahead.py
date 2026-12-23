"""Heals with a cast time, log: the target's health as the cast begins and lands, the damage it took meanwhile, stopped casts, overheal;
and the casts begun at a member of 90 percent or more: what struck it before the heal landed."""
from lib import *
import bisect
SP = {19750: "Flash of Light", 82326: "Holy Light"}
def hp_track(r, pl):
    H = collections.defaultdict(dict)
    for dt in ("DamageTaken", "Healing", "Casts", "DamageDone"):
        for e in r.events(dt, check=False):
            who = e.get("sourceID") if e.get("resourceActor") == 1 else e.get("targetID") if e.get("resourceActor") == 2 else None
            if who in pl and e.get("maxHitPoints"): H[who][e["timestamp"]] = 100 * e["hitPoints"] / e["maxHitPoints"]
    return {k: sorted(v.items()) for k, v in H.items()}
def at(tr, t, before=True):
    i = bisect.bisect(tr, (t, 1e9)); return tr[i - 1][1] if i else 100
if __name__ == "__main__":
  for run in RUNS:
    r = ref(run); h = healer(r); pl = r.players(); H = hp_track(r, pl); ab = r.master()[1]
    C = [e for e in r.events("Casts") if e.get("sourceID") == h]
    dmg = [e for e in r.events("DamageTaken") if e.get("targetID") in pl]
    heals = [e for e in r.events("Healing", check=False) if e.get("sourceID") == h and "amount" in e]
    beg = [(i, e) for i, e in enumerate(C) if e["type"] == "begincast" and e["abilityGameID"] in SP]
    rows = []; stopped = []; inst = collections.Counter()
    for i, e in beg:
        nxt = next((x for x in C[i + 1:] if x["type"] in ("cast", "begincast") and x["abilityGameID"] not in (1,)
                    and (x["abilityGameID"] in SP or x["type"] == "begincast" or x["abilityGameID"] in (275773, 20473, 415091, 85673, 85222, 4987, 96231, 432459, 1241413))), None)
        if not nxt or nxt["abilityGameID"] != e["abilityGameID"] or nxt["type"] != "cast" or nxt["timestamp"] - e["timestamp"] > 3000:
            stopped.append((round(r.fs(e["timestamp"])), SP[e["abilityGameID"]], nxt and round((nxt["timestamp"] - e["timestamp"]) / 1e3, 1), nxt and ab.get(nxt["abilityGameID"]))); continue
        t0, t1, g = e["timestamp"], nxt["timestamp"], nxt.get("targetID")
        if g not in pl: continue
        d = [x for x in dmg if x["targetID"] == g and t0 < x["timestamp"] <= t1]; lost = sum(x.get("amount", 0) for x in d)
        hh = [x for x in heals if x["abilityGameID"] == e["abilityGameID"] and x["targetID"] == g and abs(x["timestamp"] - t1) < 150]
        mx = next((x["maxHitPoints"] for x in hh if x.get("maxHitPoints")), 1e6)
        oh = sum(x.get("overheal", 0) for x in hh) / max(1, sum(x["amount"] + x.get("overheal", 0) for x in hh))
        big = collections.Counter()
        for x in d: big[ab.get(x["abilityGameID"], "melee")] += x.get("amount", 0)
        rows.append((SP[e["abilityGameID"]], (t1 - t0) / 1e3, at(H[g], t0), at(H[g], t1 - 1), 100 * lost / mx, 100 * oh, pl[g]["role"], round(r.fs(t0)), big.most_common(1), round(min((at(H[k], t0 - 1) for k in H if k != g), default=100))))
    for e in C:
        if e["type"] == "cast" and e["abilityGameID"] in SP and not any(x["abilityGameID"] == e["abilityGameID"] and 0 < e["timestamp"] - x["timestamp"] < 3000 for _, x in beg): inst[SP[e["abilityGameID"]]] += 1
    print("==", run, "casts with a bar", len(rows), "stopped", len(stopped), "without a bar", dict(inst))
    for n in SP.values():
        v = [x for x in rows if x[0] == n]
        if not v: continue
        print(f"  {n}: {len(v)}, bar {st.median(x[1] for x in v):.2f} s; health at the begin (quartiles) {[round(q) for q in st.quantiles([x[2] for x in v], n=4)]} at the landing {[round(q) for q in st.quantiles([x[3] for x in v], n=4)]}; overheal {st.mean(x[5] for x in v):.0f} %")
        f = [x for x in v if x[2] >= 90]; k = [x for x in f if x[4] >= 15]
        print(f"     begun at 90 % or more: {len(f)}; struck for 15 % or more before the landing: {len(k)}; overheal of those begun at 90 %: {st.mean(x[5] for x in f) if f else 0:.0f}")
        for x in k: print("        ", x[7], x[6], [round(y) for y in x[2:6]], x[8], "lowest other member", x[9])
    print("  stopped:", stopped[:60])
