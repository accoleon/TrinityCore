"""need.py [--bins S]: the +24 reference's gathers (Rq8vjW6TXLaMwYPA#1, the only one whose healing events are cached before the first boss): per bin the
creatures alive, the health the tank and the others lost (after absorbs; Stagger ticks counted as the tank's loss, a staggered part when it ticks), what
others healed on them, their own healing, overhealing of the healer, absorbs, and the lowest health; then the healing by source."""
import sys, collections
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "i1903eu"))
import pack_lib as L
mpc = L.mpc; B = 10
r = mpc.resolve_ref("26582959", mpc.WclCache(L.RT / "cache" / "warcraftlogs"))
pl = r.players(); ow = r.owner(); names = mpc.Spells() if hasattr(mpc, "Spells") else None
act, ab = r.master(); nm = lambda s: f"{ab.get(s) or (names.name(s) if names else '')} {s}"
alive = L.alive_at(L.ref("26582959"))
LO, HI = 20, 235
dt = r.events("DamageTaken", "Friendlies", LO, HI); hl = r.events("Healing", "Friendlies", LO, HI)
sec = lambda e: r.fs(e["timestamp"])
bins = collections.defaultdict(lambda: collections.Counter()); low = collections.defaultdict(lambda: {})
src = collections.defaultdict(lambda: collections.Counter()); ST = 124255
tank = next(a for a, p in pl.items() if p["role"] == "tank"); healer = next(a for a, p in pl.items() if p["role"] == "healer")
per = collections.defaultdict(collections.Counter)
for e in dt:
    t = e.get("targetID"); k = int(sec(e) // B) * B
    if t not in pl: continue
    side = "tank" if t == tank else "others"
    bins[k][side] += e.get("amount", 0)
    if e["abilityGameID"] in (ST, 124275, 124274, 124273): bins[k]["stagger tick"] += e.get("amount", 0)
    if e.get("maxHitPoints") and e.get("resourceActor") == 2:
        low[k][t] = min(low[k].get(t, 1), e["hitPoints"] / e["maxHitPoints"])
    who = act.get(e.get("sourceID"), {}).get("name", "?")
    per[side][f"{who}: {nm(e['abilityGameID'])}"] += e.get("amount", 0)
for e in hl:
    t = e.get("targetID"); k = int(sec(e) // B) * B; s = ow.get(e.get("sourceID"), e.get("sourceID"))
    if t not in pl or e["type"] not in ("heal", "absorbed"): continue
    side = "tank" if t == tank else "others"; sid = e["abilityGameID"]
    if e["type"] == "absorbed":
        if sid == 115069 or ab.get(sid) == "Stagger": bins[k]["staggered"] += e["amount"]; continue
        bins[k]["absorb " + side] += e["amount"]; src[f"absorb on {side}"][nm(sid)] += e["amount"]; continue
    kind = "self" if s == t else "ext"
    bins[k][f"{kind} {side}"] += e["amount"]
    src[f"{kind} on {side}"][nm(sid)] += e["amount"]
    if s == healer: bins[k]["overheal"] += e.get("overheal", 0); bins[k]["healer"] += e["amount"]
print("k a second, bins of", B, "s; lowest health seen at a hit (percent) tank/others")
cols = ["tank", "stagger tick", "others", "staggered", "absorb tank", "absorb others", "self tank", "self others", "ext tank", "ext others", "healer", "overheal"]
print("s".rjust(4), "alive".rjust(6), *(c.rjust(13) for c in cols), "low t/o")
tot = collections.Counter()
for k in range(LO, HI, B):
    tot.update(bins[k])
    print(str(k).rjust(4), f"{sum(alive[x] for x in range(k, k + B)) / B:6.1f}", *(f"{bins[k][c] / B / 1e3:13.0f}" for c in cols),
          f"{100 * low[k].get(tank, 1):.0f}/{100 * min([v for t, v in low[k].items() if t != tank] or [1]):.0f}")
print("mean".rjust(11), *(f"{tot[c] / (HI - LO) / 1e3:13.0f}" for c in cols))
for w, (a, b) in (("first stand 60-149 s", (60, 149)), ("second 115-219 s", (149, 219))):
    ext = [0.0] * 400
    for e in hl:
        if e["type"] == "heal" and e.get("targetID") in pl and ow.get(e.get("sourceID"), e.get("sourceID")) != e["targetID"]: ext[int(sec(e))] += e["amount"]
    print(w, "external healing mean", round(sum(ext[a:b]) / (b - a) / 1e3), "k; best windows",
          {n: round(max(sum(ext[i:i + n]) / n for i in range(a, b - n + 1)) / 1e3) for n in (5, 10, 20, 40)})
for k, c in src.items():
    print(f"\n{k}: {sum(c.values()) / (HI - LO) / 1e3:.0f}k a second"); print("  " + "; ".join(f"{n} {v / (HI - LO) / 1e3:.1f}" for n, v in c.most_common(14)))
for k, c in per.items():
    print(f"\nlost by {k}: {sum(c.values()) / (HI - LO) / 1e3:.0f}k a second"); print("  " + "; ".join(f"{n} {v / (HI - LO) / 1e3:.1f}" for n, v in c.most_common(16)))
