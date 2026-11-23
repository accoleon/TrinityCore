"""Item 1160 run 11 acceptance over a bots-events window (read-only): acceptance.py <window.sqlite>.
Criteria (a)-(e) per finder party and pooled, then the extra counts the run reports. Reuses the baseline scripts
(stacks/evidence-archive-2026-11-21/docs/evidence/i1160-baseline: per-pull.sh, combat.py) for (c) per-pull and (d)."""
import sqlite3, sys, json, statistics, subprocess, collections
W = sys.argv[1]
BASE = '/home/accoleon/wowmidnight/stacks/evidence-archive-2026-11-21/docs/evidence/i1160-baseline'
c = sqlite3.connect('file:' + W + '?mode=ro', uri=True)
# The staged finder parties: the groups whose first entry lies within 60 s of the first entry (a later re-queue of a
# finished member forms a new group, which is not one of the staged five).
_E0 = c.execute("select min(t) from event where feature='run' and type='enter' and map=33").fetchone()[0]
G = [r[0] for r in c.execute("select json_extract(payload,'$.group') from event where feature='run' and type='enter' and map=33 group by 1 having min(t) <= ? order by 1", (_E0 + 60000,))]
BOSSES = ['Baron Ashbury', 'Baron Silverlaine', 'Commander Springvale', 'Lord Walden', 'Lord Godfrey']
SEAM_LINK = 10
one = lambda sql, *a: c.execute(sql, a).fetchone()[0]
pooled = []
for g in G:
    mem = [r[0] for r in c.execute("select distinct guid from event where feature='run' and type='enter' and json_extract(payload,'$.group')=? and guid is not null", (g,))]
    q = ','.join(map(str, mem))
    E = one("select min(t) from event where feature='run' and type='enter' and json_extract(payload,'$.group')=?", g)
    kills = {}
    for b in BOSSES:
        t = one("select min(t) from event where feature='pull' and type='kill' and json_extract(payload,'$.group')=? and json_extract(payload,'$.name')=?", g, b)
        kills[b] = None if t is None else round((t - E) / 60000.0, 1)
    K = one("select min(t) from event where feature='pull' and type='kill' and json_extract(payload,'$.group')=? and json_extract(payload,'$.name')='Baron Ashbury'", g) or 10 ** 15
    names = ','.join(r[0] for r in c.execute(f"select name from bot where guid in ({q}) order by name"))
    print(f"== {g} members {names} entry {E}")
    print("  (a) boss kills, minutes from entry:", kills)
    yb = c.execute(f"select count(*), max(y) from event where guid in ({q}) and map=33 and y>2163 and t>=? and t<?", (E, K)).fetchone()
    at = one(f"select count(*) from event where guid in ({q}) and feature='navlink' and type='areatrigger' and json_extract(payload,'$.trigger')=5572 and json_extract(payload,'$.what')='enter' and t>=? and t<?", E, K)
    print(f"  (b) before Ashbury: member rows at y > 2163 {yb[0]} (max y {yb[1]}), areatrigger 5572 enter {at}")
    packs = [r[0] for r in c.execute("select json_extract(payload,'$.pack') from event where feature='pull' and type='pull' and json_extract(payload,'$.result')='pulling' and json_extract(payload,'$.group')=? and t>=? and t<? order by t", (g, E, K))]
    out = subprocess.run(['bash', BASE + '/per-pull.sh', W, g], capture_output=True, text=True).stdout.strip()
    pp = [int(x) for x in out.split(',') if x != '']
    pooled += pp
    print(f"  (c) before Ashbury: packs {packs} max {max(packs) if packs else None} | per-pull creatures {pp} median {statistics.median(pp) if pp else None} worst {max(pp) if pp else None}")
    d = subprocess.run(['python3', '-I', BASE + '/combat.py', W, g], capture_output=True, text=True).stdout.rstrip()
    print("  (d)", d.replace('\n', '\n      '))
    rows = c.execute(f"select guid,t from event where guid in ({q}) and feature='door' and type='cut' and json_extract(payload,'$.door_spawn')=224816 and t>=? order by guid,t", (E,)).fetchall()
    spans, cur = [], None
    for gu, t in rows:
        if cur and cur[0] == gu and t - cur[2] <= 10000:
            cur[2] = t
        else:
            if cur:
                spans.append(cur)
            cur = [gu, t, t]
    if cur:
        spans.append(cur)
    holds = []
    for gu, a, b in spans:
        p = c.execute("select x,y from event where guid=? and t=? limit 1", (gu, b)).fetchone()
        nxt = c.execute("select t from event where guid=? and t>? and map=33 and ((x-?)*(x-?)+(y-?)*(y-?))>4 order by t limit 1", (gu, b, p[0], p[0], p[1], p[1])).fetchone()
        holds.append(round(((nxt[0] if nxt else b) - a) / 1000.0, 1))
    print(f"  (e) Cell Door 224816 hold s {sorted(holds)} max {max(holds) if holds else None}")
    nl = collections.Counter((r[0], r[1]) for r in c.execute(f"select json_extract(payload,'$.via'), json_extract(payload,'$.result') from event where guid in ({q}) and feature='navlink' and type='cross' and json_extract(payload,'$.link')=? and t>=?", (SEAM_LINK, E)))
    print(f"  seam link {SEAM_LINK} Travel.navlink.cross (via, result): {dict(nl)}")
    xb = c.execute(f"select b.name, json_extract(e.payload,'$.result'), count(*) from event e join bot b on b.guid=e.guid where e.guid in ({q}) and e.feature='navlink' and e.type='cross' and json_extract(e.payload,'$.link')=? and e.t>=? group by 1,2 order by 1,2", (SEAM_LINK, E)).fetchall()
    print(f"  link {SEAM_LINK} cross rows by member: {xb}")
    # (f) the longest stay within 4 yd of each spot: consecutive member rows there with no gap over 10 s.
    for label, (sx, sy, sz) in (('loft', (-134.4, 2182.8, 113.1)), ('mouth A', (-120.35, 2174.59, 112.69)), ('mouth B', (-104.80, 2168.37, 105.16))):
        worst = (0.0, None)
        for gu in mem:
            rows = [r[0] for r in c.execute("select t from event where guid=? and map=33 and t>=? and (x-?)*(x-?)+(y-?)*(y-?)+(z-?)*(z-?) < 16 order by t", (gu, E, sx, sx, sy, sy, sz, sz))]
            a = p = None
            for t in rows:
                if a is None or t - p > 10000:
                    a = t
                p = t
                if (p - a) / 1000.0 > worst[0]:
                    worst = ((p - a) / 1000.0, gu)
        nm = one("select name from bot where guid=?", worst[1]) if worst[1] else None
        print(f"  (f) longest stay within 4 yd of {label} ({sx}, {sy}, {sz}): {worst[0]:.1f} s ({nm})")
    sa = c.execute(f"select json_extract(payload,'$.phase'), count(*) from event where guid in ({q}) and feature='spacing' and type='step_aside' and t>=? group by 1", (E,)).fetchall()
    print(f"  Combat.spacing.step_aside rows by phase: {dict(sa)}")
    sb = one(f"select count(*) from event where guid in ({q}) and feature='spacing' and type='step_back' and json_extract(payload,'$.ledge_refused') > 0 and t>=?", E)
    print(f"  Combat.spacing.step_back rows with ledge_refused > 0: {sb}")
    isl = c.execute(f"select count(*), count(distinct guid) from event where guid in ({q}) and map=33 and x between -219 and -208 and y between 2133 and 2139 and z > 93 and t>=?", (E,)).fetchone()
    print(f"  island box rows (x -219..-208, y 2133..2139, z > 93): rows {isl[0]} bots {isl[1]}")
    wr = [one(f"select count(*) from event where guid in ({q}) and feature='steer' and type='walk_reject' and t>=? and abs(json_extract(payload,'$.at_x')-?)<3 and abs(json_extract(payload,'$.at_y')-?)<3", E, x, y) for x, y in ((-176.3, 2179.1), (-233.6, 2218.6))]
    wra = one(f"select count(*) from event where guid in ({q}) and feature='steer' and type='walk_reject' and t>=?", E)
    print(f"  walk_reject within 3 yd of (-176.3, 2179.1) {wr[0]}, of (-233.6, 2218.6) {wr[1]}, anywhere {wra}")
    st = c.execute(f"select count(*), count(distinct guid), round((max(t)-min(t))/1000.0,1) from event where guid in ({q}) and map=33 and abs(x+134.4)<4 and abs(y-2182.8)<4 and abs(z-113.1)<4 and t>=?", (E,)).fetchone()
    stw = one(f"select count(*) from event where guid in ({q}) and feature='wedge' and json_extract(payload,'$.classification')='stranded_member' and t>=?", E)
    print(f"  near (-134.4, 2182.8, 113.1) within 4 yd: rows {st[0]} bots {st[1]} span s {st[2]} | stranded_member wedge rows {stw}")
    ends = list(c.execute("select json_extract(payload,'$.ended_by'), round((t-?)/60000.0,1) from event where feature='run' and type='end' and json_extract(payload,'$.group')=?", (E, g)))
    print(f"  run end {ends}")
