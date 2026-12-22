"""Our keystone parties from The Hoardmonger's death to their end, on ref_rest.py's rule: stands, and the seconds out of combat
with what the party did in them.

usage: ours_rest.py DB RUN [--level N] [--party SUFFIX] [--detail]

One line per stretch of seconds in or out of combat: key seconds, the tank's walk (its event positions), the creatures killed and the
forces of the Group.pull.kill rows (per entry from the stored run 26582959), deaths. --detail adds the Group rows (pull, lead, use, boon, recovery, stuck, wipe) and the travel
links inside a gap. The last lines: seconds in combat and out of it per part (Hoardmonger -> Sentinel pull -> its death -> Nalorakk
pull -> end)."""
import argparse, collections, json, math, os, sqlite3


def _forces():
    total, count = collections.Counter(), collections.Counter()
    root = os.environ.get("WOW_ROOT", "/home/accoleon/wowmidnight")
    for e in json.load(open(f"{root}/docs/reference/mplus/den-of-nalorakk/26582959.json"))["enemies"]:
        total[e["npc_id"]] += e.get("enemy_forces_value") or 0
        count[e["npc_id"]] += e.get("count") or 1
    return {n: total[n] / count[n] for n in total}


FORCES = _forces()
A = argparse.ArgumentParser(); A.add_argument('db'); A.add_argument('run', type=int); A.add_argument('--level', type=int, default=0)
A.add_argument('--party'); A.add_argument('--detail', action='store_true'); a = A.parse_args()
c = sqlite3.connect(f'file:{a.db}?mode=ro', uri=True)
start = {}
for t, p in c.execute("select t,payload from event where run_id=? and subsystem='Group' and feature='run' and type='keystone' and payload like '%\"running\"%' order by t", (a.run,)):
    d = json.loads(p); k = (d['group'], d['instance_id'])
    if k not in start: start[k] = (t - (d.get('elapsed_ms') or 0), d['level'], d.get('holder', '')[-2:])
enc = collections.defaultdict(dict)
for i, e, o, z, r in c.execute("select instance_id,encounter_id,opened_ms,ended_ms,result from encounter where run_id=? and encounter_id in (3207,3208,3209) order by opened_ms", (a.run,)):
    if r == 'kill' or e not in enc[i]: enc[i][e] = (o, z, r)
