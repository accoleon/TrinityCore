"""stretches.py ARCHIVE: per key, every stretch over 20 s without a blow between the party and a creature: the tank's walk, the seconds of each
pull.stand_reason, deaths, boss ends, passage, patrol and recovery rows inside it, and the yards the healer stands from the tank at its end."""
from common import *
import math, collections
for k, (label, run, inst, start, end, route, level) in KEYS.items():
    healer, tank = guids(k, "healer")[0], guids(k, "tank")[0]
    b = [start] + blows(k) + [end]
    print(f"== {label} {route[-8:]}")
    for a, z in zip(b, b[1:]):
        if z - a <= 20000:
            continue
        xy = c.execute("select x,y from member_sample where guid=? and t between ? and ? order by t", (tank, a, z)).fetchall()
        walk = sum(math.dist(p, q) for p, q in zip(xy, xy[1:])) / 100
        S, last = collections.Counter(), None
        for t, g, p in rows(k, "pull", "stand_reason", a - 60000, z):
            if last and t > a: S[last[1]] += (t - max(a, last[0])) / 1000
            last = (t, p.get("reason"))
        if last: S[last[1]] += (z - max(a, last[0])) / 1000
        notes = [f"{n} ended {sec(k, e):.0f} {r}" for n, e, r in c.execute("select name,ended_ms,result from encounter where run_id=? and instance_id=? and ended_ms between ? and ?", (run, inst, a - 10000, z))]
        notes += [f"death {MEMBERS[g][1]} {sec(k, t):.0f}" for t, g, _ in rows(k, "death", "died", a - 10000, z)]
        ev = collections.Counter()
        for feature, kind, key in (("pull", "patrol_pass", "result"), ("pull", "patrol_stand", "result"), ("pull", "healer_hold", "why"), ("pull", "walk_plan", "result"), ("recovery", "call", "call"),
                                   ("pull", "patrol_walk", "result"), ("gate", "use", "result"), ("gate", "errand", "use_entry"), ("rotation", "aftercare", "what"), ("rest", "start", "why"), ("retreat", "start", "why"), ("pull", "stand", "why")):
            for t, g, p in rows(k, feature, kind, a, z):
                ev[f"{feature}.{kind}:{p.get(key)}"] += 1
        hd = [c.execute("select x,y,z from member_sample where guid=? and t between ? and ? order by t desc limit 1", (g, z - 4000, z)).fetchone() for g in (healer, tank)]
        yd = f"{math.dist(*hd) / 100:.0f}" if all(hd) else "?"
        print(f"  {sec(k, a):.0f}-{sec(k, z):.0f} s ({(z - a) / 1000:.0f} s) tank walked {walk:.0f} yd, healer-tank {yd} yd | stand {', '.join(f'{x} {y:.0f}' for x, y in S.most_common(4))} | {', '.join(notes)} | {', '.join(f'{x} x{n}' if n > 1 else x for x, n in ev.most_common(8))}")
