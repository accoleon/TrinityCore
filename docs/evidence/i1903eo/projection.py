"""The time from The Hoardmonger's death to Nalorakk's at +24, projected: the reference's damage per part at our damage rate.

usage: uv run --with click python3 projection.py [--one M/s] [--exp A]...

Health: the damage of all five reference players on the part's creatures (Warcraft Logs Rq8vjW6TXLaMwYPA#1), overkill left out.
Rate: ONE * n^EXP, n the part's mean number of creatures under damage per second in the reference (the enemies hit within 3 s).
ONE and EXP: Group.pull.capacity `learn` rows of our newest +24 parties (i1903dg runs 5 and 6). The model's own exponent is 0.66
(`aoe_exp`); the pooled rate over the mean creature count of a whole pull rises with 0.4."""
import argparse, importlib.machinery, importlib.util, os, sys
from collections import defaultdict
A = argparse.ArgumentParser(); A.add_argument("--one", type=float, default=0.97); A.add_argument("--exp", type=float, action="append")
a = A.parse_args(); exps = a.exp or [0.66, 0.4]
ROOT = os.environ.get("WOW_ROOT", "/home/accoleon/wowmidnight")
L = importlib.machinery.SourceFileLoader("mpc", f"{ROOT}/tools/mplus-compare/mplus-compare")
mpc = importlib.util.module_from_spec(importlib.util.spec_from_loader("mpc", L)); sys.modules["mpc"] = mpc; L.exec_module(mpc)
f = mpc.resolve_ref("26582959", mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs"))
actors, _ = f.master()
PARTS = [("valley, route pulls 16-17", 508, 645, None), ("Enduring Winter, pulls 18-20", 645, 782, None),
         ("upper Enduring Winter, pulls 21-22, The Winter Squall", 782, 1146, "trash"), ("Sentinel of Winter", 782, 1146, 244100),
         ("Heart of Rage, g70-g72", 1146, 1420, "trash"), ("Loa Speaker Nanea", 1146, 1420, 244889), ("Nalorakk", 1420, 1650, 246404)]
BOSS = {244100, 244889, 246404}
rows = []
for e in f.events("DamageDone", "Friendlies", 507, None, check=False):
    n = actors.get(e.get("targetID"), {}).get("gameID")
    if n and not e.get("overheal"): rows.append((f.fs(e["timestamp"]), n, (e["targetID"], e.get("targetInstance", 1)), e.get("amount") or 0))
print("part | health M | reference s under damage, M/s | mean creatures | " + " | ".join(f"ours s, exp {x}" for x in exps))
tot = [0.0] * len(exps); rs = 0
for name, lo, hi, who in PARTS:
    R = [r for r in rows if lo <= r[0] < hi and (who is None or (who == "trash" and r[1] not in BOSS) or r[1] == who)]
    dmg = sum(r[3] for r in R) / 1e6
    hit = defaultdict(set)
    for t, n, g, _ in R:
        for s in range(int(t), int(t) + 3): hit[s].add(g)
    secs = len({int(r[0]) for r in R}); mean = sum(map(len, hit.values())) / max(1, len(hit)); rs += secs
    o = [dmg / (a.one * (1 if who in BOSS else mean) ** x) for x in exps]; tot = [p + q for p, q in zip(tot, o)]
    print(f"{name} | {dmg:.0f} | {secs}, {dmg / max(1, secs):.2f} | {mean:.1f} | " + " | ".join(f"{v:.0f}" for v in o))
print(f"sum | | {rs} (parts overlap) | | " + " | ".join(f"{v:.0f}" for v in tot))
