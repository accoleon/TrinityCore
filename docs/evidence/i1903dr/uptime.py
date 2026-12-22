#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""uptime.py ARGS... - where Arms' and Outlaw's time goes, on mplus-compare's run window (same arguments as `census`).

Per spec, pooled over the parties: window, alive, in-combat seconds (mplus-compare's combat_seconds), seconds in melee
(between two white swings of the main hand at most SWING_S apart, or 0.75 s around a cast at 6 yd or less), casts per
in-combat minute and per melee minute against the reference's, the power each spell is cast at, and the primary power at
all casts (starved = below the spell's cost line)."""
import importlib.machinery, importlib.util, os, sys, statistics
from collections import Counter, defaultdict
ROOT = os.environ.get("WOW_ROOT", "/home/accoleon/wowmidnight")
loader = importlib.machinery.SourceFileLoader("mpc", f"{ROOT}/tools/mplus-compare/mplus-compare")
mpc = importlib.util.module_from_spec(importlib.util.spec_from_loader("mpc", loader))
sys.modules["mpc"] = mpc
loader.exec_module(mpc)
SPECS = ("Rogue-Outlaw", "Warrior-Arms")
SWING_S = {"Rogue-Outlaw": 2.2, "Warrior-Arms": 4.0}
STARVED = {"Rogue-Outlaw": 45, "Warrior-Arms": 200}   # Energy, Rage x10


def union(iv):
    iv = sorted(iv); tot = 0.0; b = None
    for x, y in iv:
        if b is None or x > b:
            tot += y - x; b = y
        elif y > b:
            tot += y - b; b = y
    return tot


def census(ctx):
    rw = ctx.win.ref(ctx.ref, ctx.parties)
    rc = mpc.ref_player_casts(ctx.ref, rw.lo, rw.hi, dedupe_ms=250)
    rd = mpc.ref_player_damage(ctx.ref, rw.lo, rw.hi)
    name = ctx.spells.name
    for spec in SPECS:
        a = ctx.ref_spec(spec)[0]
        rcs = rd_sw = 0
        rcs = mpc.combat_seconds([d[0] for d in rd[a]] + [c[0] for c in rc[a]])
        rsw = sorted(d[0] for d in rd[a] if d[1] == 0)
        rm = union([(x, y) for x, y in zip(rsw, rsw[1:]) if y - x <= SWING_S[spec]] + [(c[0] - .75, c[0] + .75) for c in rc[a]])
        r = Counter(name(c[1]).lower() for c in rc[a])
        T = Counter(); o = Counter(); pw = defaultdict(list); allpw = []; gaps = Counter()
        for P, w in mpc.window_parties(ctx):
            for g, m in P.members.items():
                if m["spec"] != spec:
                    continue
                dmg = mpc.our_damage(P, g, w.lo, w.hi)
                cs = mpc.dedupe_casts(mpc.our_casts(P, g, w.lo, w.hi, mpc.ALL_SOURCES))
                T["window"] += (w.hi - w.lo) / 1000
                T["combat"] += mpc.combat_seconds([d[0] / 1000 for d in dmg] + [c[0] / 1000 for c in cs])
                sw = sorted(t / 1000 for t, _, d in P.db.rows([g], "damage", "white", w.lo, w.hi, P.run) if d.get("hand") == "main")
                iv = [(x, y) for x, y in zip(sw, sw[1:]) if y - x <= SWING_S[spec]]
                for t, s, src, d in cs:
                    o[name(s).lower()] += 1
                    cd = d.get("cast_distance")
                    if cd is not None and cd <= 6 and d.get("target_entry"):
                        iv.append((t / 1000 - .75, t / 1000 + .75))
                    p = d.get("power_before")
                    if p is not None and p >= 0 and src == "rotation":
                        pw[name(s).lower()].append(p); allpw.append(p)
                T["melee"] += union(iv)
                T["swings"] += len(sw)
                T["bots"] += 1
                T["deaths"] += sum(1 for t in P.deaths[g] if w.lo <= t <= w.hi)
        cm, mm = T["combat"] / 60, T["melee"] / 60
        print(f"\n== {spec}: ours {T['bots']} bots, window {T['window']:.0f} s, in combat {T['combat']:.0f} s ({T['combat']/T['window']:.2f}), "
              f"in melee {T['melee']:.0f} s ({T['melee']/T['combat']:.2f} of combat), deaths {T['deaths']}; main-hand swings/melee s {T['swings']/T['melee']:.2f}")
        print(f"   reference: window {rw.hi-rw.lo:.0f} s, in combat {rcs:.0f} s, in melee {rm:.0f} s, melee swings (both hands)/melee s {len(rsw)/rm:.2f}")
        print(f"   casts at power below {STARVED[spec]}: {sum(p < STARVED[spec] for p in allpw)/len(allpw):.2f}; power at cast p10/50/90 "
              f"{'/'.join(str(sorted(allpw)[int(len(allpw)*q)]) for q in (.1,.5,.9))}")
        print(f"   all casts per combat min: reference {sum(r.values())/rcs*60:.1f}, ours {sum(o.values())/cm:.1f}; per melee min {sum(r.values())/rm*60:.1f} / {sum(o.values())/mm:.1f}")
        print(f"   {'ability':28s} {'ref/combat min':>14s} {'ours':>7s} {'ratio':>6s} {'ref/melee min':>14s} {'ours':>7s} {'ratio':>6s}  power p50")
        for s in sorted(set(r) | set(o), key=lambda s: -(r[s] / rcs * 60 + o[s] / cm)):
            x, y = r[s] / rcs * 60, o[s] / cm
            if x + y < .3:
                continue
            x2, y2 = r[s] / rm * 60, o[s] / mm
            q = lambda b, a: f"{b/a:.2f}" if a else "-"
            print(f"   {s[:28]:28s} {x:14.2f} {y:7.2f} {q(y,x):>6s} {x2:14.2f} {y2:7.2f} {q(y2,x2):>6s}  {statistics.median(pw[s]) if pw[s] else '-'}")
    sys.exit(0)


mpc.census = census
mpc.ANALYSES["census"] = census
sys.argv = ["mplus-compare", "census"] + sys.argv[1:]
mpc.main()
