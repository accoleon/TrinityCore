#!/usr/bin/env -S uv run --quiet --with click>=8.5 python3
"""Per-ability damage per second of one spec, reference against ours, only in 1-s bins where that player damaged
N or more distinct targets (mplus-compare audit's `7+ tgt` column, split by ability; its own summarize/ability_rows).
usage: ability7.py ROOT REF OURS[:RUN] SPEC [MIN=7] [--party a,b]"""
import sys
from collections import defaultdict
from importlib.machinery import SourceFileLoader
from importlib.util import module_from_spec, spec_from_loader

root, ref_sel, ours_sel, spec = sys.argv[1:5]
amin = int(sys.argv[5]) if len(sys.argv) > 5 and not sys.argv[5].startswith("--") else 7
party = sys.argv[sys.argv.index("--party") + 1] if "--party" in sys.argv else None
loader = SourceFileLoader("mpc", f"{root}/tools/mplus-compare/mplus-compare")
m = module_from_spec(spec_from_loader("mpc", loader))
loader.exec_module(m)
kw = dict(cache=None, ref_sel=ref_sel, level=None, ours_specs=[ours_sel], party=party, window=None, before=3.0, after=29.0,
          pulls=None, ref_end=None, ref_begin=None, ref_stand=None, gather_min=8)
ctx = m.build_ctx(kw, "audit")
rw = ctx.win.ref(ctx.ref, ctx.parties)
rdmg = m.ref_player_damage(ctx.ref, rw.lo, rw.hi)
rcast = m.ref_player_casts(ctx.ref, rw.lo, rw.hi)
ref_p = [{"damage": rdmg.get(a, []), "casts": [(t, s) for t, s, _, _ in rcast.get(a, [])], "crit": True} for a in ctx.ref_spec(spec)]
ours_p = []
for P, w in m.window_parties(ctx):
    for g, mm in P.members.items():
        if mm["spec"] != spec:
            continue
        ours_p.append({"damage": [((t - w.lo) / 1000, s, a, pet, False, tg) for t, s, a, pet, tg, te in m.our_damage(P, g, w.lo, w.hi)],
                       "casts": [((t - w.lo) / 1000, s) for t, s, src, d in m.our_casts(P, g, w.lo, w.hi)], "crit": False})
orig = m.summarize
m.summarize = lambda players, aoe_min=None: orig(players, amin)
_, rt, rs = orig(ref_p, amin)
_, ot, os_ = orig(ours_p, amin)
print(f"{spec}: bins with >= {amin} targets; ref {rs:.0f} s {rt/rs if rs else 0:,.0f}/s, ours {os_:.0f} s over {len(ours_p)} players "
      f"{ot/os_ if os_ else 0:,.0f}/s, ratio {(ot/os_)/(rt/rs) if rs and os_ else 0:.2f}")
cols = ["spell", "ability", "ref cpm", "ref hit/c", "ref %", "ref dmg/hit", "ref crit%", "ref /s", "ours cpm", "ours hit/c", "ours %",
        "ours dmg/hit", "ours /s", "ratio", "lost /s", "flag"]
print("\t".join(cols))
for r in m.ability_rows(ctx.spells, ref_p, ours_p):
    if (r[7] or 0) < 50 and (r[12] or 0) < 50 and not r[2] and not r[8]:
        continue
    print("\t".join(m.cell(v) for v in r))
