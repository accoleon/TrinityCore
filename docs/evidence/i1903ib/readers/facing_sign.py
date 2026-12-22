"""facing_sign.py [RUN ...]: which reading of the logged facing puts a player's own swing target in front: the length (0 none, 1 all) and the mean of the angle
to the target minus and plus the facing, by who the logged position belongs to."""
import sys, pathlib, cmath
src = pathlib.Path(__file__).with_name("refs.py").read_text().split("pool = {")[0]; exec(src)
cache = M.WclCache(M.runtime_root() / "cache" / "warcraftlogs"); H = {}
for run in RUNS:
    R = M.resolve_ref(run, cache); pl = R.players()
    for e in R.events("DamageDone", "Friendlies", check=False):
        q = pl.get(e.get("sourceID"))
        if e.get("abilityGameID") != 1 or not q or R.fs(e["timestamp"]) > 1500: continue
        t = R.fs(e["timestamp"]); a = R.near(f'{e["sourceID"]}.0', t, 0.3); b = R.near(f'{e["targetID"]}.{e.get("targetInstance", 0)}', t, 0.3)
        if a and b and math.dist(a[1:3], b[1:3]) > 1.5: H.setdefault((run, q["spec"]), []).append((math.atan2(b[2] - a[2], b[1] - a[1]), a[3]))
for (run, spec), v in H.items():
    if len(v) < 50: continue
    m, p = sum(cmath.exp(1j * (x - f)) for x, f in v) / len(v), sum(cmath.exp(1j * (x + f)) for x, f in v) / len(v)
    print(f"{run} {spec:24} n {len(v):5} minus: {abs(m):.2f} at {math.degrees(cmath.phase(m)):5.0f} deg, plus: {abs(p):.2f} at {math.degrees(cmath.phase(p)):5.0f} deg; facing range {min(f for _, f in v):.2f} to {max(f for _, f in v):.2f}")
