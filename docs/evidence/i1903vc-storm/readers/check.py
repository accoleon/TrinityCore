"""check.py ARCHIVE [LABEL_PREFIX]: per key the snow field (its first gather's first blow to the Frigid Maulers' first blow), the ridge (from there to Sentinel of Winter's
pull) and both together; the passage out of the snow field, draws that end by `timeout`, stretches over 20 s without a blow (with the yards the tank went), deaths and wipes;
then the medians per route."""
from common import *
import math, statistics as S
pre = sys.argv[2] if len(sys.argv) > 2 else ""
tot = {}
for k, (label, run, inst, start, end) in KEYS.items():
    if not guids(k): continue
    name = MEMBERS[guids(k)[0]][1]
    if pre and not name[-len(label) - 1:].startswith(pre): continue
    first = {}
    for t, g, p in rows(k, "pull", "engaged"):
        if p.get("spawn_id"): first.setdefault(p["spawn_id"], sec(k, t))
    a = first.get(12195031)
    maul = [first[s] for s in (12195071, 12195072) if s in first]
    if a is None or not maul: print(f"{label}: gather {a} Maulers {maul}: not finished"); continue
    r = min(maul)
    op = [sec(k, t) for t, in c.execute("select begin_ms from creature_combat x join unit u on u.id=x.unit where x.run_id=? and x.instance_id=? and u.name='Sentinel of Winter' order by 1", (run, inst))]
    z = next((t for t in op if t > r), None)
    route = ROUTE[k]
    stop = z if z else sec(k, end)
    tank = guids(k, 250)[0]
    b = [x for x in (sec(k, t) for t in blows(k)) if a <= x <= stop]
    quiet = []
    for p, q in zip(b, b[1:]):
        if q - p > 20:
            xy = c.execute("select x,y from member_sample where guid=? and t between ? and ? order by t", (tank, start + int(p * 1000), start + int(q * 1000))).fetchall()
            quiet.append(f"{p:.0f}-{q:.0f} ({sum(math.dist(u, v) for u, v in zip(xy, xy[1:])) / 100:.0f} yd)")
    outs = [f"{sec(k, t):.0f} chain {p.get('chain')} s {p.get('seconds', 0):.0f}" for t, g, p in rows(k, "pull", "chain") if p.get("result") == "timeout"]
    ps = [f"{p.get('result')}/{p.get('means')} awake {p.get('awake', 0)} at {sec(k, t):.0f}" for t, g, p in rows(k, "passage", "result") if a < sec(k, t) < stop]
    died = [f"{MEMBERS[g][2]} {sec(k, t):.0f}" for t, g, p in rows(k, "death", "died") if sec(k, t) <= stop]
    awake = [s for s in (12195062, 12195063, 12195064, 12195066, 12195067, 12195068, 12195069, 12195070) if s in first]
    print(f"{label} {route:12} gather {a:.0f} Maulers {r:.0f} boss {z if z is None else round(z)} | snow field {r - a:.0f} ridge {'-' if z is None else round(z - r)} sum {'-' if z is None else round(z - a)} | passage {ps} | woken {awake} | timeouts {outs} | quiet {quiet} | deaths {died}")
    tot.setdefault(route, []).append((r - a, z and z - r, z and z - a, len(died), len(outs), len(quiet)))
for route, v in tot.items():
    m = lambda i: S.median([x[i] for x in v if x[i] is not None] or [float("nan")])
    print(f"{route}: {len(v)} keys, median snow field {m(0):.0f} (max {max(x[0] for x in v):.0f}), ridge {m(1):.0f}, sum {m(2):.0f}; keys with a death {sum(x[3] > 0 for x in v)}, deaths {sum(x[3] for x in v)}, timeouts {sum(x[4] for x in v)}, quiet stretches {sum(x[5] for x in v)}")
