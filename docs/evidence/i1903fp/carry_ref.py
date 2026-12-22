"""carry_ref.py: The Hoardmonger's pull with a carried pack: each member's yards to the boss's spot and to the tank from -10 to +8 s of the pull, and the casts from -8 to +10 s,
references +21 to +25; ours (runs of the carried pulls: i1903dj 8, 9) from the event rows. The boss's spot (4243, -5250)."""
import math, sqlite3
from standlib import *
SPN = mpc.Spells(); B = (4243, -5250); T = (-10, -7, -5, -3, -1, 0, 1, 2, 3, 5, 8)
def line(p, tk):
    o = []
    for t in T:
        a = min(p, key=lambda x: abs(x[0] - t), default=None); b = min(tk, key=lambda x: abs(x[0] - t), default=None)
        o.append(f"{t}:{math.dist(a[1:3], B):.0f}/{math.dist(a[1:3], b[1:3]):.0f}" if a and b and abs(a[0] - t) < 1.6 and abs(b[0] - t) < 1.6 else f"{t}:-")
    return " ".join(o)
if __name__ == "__main__":
    for sel in REFS:
        r = mpc.resolve_ref(sel, mpc.WclCache(L.RT / "cache" / "warcraftlogs")); s = L.ref(sel); S = s.hi; pl = r.players(); pos = r.positions(); tk = [(x[0] - S, x[1], x[2]) for x in pos.get(f"{r.by_role('tank')[0]}.0", [])]
        print(f"{L.REFS[sel]} pull at {S:.0f} s (yards to the boss's spot / to the tank)")
        c = mpc.ref_player_casts(r, S - 8, S + 10, 100)
        for a, p in pl.items():
            print(f"  {p['spec']:22s}" + line([(x[0] - S, x[1], x[2]) for x in pos.get(f"{a}.0", []) if -13 < x[0] - S < 11], tk) + "\n      " + " ".join(f"{x[0] - S:.1f} {SPN.name(x[1])};" for x in c.get(a, []) if SPN.name(x[1])))
    o = mpc.Ours("/tmp/fp/dj.sqlite:8,9"); n = 0
    D = defaultdict(list)
    for t, p, run in o.con.execute("select t,payload,run_id from event where run_id in (8,9) and feature='pull' and type='carry' and json_extract(payload,'$.result')='boss_pulled'").fetchall():
        g = json.loads(p)["group"]; mem = [x for (x,) in o.con.execute("select distinct guid from event where run_id=? and feature='run' and type='enter' and json_extract(payload,'$.group')=?", (run, g)) if x]
        for m in mem:
            sp = mpc.SPEC_NAMES.get(o.spec_of(m, t)); q = [((u - t) / 1000, math.dist((x, y), B)) for u, x, y in o.con.execute("select t,x,y from event where guid=? and t between ? and ? and x is not null", (m, t - 12000, t + 10000))]
            for k in T:
                b = min(q, key=lambda x: abs(x[0] - k), default=None)
                if b and abs(b[0] - k) < 1.6: D[sp, k].append(b[1])
        n += 1
    print(f"ours, {n} carried pulls: median yards to the boss's spot")
    for sp in SPECS + ("Shaman-Restoration",): print(f"  {sp:22s}" + " ".join(f"{k}:{sorted(D[sp, k])[len(D[sp, k]) // 2]:.0f}" if D[sp, k] else f"{k}:-" for k in T))
