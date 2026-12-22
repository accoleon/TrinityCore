"""through.py: share of the bellow let through at the hit and per tick, before absorbs, by spec and personal defensive up; reference +24 against ours +24 (raw 1240k and 222k)."""
import json, collections, statistics as st
S = "/home/accoleon/wowmidnight-runtime/scratch/i1903gh/"
R = [r for r in json.load(open(S + "ref.json")) if r["run"] == 26582959] ; O = [r for r in json.load(open(S + "ours50.json")) if r["level"] == 24]
P = {1966, 108271, 22812, 61336, 118038, 23920, 385391, 5487, 120954, 325174, 98008, 97463, 31224, 212800}
print("reference +24"); g = collections.defaultdict(list)
for r in R: g[r["spec"], tuple(b.rsplit(" ", 1)[0] for b in r["buffs"] if "Ancestral" not in b)].append((r["through_hit"], r["through_tick"], r["max"]))
for k, v in sorted(g.items()): print(" ", k[0], "+".join(k[1]) or "nothing", len(v), *(f"{st.median(x[i] for x in v):.2f}" for i in (0, 1)), f"max {v[0][2] / 1e3:.0f}")
print("ours +24"); g = collections.defaultdict(list)
for r in O:
    if r["nticks"] >= 9 and r["hit"]: g[r["spec"], tuple(x for x in r["up"] if x in P)].append((r["hit"] / 1240e3, r["tick"] / r["nticks"] / 222e3, r["max"]))
for k, v in sorted(g.items()):
    if len(v) > 1: print(" ", k[0], k[1] or "nothing", len(v), *(f"{st.median(x[i] for x in v):.2f} ({min(x[i] for x in v):.2f}-{max(x[i] for x in v):.2f})" for i in (0, 1)), f"max {st.median(x[2] for x in v) / 1e3:.0f}")