for (group, inst), (t0, level, sfx) in start.items():
    E = enc.get(inst, {})
    if 3207 not in E or E[3207][2] != 'kill' or 3208 not in E or (a.level and level != a.level) or (a.party and sfx != a.party): continue
    mem = {g: n for g, n in c.execute("select distinct e.guid, b.name from event e join bot b using(guid) where run_id=? and subsystem='Group' and feature='run' and type='enter' and json_extract(payload,'$.group')=?", (a.run, group))}
    if not mem: continue
    q = ','.join(map(str, mem)); tank = next((g for g, n in mem.items() if n.startswith('Viadok')), None)
    lo = E[3207][1]; nal = E.get(3209)
    hi = nal[1] if nal else c.execute(f"select max(t) from event where run_id=? and guid in ({q}) and feature='damage'", (a.run,)).fetchone()[0]
    s = lambda t: (t - t0) / 1000
    n = max(1, (hi - lo) // 1000 + 1); fight = [False] * (n + 2)
    for (t,) in c.execute(f"select t from event where guid in ({q}) and t between ? and ? and subsystem='Combat' and feature='damage' and type in ('done','white','taken')", (lo, hi)):
        b = (t - lo) // 1000; fight[b] = True
        if b + 1 < len(fight): fight[b + 1] = True
    pos = c.execute("select t,x,y,z from event where guid=? and t between ? and ? and x is not null order by t", (tank, lo - 2000, hi)).fetchall()
    rows = [(t, g, f, ty, json.loads(p)) for t, g, f, ty, p in c.execute(
        f"select t,guid,feature,type,payload from event where guid in ({q}) and t between ? and ? and (subsystem in ('Group','Dungeon') or feature='navlink' or (feature='death' and type='died')) order by t,id", (lo, hi))]
    kills = [(t, p) for t, g, f, ty, p in rows if f == 'pull' and ty == 'kill']
    segs = []; b = 0
    while b < n:
        e = b
        while e < n and fight[e] == fight[b]: e += 1
        if segs and segs[-1][0] and not fight[b] and e - b <= 1 and e < n: segs[-1][2] = e
        elif segs and segs[-1][0] == fight[b]: segs[-1][2] = e
        else: segs.append([fight[b], b, e])
        b = e
    print(f"\n# run {a.run} party {sfx} +{level} instance {inst}: Hoardmonger dies {s(lo):.0f}, Sentinel {s(E[3208][0]):.0f}-{s(E[3208][1]):.0f}, "
          + (f"Nalorakk {s(nal[0]):.0f}-{s(nal[1]):.0f}" if nal else "no Nalorakk") + f", from the Hoardmonger to there {n} s, {sum(e - b for f, b, e in segs if f)} in combat")
    for f, b, e in segs:
        A_, Z = lo + b * 1000, lo + e * 1000
        P = [p for p in pos if A_ - 1000 <= p[0] <= Z + 1000]
        d = sum(m for x, y in zip(P, P[1:]) if (m := math.dist(x[1:3], y[1:3])) < 60)
        w = f"({P[0][1]:.0f},{P[0][2]:.0f})->({P[-1][1]:.0f},{P[-1][2]:.0f}) {d:.0f} yd" if P else ''
        K = [p for t, p in kills if A_ <= t < Z]
        D = [f"{mem[g][:4]} {s(t):.0f}" for t, g, x, ty, p in rows if x == 'death' and A_ <= t < Z]
        if f:
            print(f"  stand {s(A_):6.0f}-{s(Z):6.0f} {e - b:4d} s kills {len(K):2d} forces +{sum(FORCES.get(p.get('entry'), 0) for p in K):.0f} {w}  " + ', '.join(f"{v} {k}" for k, v in collections.Counter(p.get('name', p.get('entry')) for p in K).items()) + (f" DIED {D}" if D else ''))
        elif e - b >= 2:
            print(f"  gap   {s(A_):6.0f}-{s(Z):6.0f} {e - b:4d} s {w}" + (f" DIED {D}" if D else ''))
            if a.detail:
                last = None
                for t, g, x, ty, p in rows:
                    if not A_ - 1000 <= t <= Z + 1000 or (x, ty) in {('pull', 'kill'), ('pull', 'stand_pack'), ('controller', 'order'), ('follow', 'stop'), ('follow', 'follow'), ('pull', 'route_skip'), ('pull', 'capacity'), ('controller', 'defensive_hit'), ('pull', 'patrol_stand'), ('stuck', 'stuck')}: continue
                    m = (x, ty, p.get('result'), p.get('why'), g)
                    if m == last: continue
                    last = m
                    print(f"      {s(t):7.1f} {mem[g][:5]:5s} {x}.{ty} " + ' '.join(f"{k}={str(v)[:60]}" for k, v in p.items() if k not in ('group', 'instance_id', 'refused', 'boss', 'map', 'gather_radius', 'gather_living', 'healer_mana_min', 'healer_mana_min_name', 'gather_all_sight', 'gather_timed_out', 'linked_puller_pool') and v not in ('', None))[:330])
    marks = [('valley to the Sentinel pull', lo, E[3208][0]), ('Sentinel', *E[3208][:2]), ('Heart of Rage to the Nalorakk pull', E[3208][1], nal[0] if nal else hi)] + ([('Nalorakk', nal[0], nal[1])] if nal else [])
    for nm, x, y in marks:
        i, j = (x - lo) // 1000, (y - lo) // 1000
        print(f"  = {nm}: {(y - x) / 1000:.0f} s, out of combat {sum(1 for q_ in range(i, j) if not fight[q_])} s")
