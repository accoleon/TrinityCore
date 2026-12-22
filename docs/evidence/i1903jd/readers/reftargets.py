"""Damage of the reference parties at the Sentinel of Winter by target, per member. usage: reftargets.py POS_DIR LEVEL..."""
import sys, os, collections as C
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../i1903dv"))
from ref_geometry import Run
for lvl in sys.argv[2:]:
    r = Run(f"{sys.argv[1]}/pos_{lvl}.json"); own = {i: a.get("petOwner") for i, a in r.act.items()}
    T = C.defaultdict(C.Counter); inst = C.defaultdict(set); span = {}
    for e in r.ev:
        if e["dt"] != "DamageDoneF" or e["type"] != "damage" or not 0 <= r.t(e) <= r.len: continue
        s = own.get(e["sourceID"]) or e["sourceID"]
        if s not in r.players or e["targetID"] in r.players: continue
        n = r.n(e["targetID"]); T[n][r.n(s)] += e.get("amount", 0) + e.get("absorbed", 0); inst[n].add((e["targetID"], e.get("targetInstance", 0)))
        a, b = span.get(n, (9e9, 0)); span[n] = (min(a, r.t(e)), max(b, r.t(e)))
    print(f"+{lvl} {r.len:.0f} s")
    for n in sorted(T, key=lambda n: -sum(T[n].values())):
        t = sum(T[n].values())
        print(f"   {n[:24]:24s} x{len(inst[n]):2d} {t/1e6:6.1f}M {t/1e3/r.len:5.0f} k/s, {span[n][0]:.0f}-{span[n][1]:.0f} s  " + " ".join(f"{k[:9]} {v/1e3/r.len:.0f}" for k, v in T[n].most_common()))
