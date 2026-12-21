#!/usr/bin/env -S uv run --quiet --with click>=8.5 python3
"""Brewmaster proc mechanics, reference against ours: per proc spell the hits, the bursts (hits of one spell within
0.25 s = one trigger), hits per burst, damage per hit, and the trigger casts per burst; per-target Aflame hits per second.
Run window as mplus-compare audit's (`run`); ours pooled over the parties.
usage: mech.py ROOT REF OURS[:RUN] [--party a,b] [--min N]  (--min: only 1-s bins where the monk hit >= N targets)"""
import sys
from collections import defaultdict
from importlib.machinery import SourceFileLoader
from importlib.util import module_from_spec, spec_from_loader

root, ref_sel, ours_sel = sys.argv[1:4]
party = sys.argv[sys.argv.index("--party") + 1] if "--party" in sys.argv else None
amin = int(sys.argv[sys.argv.index("--min") + 1]) if "--min" in sys.argv else 0
loader = SourceFileLoader("mpc", f"{root}/tools/mplus-compare/mplus-compare")
m = module_from_spec(spec_from_loader("mpc", loader))
loader.exec_module(m)
kw = dict(cache=None, ref_sel=ref_sel, level=None, ours_specs=[ours_sel], party=party, window=None, before=3.0, after=29.0,
          pulls=None, ref_end=None, ref_begin=None, ref_stand=None, gather_min=8)
ctx = m.build_ctx(kw, "audit")
SPEC = "Monk-Brewmaster"
rw = ctx.win.ref(ctx.ref, ctx.parties)
rdmg = m.ref_player_damage(ctx.ref, rw.lo, rw.hi)
rcast = m.ref_player_casts(ctx.ref, rw.lo, rw.hi)
sides = {"ref": [(rdmg.get(a, []), [(t, s) for t, s, _, _ in rcast.get(a, [])]) for a in ctx.ref_spec(SPEC)], "ours": []}
for P, w in m.window_parties(ctx):
    for g, mm in P.members.items():
        if mm["spec"] == SPEC:
            sides["ours"].append(([((t - w.lo) / 1000, s, a, pet, False, tg) for t, s, a, pet, tg, te in m.our_damage(P, g, w.lo, w.hi)],
                                  [((t - w.lo) / 1000, s) for t, s, src, d in m.our_casts(P, g, w.lo, w.hi)]))

PROCS = [(1271011, "Harmonic Surge", [100780]), (452333, "Overwhelming Force", [100780, 205523, 121253]),
         (196733, "Special Delivery", [119582, 1241059, 322507, 115399]), (1301619, "Fiery Shrapnel", [121253]),
         (1301418, "Aflame", [1301619]), (1292919, "Coalescence", []), (450763, "Aspect of Harmony", []),
         (148135, "Chi Burst", [123986]), (121253, "Keg Smash", [121253]), (115181, "Breath of Fire", [115181]),
         (123725, "Breath of Fire (dot)", []), (387621, "Dragonfire Brew", [115181]), (1265133, "Empty Barrel", [121253]),
         (205523, "Blackout Kick", [205523]), (100780, "Tiger Palm", [100780]), (107270, "Spinning Crane Kick", [322729])]

print(f"window: {rw.label}; ours {len(sides['ours'])} monks" + (f"; only bins with >= {amin} targets" if amin else ""))
cols = ["spell", "name", "side", "secs", "hits/min", "bursts/min", "hits/burst", "tgt/burst", "dmg/hit", "dmg/s", "trig/min", "bursts/trig"]
print("\t".join(cols))
for sid, nm, trig in PROCS:
    for side, mons in sides.items():
        hits = bursts = tgts = dmg = trigc = 0
        secs = 0.0
        for d, c in mons:
            if amin:
                bins = defaultdict(set)
                for e in d:
                    bins[int(e[0])].add(e[5])
                keep = {b for b, s in bins.items() if len(s) >= amin}
                d = [e for e in d if int(e[0]) in keep]
                c = [x for x in c if int(x[0]) in keep]
                secs += len(keep)
            else:
                secs += m.combat_seconds([e[0] for e in d] + [x[0] for x in c])
            ev = sorted((e for e in d if e[1] == sid and not e[3]), key=lambda e: e[0])
            last, cur = None, set()
            for e in ev:
                if last is None or e[0] - last > 0.25:
                    bursts += 1
                    tgts += len(cur)
                    cur = set()
                cur.add(e[5])
                last = e[0]
                hits += 1
                dmg += e[2]
            tgts += len(cur)
            trigc += sum(1 for x in c if x[1] in trig)
        mn = secs / 60 if secs else 1
        print("\t".join(m.cell(v) for v in [sid, nm, side, secs, hits / mn, bursts / mn, hits / bursts if bursts else None,
                                             tgts / bursts if bursts else None, dmg / hits if hits else None, dmg / secs if secs else 0,
                                             trigc / mn, bursts / trigc if trigc else None]))