print(f"== pooled per-pull before Ashbury: n {len(pooled)} median {statistics.median(pooled) if pooled else None} worst {max(pooled) if pooled else None}")
# Lifts: Movement.snap.lift rows above the spline (the floor stay of GroundSnapZ is snapped <= current + SURFACE_EPS_YD),
# Movement.z.jump rows.
T0 = one("select min(t) from event where feature='run' and type='enter'")
T1 = one("select max(t) from event")
mins = (T1 - T0) / 60000.0
for f, ty in (('snap', 'lift'), ('z', 'jump')):
    n = one("select count(*) from event where subsystem='Movement' and feature=? and type=? and t>=?", f, ty, T0)
    print(f"Movement.{f}.{ty} rows {n} over {mins:.1f} min = {n / mins:.1f}/min")
climb = c.execute("select count(*), count(distinct guid) from event where subsystem='Movement' and feature='snap' and type='lift' and t>=? and json_extract(payload,'$.snapped_z') > json_extract(payload,'$.spline_z') + 1.5 + 0.001 and json_extract(payload,'$.snapped_z') > json_extract(payload,'$.current_z') + 0.05 + 0.001", (T0,)).fetchone()
print(f"snap.lift rows where the snapped z rose above both spline + 1.5 and current + 0.05 (the rule's bound broken): rows {climb[0]} bots {climb[1]}")
print("snap.lift rows with lift > 2.5 (bot z above its spline by more than 2.5 yd), by rounded spot:")
for r in c.execute("select round(x,0), round(y,0), count(*), count(distinct guid), round(max(json_extract(payload,'$.lift')),2), round(max(json_extract(payload,'$.snapped_z')-json_extract(payload,'$.floor_z')),2), round(max(json_extract(payload,'$.snapped_z')-json_extract(payload,'$.current_z')),3), round(min(json_extract(payload,'$.snapped_z')),2), round(max(json_extract(payload,'$.snapped_z')),2) from event where subsystem='Movement' and feature='snap' and type='lift' and t>=? and json_extract(payload,'$.lift') > 2.5 group by 1,2 order by 3 desc", (T0,)):
    print("  at (%s, %s) rows %d bots %d max lift %s max above floor_z %s max rise over current %s snapped z %s..%s" % r)
print("z.jump rows by rounded spot (top 15):")
for r in c.execute("select round(x,0), round(y,0), count(*), count(distinct guid), round(min(z),2), round(max(z),2) from event where subsystem='Movement' and feature='z' and type='jump' and t>=? group by 1,2 order by 3 desc limit 15", (T0,)):
    print("  at (%s, %s) rows %d bots %d z %s..%s" % r)
print("z.jump rows with dz > 2.5 (up), by rounded spot:")
for r in c.execute("select round(x,0), round(y,0), count(*), count(distinct guid), round(max(json_extract(payload,'$.dz')),2), round(min(z),2), round(max(z),2), group_concat(distinct json_extract(payload,'$.falling')) from event where subsystem='Movement' and feature='z' and type='jump' and t>=? and json_extract(payload,'$.dz') > 2.5 group by 1,2 order by 3 desc", (T0,)):
    print("  at (%s, %s) rows %d bots %d max dz %s z %s..%s falling %s" % r)
