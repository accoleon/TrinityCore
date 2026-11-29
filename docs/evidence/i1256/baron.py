"""Item 1256 acceptance over a bots-events window (read-only): baron.py <window.sqlite> <t0 ms>.
Per finder party (entered map 33 within 60 s of the first entry):
  baron     - its engage (first damage between a member and Baron Silverlaine 3887, or a Group.pull pull/add row of 3887)
              vs the group's first Guide row on step 7 (the cohesion.py rule).
  closest   - the closest any melee member (a member with a Combat.spacing.posture what=melee row, not the run's tank: the
              guid of its Group.pull.pull rows) came to the Baron's spawn (-265.87, 2293.65, 76.24), 3D, from every event row with a position the member
              wrote between the party's first pull of a Shadowy Attendant 47231 and the Baron's engage (or step 7); the core
              aggro test is 17.5 yd (14.2 aggro radius + 1.8 + 1.5 combat reaches).
  gate rows - Group.pull.melee_gate rows of the party's members (all, and those naming Baron Silverlaine) and the smallest
              bot_yd3d those name; the melee_chase move_refused rows naming the Baron."""
import sqlite3, sys, json, math, collections
W, T0 = sys.argv[1], int(sys.argv[2])
BX, BY, BZ, CORE = -265.87, 2293.65, 76.24, 17.5
c = sqlite3.connect('file:' + W + '?mode=ro', uri=True)
one = lambda sql, *a: c.execute(sql, a).fetchone()[0]
E0 = one("select min(t) from event where feature='run' and type='enter' and map=33 and t>=?", T0)
G = [r[0] for r in c.execute("select json_extract(payload,'$.group') from event where feature='run' and type='enter' and map=33 and t>=? group by 1 having min(t) <= ? order by 1", (T0, E0 + 60000))]
early = 0
closest_all = []
print(f"window {W} t0 {T0} first entry {E0}")
print("party  members                                   tank      baron engage s  step7 s  before7  melee (closest 3D yd to Baron, Attendant pulls..engage)  gate rows (Baron)  min gate bot_yd3d (Baron)  melee_chase refusals naming Baron  bosses killed")
for g in G:
    mem = [r[0] for r in c.execute("select distinct guid from event where feature='run' and type='enter' and t>=? and json_extract(payload,'$.group')=? and guid is not null", (T0, g))]
    q = ','.join(map(str, mem))
    names = {r[0]: (r[1], r[2]) for r in c.execute(f"select guid,name,class from bot where guid in ({q})")}
    E = one("select min(t) from event where feature='run' and type='enter' and t>=? and json_extract(payload,'$.group')=?", T0, g)
    END = one("select min(t) from event where feature='run' and type='end' and t>=? and json_extract(payload,'$.group')=?", T0, g) or one("select max(t) from event where json_extract(payload,'$.group')=?", g)
    tank = one("select guid from event where feature='pull' and type='pull' and json_extract(payload,'$.group')=? and t between ? and ? group by guid order by count(*) desc limit 1", g, E, END)
    bt = one(f"select min(t) from event where feature='damage' and t between {E} and {END} and guid in ({q}) and (json_extract(payload,'$.source_entry')=3887 or json_extract(payload,'$.target_entry')=3887)")
    bpull = one("select min(t) from event where feature='pull' and type in ('pull','add') and t between ? and ? and json_extract(payload,'$.group')=? and json_extract(payload,'$.entry')=3887", E, END, g)
    if bpull is not None and (bt is None or bpull < bt):
        bt = bpull
    s7 = one("select min(t) from event where subsystem='Guide' and type in ('point_z','tip','hold','done','open') and t between ? and ? and json_extract(payload,'$.group')=? and json_extract(payload,'$.step')=7", E, END, g)
    before = bt is not None and (s7 is None or bt < s7)
    early += before
    att = one("select min(t) from event where feature='pull' and type in ('pull','add') and t between ? and ? and json_extract(payload,'$.group')=? and json_extract(payload,'$.entry')=47231", E, END, g)
    stop = min(x for x in (bt, s7, END) if x is not None)
    melee = [r[0] for r in c.execute(f"select distinct guid from event where subsystem='Combat' and feature='spacing' and type='posture' and json_extract(payload,'$.what')='melee' and guid in ({q}) and t between ? and ?", (E, END)) if r[0] != tank]
    near = []
    for m in melee:
        r = c.execute("select min((x-?)*(x-?)+(y-?)*(y-?)+(z-?)*(z-?)) from event where guid=? and t between ? and ? and x is not null and map=33", (BX, BX, BY, BY, BZ, BZ, m, att or stop, stop)).fetchone()[0]
        near.append((names[m][0], None if r is None else round(math.sqrt(r), 1)))
        if r is not None:
            closest_all.append(math.sqrt(r))
    gate = c.execute(f"select count(*), sum(json_extract(payload,'$.nearest_entry')=3887), min(case when json_extract(payload,'$.nearest_entry')=3887 then json_extract(payload,'$.bot_yd3d') end) from event where type='melee_gate' and guid in ({q}) and t between ? and ?", (E, END)).fetchone()
    mr = one(f"select count(*) from event where type='move_refused' and json_extract(payload,'$.kind')='melee_chase' and json_extract(payload,'$.nearest_entry')=3887 and guid in ({q}) and t between ? and ?", E, END)
    kills = one("select count(distinct json_extract(payload,'$.name')) from event where feature='pull' and type='kill' and t between ? and ? and json_extract(payload,'$.group')=? and json_extract(payload,'$.name') in ('Baron Ashbury','Baron Silverlaine','Commander Springvale','Lord Walden','Lord Godfrey')", E, END, g)
    f = lambda t: None if t is None else round((t - E) / 1000, 1)
    print(f"{g[-2:]}     {','.join(names[m][0] for m in mem):40s}  {names.get(tank, ('?',))[0]:8s}  {f(bt)!s:14s}  {f(s7)!s:7s}  {before!s:7s}  {near}  {gate[0]} ({gate[1] or 0})  {None if gate[2] is None else round(gate[2], 1)}  {mr}  {kills}/5")
print(f"pooled: parties engaging Baron Silverlaine before step 7: {early} of {len(G)}; closest melee approach to the Baron during the Attendant pulls {round(min(closest_all), 1) if closest_all else None} yd (core aggro {CORE} yd)")
