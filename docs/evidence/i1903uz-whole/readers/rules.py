"""rules.py ARCHIVE: the new rows of the pull, patrol_walk (takes, too_long, none), off_walk_first and walked_off, each with what followed: whether the patrol joined
later, the deaths in the next 120 s, for walked_off the seconds until the creature was drawn (a `draw` row of its spawn) or left (`defer`, `skip`, `no_join`)."""
from common import *
import collections, math
T = collections.Counter()
for k, (label, run, inst, start, end, route, level) in KEYS.items():
    patrol = [t for t, in c.execute("select cc.begin_ms from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and u.entry=245855 and cc.begin_x>4145 and cc.begin_x<4210 and cc.begin_y<-5060 and cc.begin_ms between ? and ?", (run, inst, start, end))]
    died = [t for t, _, _ in rows(k, "death", "died")]
    chain = rows(k, "pull", "chain")
    def after(t):
        return f"patrol joined at {sec(k, min(p for p in patrol if p >= t)):.0f}" if any(p >= t for p in patrol) else "no join after", sum(t <= d <= t + 120000 for d in died)
    out = []
    for t, g, p in rows(k, "pull", "patrol_walk"):
        T[f"{route[-8:]} patrol_walk {p['result']}"] += 1
        a, n = after(t)
        extra = ""
        if p["result"] == "takes":
            tank, healer = guids(k, "tank")[0], guids(k, "healer")[0]
            def pos(o, at): return c.execute("select x,y from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1", (run, o, at - 1500, at + 1500, at)).fetchone()
            far = []
            for dt in range(0, 40000, 2000):
                h = pos(tank, t + dt)
                for o in guids(k):
                    q = pos(o, t + dt)
                    if h and q and o != tank: far.append((math.dist(h, q) / 100, who(o), dt // 1000))
            m = max(far) if far else None
            extra = f" | farthest member from the tank in the 40 s after: {m[1]} {m[0]:.0f} yd at +{m[2]} s" if m else ""
        out.append((t, f"patrol_walk {p['result']} leg {p['leg']} patrol {p['spawn_id']} way {p['way_yd']:.0f} yd round {p['round_yd']:.0f} yd (+{p['round_yd'] - p['way_yd']:.0f} where a way) | {a}, {n} deaths in 120 s{extra}"))
    for t, g, p in chain:
        r = p.get("result")
        if r == "off_walk_first":
            T[f"{route[-8:]} off_walk_first"] += 1
            a, n = after(t)
            out.append((t, f"off_walk_first {p['entry']} spawn {p['spawn_id']} before {p['before']} | {a}, {n} deaths in 120 s"))
        if r == "walked_off":
            T[f"{route[-8:]} walked_off {'goes' if p['goes'] else 'waits'}"] += 1
            nx = next(((u, q["result"]) for u, _, q in chain if u > t and q.get("spawn_id") == p["spawn_id"] and q.get("result") in ("draw", "defer", "skip", "no_join")), None)
            a, n = after(t)
            out.append((t, f"walked_off {'goes' if p['goes'] else 'waits'} {p['entry']} spawn {p['spawn_id']} at {p['distance']:.0f} yd way {p['way_yd']:.0f} | " + (f"{nx[1]} after {(nx[0] - t) / 1000:.1f} s" if nx else "no later draw/defer/skip") + f" | {a}, {n} deaths in 120 s"))
        if r in ("defer", "skip", "no_join"):
            T[f"{route[-8:]} chain {r}"] += 1
            out.append((t, f"chain {r} " + " ".join(f"{x}={p[x]}" for x in ("entry", "spawn_id", "distance", "reason", "why") if x in p)))
    print(f"== {label} {route[-8:]}")
    for t, s in sorted(out): print(f"   {sec(k, t):6.1f} {s}")
print("\nALL:")
for x, n in sorted(T.items()): print("  ", x, n)
