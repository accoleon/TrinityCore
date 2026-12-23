"""Every offering and gate use: who, whether the tank drew a gather then, who fought, how long the member was away, the lowest health meanwhile."""
from lib import *
import math
for P in parties():
    R = [(t, g, ty, x) for t, g, ty, x in P.db.kind_rows("Group", "gate", ("use", "errand", "open", "met", "done", "short", "walk", "end", "begin"), P.start, P.last, 3) + P.db.kind_rows("Group", "boon", ("pick", "use", "skip", "wait"), P.start, P.last, 3) if x.get("instance_id") == P.instance]
    C = []; b = None
    for t, g, d in P.chain:
        if g != P.tank(): continue
        if d["result"] == "begin": b = t
        elif d["result"] in ("stand", "collapsed", "abandoned", "ended", "end") and b: C.append((b, t)); b = None
    print("==", P.suffix, P.level)
    for t, g, ty, x in sorted(R, key=lambda y: y[0]):
        if ty in ("open", "wait"): continue
        role = P.members.get(g, {}).get("role"); dr = any(a <= t <= b for a, b in C)
        lo = P.db.q(f"select min(json_extract(payload,'$.now_pct')) from event where guid=? and t between ? and ? and type='projection'", our_healer(P), t - 5000, t + 5000)[0][0]
        print(f"   {(t-P.start)/1e3:6.0f} {ty:6} {P.members.get(g,{}).get('spec','?')[:16]:16} {role} {'DRAWING' if dr else ''} low {lo if lo is None else round(lo)} ", {k: v for k, v in x.items() if k not in ('group','instance_id','costs','instance')} if ty != 'x' else '')
print("== a use while the tank draws: the draw's stand after it, the health the tank and the others lose until 10 s after the stand, by who used it")
for P in parties():
    C = []; b = None
    for t, g, d in P.chain:
        if g != P.tank(): continue
        if d["result"] == "begin": b = t
        elif d["result"] == "stand" and b: C.append((b, t)); b = None
    low = {}
    for a, s in C:
        U = [(t, g, x) for t, g, ty, x in P.db.kind_rows("Group", "gate", ("use",), a, s, 3) + P.db.kind_rows("Group", "boon", ("use",), a, s, 3) if x.get("instance_id") == P.instance]
        mn = {}
        for g in P.members:
            v = [100 * x["hp"] / x["max_hp"] for t, _, x in kinds(P, g, "damage", "taken", s - 3000, s + 10000)]
            mn[P.members[g]["role"]] = min([mn.get(P.members[g]["role"], 100)] + v)
        died = sum(s - 5000 <= t <= s + 12000 for v in P.deaths.values() for t in v)
        low.setdefault(bool(U), []).append((s - a, mn.get("tank"), mn.get("dps"), died))
        for t, g, x in U: print("  ", P.suffix, round((t - P.start) / 1e3), P.members.get(g, {}).get("role"), x.get("use_entry"), f"stand {(s-t)/1e3:.0f} s later", {k: round(v) for k, v in mn.items()}, "deaths", died)
    print(P.suffix, {("with a use" if k else "without"): (len(v), "draw s", round(st.median(z[0] for z in v) / 1e3, 1), "tank low", round(st.median(z[1] for z in v)), "dps low", round(st.median(z[2] for z in v)), "deaths", sum(z[3] for z in v)) for k, v in low.items()})
