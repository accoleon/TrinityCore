"""Replays the offerings of recorded +24 parties with the uses shared out among the members (`BotGateRules::ShareOut`).

usage: PYTHONPATH=../i1903eg python3 replay.py DB RUN [--walk] [--strict]      (--walk: the measured walking speed only;
--strict: a 28 yd reach and no creature taken off the ways, the pessimistic reading)

Recorded: i1903eg's split of the seconds out of combat (offering walk + offering click), and the uses.
Replayed from the first offering chosen after the route's pulls, with the uses the party made (gathers, urns): every member stands
where the puller stood; a member walks straight yards at the measured speed; a gather takes 1 s and an urn 2.5 s; half a second
passes between two orders; the way of an errand must be clear of every living spawn (killed ones by the kill
rows; 22 yd reach, which gives every recorded approach with a cost its cost; a spawn that a recorded approach without a cost
crosses has walked off);
a spawn no member has a clear way to is walked to by the puller. An urn takes one gathered offering. `bush` counts the Berry Bush
beside the way to the first gather as gathered by then. The wait from the last urn to the gate's done row is kept as recorded."""
import collections, json, math, os, sqlite3, statistics, sys
from split import parties, classify
HERE = os.path.dirname(os.path.abspath(__file__))
GATHER = {11000478: (4297.0, -4982.3, True), 11000480: (4166.2, -4972.0, True), 11000453: (4309.0, -5178.6, False), 11000479: (4348.3, -5170.2, False),
          11000469: (4115.5, -5127.0, False), 11000492: (4124.0, -5115.1, False), 11000458: (4219.1, -5087.8, False), 11000498: (4248.1, -5169.5, False)}
URNS = {12190010: (4260.7, -5219.5), 12190011: (4259.5, -5212.9), 12190012: (4253.6, -5217.5), 12190013: (4247.2, -5221.2),
        12190014: (4244.5, -5215.7), 12190015: (4239.6, -5218.8)}
RALLY = tuple(sum(v[i] for v in URNS.values()) / 6 for i in (0, 1))
REACH = 28.0 if '--strict' in sys.argv else 22.0


def seg(a, b, p):
    dx, dy = b[0] - a[0], b[1] - a[1]; l2 = dx * dx + dy * dy
    t = max(0, min(1, ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / l2)) if l2 else 0
    return math.dist((a[0] + t * dx, a[1] + t * dy), p)


def simulate(start, gone, threats, gathers, urns, speed, bush, members=5):
    """seconds from the start to the last use; what the puller itself had to take"""
    clear = lambda a, b: all(seg(a, b, p) > REACH for p in threats)
    free_g = {k: v for k, v in GATHER.items() if k not in gone and not (bush and k == 11000478)}
    free_u = dict(URNS); have = 1 if bush else 0; got_u = 0
    pos = [start] * members; job = [None] * members; t = 0.0; last = 0.0; forced = 0      # 0 = the puller, 1 = the healer
    while (have < gathers or got_u < urns) and t < 400:
        for i, j in enumerate(job):
            if j and t >= j[0]:
                pos[i] = j[2]; job[i] = None; last = t
                if j[1] == 'g': have += 1
                else: got_u += 1
        busy_g = sum(1 for j in job if j and j[1] == 'g'); busy_u = sum(1 for j in job if j and j[1] == 'u')
        want_g = gathers - have - busy_g; want_u = min(have, urns) - got_u - busy_u
        def give(i, k, kind):
            xy = (free_g if kind == 'g' else free_u).pop(k)[:2]
            job[i] = (t + math.dist(pos[i], xy) / speed + (1.0 if kind == 'g' else 2.5) + 0.5, kind, xy)
        for rank in ([2, 3, 4], [1]):
            while True:
                best = None
                for i in rank:
                    if job[i]: continue
                    for kind, S, w in (('g', free_g, want_g), ('u', free_u, want_u)):
                        if w <= 0: continue
                        for k, v in S.items():
                            xy = v[:2]
                            if kind == 'g' and ((v[2] and math.dist(xy, pos[0]) > 60) or (i == 1 and math.dist(xy, pos[0]) > 40)): continue
                            if not clear(pos[i], xy) or not (clear(xy, RALLY) or clear(xy, pos[0])): continue
                            c = (math.dist(pos[i], xy) + math.dist(xy, RALLY), i, k, kind)
                            if best is None or c < best: best = c
                if not best: break
                give(*best[1:])
                if best[3] == 'g': want_g -= 1
                else: want_u -= 1
        if not job[0]:
            if want_u > 0 and free_u: give(0, min(free_u, key=lambda k: math.dist(free_u[k], pos[0])), 'u')
            elif want_g > 0 and free_g:
                k = min(free_g, key=lambda k: (not clear(pos[0], free_g[k][:2]), math.dist(free_g[k][:2], pos[0]))); forced += 1; give(0, k, 'g')
            else:
                d = math.dist(pos[0], RALLY)
                if d > 4: s = min(1, speed * .5 / d); pos[0] = (pos[0][0] + s * (RALLY[0] - pos[0][0]), pos[0][1] + s * (RALLY[1] - pos[0][1]))
        t += .5
    return last, forced


