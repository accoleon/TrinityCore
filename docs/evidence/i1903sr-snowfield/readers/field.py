#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""field.py ROOT OUT ARCHIVE[=NAME] ...: from the end of The Hoardmonger to the first ridge pull, every key of the archives and every log of the
data file that has the places' seconds, on the clock of each place's first blow. OUT/<side>.txt: every creature (first blow, death, damage taken),
the draws, creatures in the fight and damage by 10 s, positions of the five every 10 s and every cast; the summary goes to the terminal."""
import collections, importlib.machinery, importlib.util, statistics, sys
from pathlib import Path
root, out = Path(sys.argv[1]), Path(sys.argv[2])
sys.path[:0] = [str(root / "tools/mplus-run"), str(root / "tools/mplus-compare")]
def load(name, path):
    loader = importlib.machinery.SourceFileLoader(name, str(path))
    mod = importlib.util.module_from_spec(importlib.util.spec_from_loader(name, loader)); sys.modules[name] = mod
    loader.exec_module(mod); return mod
run = load("mplus_run", root / "tools/mplus-run/mplus-run")
places, arc, mpc = run.places, run.arc, run.mpc
layout = places.Layout(root / "tools/mplus-run/dungeons/den-of-nalorakk.toml")
out.mkdir(parents=True, exist_ok=True)
SUM = []
def write(name, side, damage, bounds, casts, pos, label):
    by = {n: (a, b) for n, a, b in bounds}
    f = open(out / f"{name}.txt", "w")
    for place, nxt in (("valley", "snow field"), ("snow field", "ridge")):
        a, b = by.get(place, (None, None))
        if a is None or b is None or b <= a: print(f"{name}: {place} not finished"); continue
        dmg, died = collections.Counter(), side.killed
        for x in damage:
            if a <= x.t <= b: dmg[x.target] += x.amount
        life = sorted((max(v[0][0], 0), g) for g, v in side.life.items() if any(s <= b and e >= a for s, e in v))
        print(f"== {place}: second {a:.0f} to {b:.0f} of the key, {b - a:.0f} s", file=f)
        draws, last = [], None
        for t, g in life:
            if last is None or t - last > 4: draws.append([t, t, 0])
            draws[-1][1] = t; draws[-1][2] += 1; last = t
            print(f"  +{t - a:6.1f} dies {'+%.1f' % (died[g] - a) if g in died else '-':>7} {dmg[g] / 1e6:6.1f} M entry {side.entry[g]} {g}", file=f)
        n = int(b - a)
        fight = sum(side.fight[int(a) + i] for i in range(n))
        cr = [statistics.mean(len(side.alive[min(side.n - 1, int(a) + i + j)]) for j in range(10)) for i in range(0, n, 10)]
        dp = [sum(x.amount for x in damage if a + i <= x.t < a + i + 10) / 1e7 for i in range(0, n, 10)]
        print("  draws", " ".join(f"+{p - a:.0f}:{c}" for p, q, c in draws), file=f)
        print("  creatures by 10 s", " ".join(f"{v:.0f}" for v in cr), file=f)
        print("  M damage a second by 10 s", " ".join(f"{v:.1f}" for v in dp), file=f)
        SUM.append((place, name, label, b - a, fight, n - fight, sum(dmg.values()) / 1e6, statistics.mean(cr), draws, cr, dp, a))
        print("  positions by 10 s", file=f)
        for i in range(0, n, 10):
            print(f"  +{i:4d}", " ".join(f"{who}({x:.0f},{y:.0f})" for who, x, y in pos(a + i)), file=f)
        print("  casts", file=f)
        for t, who, spell in casts(a, b): print(f"  +{t - a:6.1f} {who} {spell}", file=f)
for arg in sys.argv[3:]:
    path, _, nm = arg.partition("=")
    db = arc.Archive(path)
    for key in db.keys(mpc.SPEC_NAMES, layout.mode):
        rows = db.read(key, 2100)
        side = places.Side(layout, rows.damage, rows.taken, rows.end)
        bounds = places.key_bounds(layout, rows, side)
        con, m = db.con, key.members
        ids = ",".join(map(str, m))
        sample = sorted(con.execute(f"select t,guid,x,y from damage_done where run_id=? and x is not null and guid in ({ids})", (key.run,)))
        sample = [((t - key.start_ms) / 1000, m[g]["spec"], x / 100, y / 100) for t, g, x, y in sample]
        def pos(at, s=sample):
            best = {}
            for t, w, x, y in s:
                if abs(t - at) <= 5 and (w not in best or abs(best[w][0] - at) > abs(t - at)): best[w] = (t, x, y)
            return [(w, v[1], v[2]) for w, v in sorted(best.items())]
        cs = sorted((t, m[g]["spec"], sp) for (g, sp), v in rows.casts.items() if g in m for t in v)
        write(f"{nm}{key.label}", side, rows.damage, bounds, lambda a, b, cs=cs: [c for c in cs if a <= c[0] <= b], pos, f"+{key.level}")
fights = layout.places[[p["name"] for p in layout.places].index("ridge")]["log_fight_s"]
for ref in fights:
    r = mpc.resolve_ref(ref, mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs"))
    damage, taken, side = places.log_side(mpc, layout, r)
    bosses = set(side.boss)
    bounds = places.place_bounds(layout.places, side, bosses, log=ref, lead=getattr(r, "lead_s", 0) or 0)
    pl, (actors, abil) = r.players(), r.master()
    cast = sorted((r.fs(e["timestamp"]), pl[e["sourceID"]]["spec"], e.get("abilityGameID"), e.get("x"), e.get("y")) for e in r.events("Casts") if e["type"] == "cast" and e.get("sourceID") in pl)
    def pos(at, s=cast):
        best = {}
        for t, w, _, x, y in s:
            if x is not None and abs(t - at) <= 5 and (w not in best or abs(best[w][0] - at) > abs(t - at)): best[w] = (t, y / 100, -x / 100)
        return [(w, v[1], v[2]) for w, v in sorted(best.items())]
    write(f"log-{ref}", side, damage, bounds, lambda a, b, c=cast: [x[:3] for x in c if a <= x[0] <= b], pos, "log")
for p in ("valley", "snow field"):
    print("==", p)
    for place, name, label, s, fi, o, d, cr, draws, c, dp, a in SUM:
        if place == p:
            print(f"{name:14} {label:4} at {a:4.0f} {s:4.0f} s fight {fi:3.0f} out {o:3.0f} {d:4.0f} M cr {cr:4.1f} | " + " ".join(f"+{x[0] - a:.0f}:{x[2]}" for x in draws) + " | " + " ".join(f"{v:.0f}" for v in c) + " | " + " ".join(f"{v:.1f}" for v in dp))
