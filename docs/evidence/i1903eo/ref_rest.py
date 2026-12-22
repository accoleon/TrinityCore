"""A logged keystone run from The Hoardmonger's death to its end: the stands and the seconds between them.

usage: uv run --with click python3 ref_rest.py [--gaps] RUN [RUN...]     RUN = a stored mplus-ref run id

A second is in combat when, in it or the one before, a member dealt or took damage from a creature (ref_split.py's rule); gaps of
one second or less are joined. stand: the creatures first hit in it, the deaths and forces of the creatures that die in it, the damage of the
members a second. gap: the tank's walked yards and speed, what the members cast that is not a spell of the fight."""
import collections, importlib.machinery, importlib.util, math, os, sys
ROOT = os.environ.get("WOW_ROOT", "/home/accoleon/wowmidnight")
L = importlib.machinery.SourceFileLoader("mpc", f"{ROOT}/tools/mplus-compare/mplus-compare")
mpc = importlib.util.module_from_spec(importlib.util.spec_from_loader("mpc", L)); sys.modules["mpc"] = mpc; L.exec_module(mpc)
args = sys.argv[1:]; gaps = "--gaps" in args; args = [a for a in args if not a.startswith("--")]
cache = mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs")
SUMMONS = {246591, 244759, 248666, 272074, 245567}
for sel in args:
    ref = mpc.resolve_ref(sel, cache); rec = ref.record; pl = ref.players(); actors, ab = ref.master()
    forces, need = mpc.ref_forces(ref)
    P = rec["pulls"]; lo, end = P[0]["fight_end_s"], (ref.end_ms - ref.start_ms) / 1000
    hi = min(end, P[2]["fight_end_s"] + 1)
    tank = ref.by_role("tank")[0]; T = f"{tank}.0"
    n = int(hi - lo) + 1; fight = [False] * (n + 2); first = {}; dps = collections.Counter()
    dd = mpc.ref_player_damage(ref, lo, hi)
    ev = [(d[0], d[5], d[2]) for v in dd.values() for d in v]
    ev += [(ref.fs(e["timestamp"]), f'{e.get("sourceID")}.{e.get("sourceInstance", 0)}', 0) for e in ref.events("DamageTaken", "Friendlies", lo, hi)
           if e["type"] == "damage" and e.get("targetID") in pl and actors.get(e.get("sourceID"), {}).get("type") == "NPC"]
    for t, k, a in ev:
        b = int(t - lo); dps[b] += a
        for q in (b, b + 1):
            if 0 <= q < len(fight): fight[q] = True
        if k not in first or t < first[k]: first[k] = t
    dead = {}
    for e in ref.events("Deaths", "Enemies", 0, hi, check=False):
        if e["type"] == "death": dead[f'{e["targetID"]}.{e.get("targetInstance", 0)}'] = ref.fs(e["timestamp"])
    name = lambda k: (actors.get(int(k.split(".")[0]), {}).get("name") or "?")
    entry = lambda k: actors.get(int(k.split(".")[0]), {}).get("gameID")
    pdead = [(ref.fs(e["timestamp"]), pl[e["targetID"]]["spec"]) for e in ref.events("Deaths", "Friendlies", lo, hi, check=False)
             if e["type"] == "death" and e.get("targetID") in pl]
    segs = []; b = 0
    while b < n:
        e = b
        while e < n and fight[e] == fight[b]: e += 1
        segs.append([fight[b], b, e]); b = e
    out = []
    for s in segs:
        if out and out[-1][0] and not s[0] and s[2] - s[1] <= 1: out[-1][2] = s[2]
        elif out and out[-1][0] == s[0]: out[-1][2] = s[2]
        else: out.append(s)
    casts = mpc.ref_player_casts(ref, max(0, lo - 5), hi, 250)
    before = sum(forces.get(entry(k), 0) for k, t in dead.items() if t < lo)
    tot = before; incombat = sum(s[2] - s[1] for s in out if s[0])
    print(f"\n# {sel} +{rec['mythic_level']} {ref.label}: Hoardmonger dies {lo:.1f}, Sentinel {P[1]['fight_start_s']:.1f}-{P[1]['fight_end_s']:.1f}, "
          f"Nalorakk {P[2]['fight_start_s']:.1f}-{P[2]['fight_end_s']:.1f}; clear {rec['clear_time_ms'] / 1000:.1f}; forces at the start {before:.0f}; "
          f"in combat {incombat} of {n} s; member deaths {[(round(t), s) for t, s in pdead]}")
    for f, b, e in out:
        a, z = lo + b, lo + e
        if f:
            new = collections.Counter(name(k) for k, t in first.items() if a - .01 <= t < z and entry(k) not in SUMMONS)
            kill = [k for k, t in dead.items() if a <= t < z + 1]
            fo = sum(forces.get(entry(k), 0) for k in kill); tot += fo
            print(f"  stand {a:6.0f}-{z:6.0f} {e - b:4d} s forces +{fo:3.0f} = {tot:3.0f} dmg {sum(dps[q] for q in range(b, e)) / 1e6:6.0f}M {sum(dps[q] for q in range(b, e)) / max(1, e - b) / 1e6:4.1f}M/s | "
                  + ", ".join(f"{v} {k}" for k, v in new.items()))
        elif e - b >= 2:
            tr = [p for p in ref.positions().get(T, []) if a - 1 <= p[0] <= z + 1]
            d = sum(math.dist(x[1:3], y[1:3]) for x, y in zip(tr, tr[1:]))
            # Warcraft Logs x, y -> game x = y, y = -x
            w = f"({tr[0][2]:.0f},{-tr[0][1]:.0f})->({tr[-1][2]:.0f},{-tr[-1][1]:.0f}) {d:.0f} yd" if tr else "no position"
            print(f"  gap   {a:6.0f}-{z:6.0f} {e - b:4d} s tank {w} {d / max(1, e - b):.1f} yd/s")
            if gaps:
                for m, p in pl.items():
                    c = [f"{t:.0f} {ab.get(s, s)}" for t, s, _, _ in casts.get(m, []) if a - 1 <= t <= z + 1]
                    print(f"          {p['spec']:20s} {'; '.join(c)}")
