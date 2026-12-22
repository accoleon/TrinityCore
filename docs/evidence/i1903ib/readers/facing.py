"""facing.py [RUN ...]: is a dodge or parry of a tank tied to the attacker's side? The attacker's angle off the tank's logged facing by swing outcome, and
the same angle for the melee dealers' own swings at their target (which must lie in front), as the test of the logged facing."""
import sys, re, pathlib
src = pathlib.Path(__file__).with_name("refs.py").read_text().split("pool = {")[0]; exec(src)
cache = M.WclCache(M.runtime_root() / "cache" / "warcraftlogs"); edges = (30, 60, 90, 120, 150, 181); H = {}
def add(k, a): H.setdefault(k, [0] * 6)[next(i for i, x in enumerate(edges) if a <= x)] += 1
for run in RUNS:
    R = load(run, cache); pl = R.players(); T = R.by_role("tank")[0]
    for tol in (0.05, 0.3):
        for e in R.events("DamageTaken", "Friendlies", check=False):
            if e.get("targetID") != T or e.get("abilityGameID") != 1 or R.fs(e["timestamp"]) > 400: continue
            t = R.fs(e["timestamp"]); a = R.near(f"{T}.0", t, tol); b = R.near(f'{e["sourceID"]}.{e.get("sourceInstance", 0)}', t, 0.6)
            if a and b and math.dist(a[1:3], b[1:3]) > 1: add((pl[T]["spec"], "taken", tol, {7: "dodge", 8: "parry", 0: "miss", 10: "immune"}.get(e.get("hitType"), "block" if e.get("blocked") else "hit")), ang(a[1:3], b[1:3], a[3]))
    for e in R.events("DamageDone", "Friendlies", check=False):
        q = pl.get(e.get("sourceID"))
        if e.get("abilityGameID") != 1 or not q or R.fs(e["timestamp"]) > 400: continue
        t = R.fs(e["timestamp"]); a = R.near(f'{e["sourceID"]}.0', t, 0.3); b = R.near(f'{e["targetID"]}.{e.get("targetInstance", 0)}', t, 0.3)
        if a and b and math.dist(a[1:3], b[1:3]) > 1: add(("own swings", q["role"], 0, ""), ang(a[1:3], b[1:3], a[3]))
print("angle of the other creature off the facing: up to", edges)
for k, v in sorted(H.items()): print(f"{' '.join(map(str, k)):46} {v}  n {sum(v)}, over 90 {sum(v[3:]) / sum(v):.0%}")
