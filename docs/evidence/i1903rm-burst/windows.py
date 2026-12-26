#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""Every cast round each burst cooldown of a specialization, with the creatures alive and their health.

windows.py SPEC "Cooldown name" [--ref RUN,...] [--ours ARCHIVE --party SUFFIX,...] [--before S] [--after S] [--until S]
"""
import argparse
import importlib.machinery
import importlib.util
import sys
from pathlib import Path

ROOT = Path("/home/accoleon/wowmidnight")
sys.path.insert(0, str(ROOT / "tools/mplus-compare"))
loader = importlib.machinery.SourceFileLoader("mpc", str(ROOT / "tools/mplus-compare/mplus-compare"))
spec = importlib.util.spec_from_loader("mpc", loader)
mpc = importlib.util.module_from_spec(spec)
loader.exec_module(mpc)

p = argparse.ArgumentParser()
p.add_argument("spec"), p.add_argument("cd"), p.add_argument("--ref", default=""), p.add_argument("--ours"), p.add_argument("--party")
p.add_argument("--before", type=float, default=6), p.add_argument("--after", type=float, default=18), p.add_argument("--until", type=float, default=2000)
p.add_argument("--skip", default="")
a = p.parse_args()
spells = mpc.Spells() if not hasattr(mpc, "_spells") else None
skip = {s.strip().lower() for s in a.skip.split(",")}


def show(label, casts, foes):
    """casts: [(s, name)]"""
    casts = [c for c in casts if c[1].lower() not in skip]
    out, last = [], {}
    for t, n in sorted(casts):
        if n in last and t - last[n] < .3:
            continue
        last[n] = t
        out.append((t, n))
    uses = [t for t, n in out if n == a.cd and t < a.until]
    print(f"== {label}: {len(uses)} x {a.cd}")
    for i, t in enumerate(uses):
        gap = t - uses[i - 1] if i else 0
        alive = [(n, h(t)) for n, b, e, h in foes if b <= t + 1 and e > t]
        later = [(n, h(t + 15)) for n, b, e, h in foes if b <= t + 15 and e > t + 15]
        print(f"{t:7.1f} (+{gap:.0f}) alive {len(alive)} hp {sum(h for _, h in alive):.1f}, +15 s {len(later)} hp {sum(h for _, h in later):.1f} | "
              + " ".join(f"{u - t:+.1f} {n};" for u, n in out if t - a.before <= u <= t + a.after))


for run in filter(None, a.ref.split(",")):
    ref = mpc.resolve_ref(run, mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs"))
    foes = mpc.ref_fighters(ref, None, None)
    names = ref.master()[1]
    for pid, m in ref.players().items():
        if m["spec"] == a.spec:
            show(f"log {run} {m['name']}", [(t, names.get(s, str(s))) for t, s, _, _ in mpc.ref_player_casts(ref, None, None).get(pid, [])], foes)
if a.ours:
    ours = mpc.Ours(a.ours)
    for P in ours.parties(None, set(a.party.split(",")) if a.party else None):
        foes = [(n, b - P.start / 1000, e - P.start / 1000, (lambda t, h=h: h(t + P.start / 1000))) for n, b, e, h in mpc.our_fighters(P, P.start - 1000, P.last)]
        for g, m in P.members.items():
            if m["spec"] == a.spec:
                rows = mpc.dedupe_casts(mpc.our_casts(P, g, P.start - 1000, P.last, ("rotation", "heal", "cooldown", "kick", "item", "chain", "walk", "lust")))
                show(f"ours {P.suffix} {m['name']}", [((t - P.start) / 1000, spells.name(s)) for t, s, _, _ in rows], foes)