def main():
    db, run = sys.argv[1], int(sys.argv[2])
    c = sqlite3.connect(f'file:{db}?mode=ro', uri=True); P = parties(c, run)
    spawns = [l.rstrip('\n').split('\t') for l in open(f'{HERE}/../i1903d/spawns-2825.tsv')][1:]
    hostile = {r[0] for r in c.execute("select distinct json_extract(payload,'$.entry') from event where run_id=? and feature='pull' and type='kill'", (run,))}
    out = []; legs = []
    for sfx in sorted(P):
        r = classify(c, run, sfx, P[sfx])
        if not r: continue
        g = [(t, ty, x, y, p) for t, _, f, ty, x, y, p in r['rows'] if f == 'gate']
        route_end = next((t for t, ty, x, y, p in g if ty == 'pick' and t > 200 and any(u > t and q == 'use' and w.get('result') == 'used' for u, q, _, _, w in g)), None)
        if route_end is None: out.append((sfx, None)); continue
        x, y = next((x, y) for t, ty, x, y, p in g if t == route_end and ty == 'pick')
        for a, b in zip(g, g[1:]):      # a leg without a fight: chosen, then used
            if a[1] == 'pick' and b[1] == 'use' and b[4].get('result') == 'used' and a[4].get('yd', 0) > 60 and a[2] is not None:
                s = [k for k in r['cls'][int(a[0]):int(b[0])]]
                if s and not any(k == 'fight' for k in s): legs.append(math.dist(a[2:4], b[2:4]) / (b[0] - a[0]))
        used = {p['spawn'] for t, ty, _, _, p in g if ty == 'use' and p.get('result') == 'used'}
        ng, nu = min(6, len(used & set(GATHER))), len(used & set(URNS))
        killed = {p.get('spawn_id') for t, _, f, ty, _, _, p in r['rows'] if ty == 'kill' and t <= route_end}
        threats = [(float(s[3]), float(s[4])) for s in spawns if int(s[1]) in hostile and int(s[0]) not in killed and '8' in s[6].split(',') and int(s[1]) not in (241812,)]
        free = [((x, y), GATHER[p['spawn']][:2]) for t, ty, x, y, p in g if ty == 'pick' and p['spawn'] in GATHER and p['cost'] == 0]
        if '--strict' not in sys.argv: threats = [q for q in threats if not any(seg(a, b, q) <= REACH for a, b in free)]
        k = collections.Counter(r['cls']); rec = k['offering walk'] + k['offering click']
        lastuse = max((t for t, ty, _, _, p in g if ty == 'use' and p.get('result') == 'used' and p['spawn'] in URNS), default=None)
        done = next((t for t, ty, *_ in g if ty == 'done'), None)
        out.append((sfx, dict(rec=rec, ng=ng, nu=nu, start=(x, y), threats=threats, wake=done - lastuse if done and lastuse else 0, extra=len(used & set(GATHER)) - ng)))
    speed = statistics.median(legs) if legs else 7.0
    print(f'run {run}: walking speed on {len(legs)} legs without a fight, straight yards: median {speed:.1f} yd/s')
    if '--walk' in sys.argv: return
    print('| party | gathers | urns | recorded s out of combat | replayed s | the puller walks to | with the bush: s | saved s | saved with the bush s |\n|---' + '|---' * 8 + '|')
    tot = collections.defaultdict(list)
    for sfx, d in out:
        if d is None: print(f'| {sfx} | 0 | 0 | the offerings were not reached | | | | | |'); continue
        a, f = simulate(d['start'], set(), d['threats'], d['ng'], d['nu'], speed, False); b, _ = simulate(d['start'], set(), d['threats'], d['ng'], d['nu'], speed, True)
        a += d['wake']; b += d['wake']
        print(f"| {sfx} | {d['ng']} | {d['nu']} | {d['rec']} | {a:.0f} | {f} | {b:.0f} | {d['rec'] - a:.0f} | {d['rec'] - b:.0f} |")
        for k, v in (('rec', d['rec']), ('a', a), ('b', b)): tot[k].append(v)
    if tot['rec']:
        m = {k: statistics.mean(v) for k, v in tot.items()}
        print(f"| mean of {len(tot['rec'])} | | | {m['rec']:.0f} | {m['a']:.0f} | | {m['b']:.0f} | {m['rec'] - m['a']:.0f} | {m['rec'] - m['b']:.0f} |")


main()
