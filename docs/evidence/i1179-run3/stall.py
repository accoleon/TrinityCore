"""Item 1179 check 6 over a bots-events window (read-only): stall.py <window.sqlite> <t0 ms> [groups,comma].
Per finder party: Group.pull.move_refused / open_refused rows (and the refusals they count) by role and kind;
the party's combat intervals (any member's Combat.damage row, gaps under 5 s merged); per member, every stretch of
more than 15 s inside such an interval with no damage done or taken by it (strict) and with no damage or heal done
(heals counted: a healer that heals is not standing); the party's guide cursor (the highest step a Guide.step
open/point_z/done row named), every cursor step held over 180 s listed (the last one up to the run's end)."""
import sqlite3, sys, json, collections
c = sqlite3.connect('file:' + sys.argv[1] + '?mode=ro', uri=True)
T0 = int(sys.argv[2])
one = lambda sql, *a: c.execute(sql, a).fetchone()[0]
E0 = one("select min(t) from event where feature='run' and type='enter' and map=33 and t>=?", T0)
G = sys.argv[3].split(',') if len(sys.argv) > 3 else [r[0] for r in c.execute("select json_extract(payload,'$.group') from event where feature='run' and type='enter' and map=33 and t>=? group by 1 having min(t) <= ? order by 1", (T0, E0 + 60000))]
pool = collections.Counter()
for g in G:
    mem = [r[0] for r in c.execute("select distinct guid from event where feature='run' and type='enter' and t>=? and json_extract(payload,'$.group')=? and guid is not null", (T0, g))]
    q = ','.join(map(str, mem))
    names = {r[0]: (r[1], r[2]) for r in c.execute(f"select guid,name,class from bot where guid in ({q})")}
    E = one("select min(t) from event where feature='run' and type='enter' and t>=? and json_extract(payload,'$.group')=?", T0, g)
    END = one("select min(t) from event where feature='run' and type='end' and t>=? and json_extract(payload,'$.group')=?", T0, g) or one("select max(t) from event")
    print(f"== {g} {','.join(names[m][0] for m in mem)}")
    for typ in ('move_refused', 'open_refused'):
        cnt = collections.Counter(); ref = collections.Counter()
        for (p,) in c.execute("select payload from event where feature='pull' and type=? and t between ? and ? and json_extract(payload,'$.group')=?", (typ, E, END, g)):
            p = json.loads(p); k = (p.get('role'), p.get('kind') or p.get('what'))
            cnt[k] += 1; ref[k] += p.get('refused', 1)
            pool[(typ,) + k] += p.get('refused', 1)
        print(f"  {typ}: " + ', '.join(f"{r}/{k} rows {cnt[(r, k)]} refusals {ref[(r, k)]}" for r, k in sorted(cnt, key=str)))
    dmg = c.execute(f"select t, guid from event where subsystem='Combat' and feature='damage' and guid in ({q}) and t between ? and ? order by t", (E, END)).fetchall()
    heal = c.execute(f"select t, guid from event where subsystem='Combat' and feature='heal' and type='done' and guid in ({q}) and t between ? and ? order by t", (E, END)).fetchall()
    iv = []
    for t, _ in dmg:
        if iv and t - iv[-1][1] < 5000:
            iv[-1][1] = t
        else:
            iv.append([t, t])
    def stalls(rows):
        out = []
        by = collections.defaultdict(list)
        for t, gd in rows:
            by[gd].append(t)
        for a, b in iv:
            if b - a < 15000:
                continue
            for m in mem:
                ts = [a] + [t for t in by[m] if a <= t <= b] + [b]
                for x, y in zip(ts, ts[1:]):
                    if y - x > 15000:
                        out.append((names[m][0], names[m][1], round((x - E) / 1000, 1), round((y - x) / 1000, 1)))
        return out
    s1 = stalls(dmg); s2 = stalls(sorted(dmg + heal))
    print(f"  combat intervals {len(iv)}; stalls >15 s (no damage) {len(s1)}: {s1}")
    print(f"  stalls >15 s (no damage, no heal) {len(s2)}: {s2}")
    steps = c.execute("select t, json_extract(payload,'$.step') from event where subsystem='Guide' and feature='step' and type in ('open','point_z','done') and t between ? and ? and json_extract(payload,'$.group')=? and json_extract(payload,'$.step') >= 0 order by t", (E, END, g)).fetchall()
    # The party's guide cursor: the highest step an open/point_z/done row has named so far; a stall is the time
    # between two raises of it (and from the last raise to the run's end).
    raises, top = [], -1
    for t, st in steps:
        if st > top:
            top = st
            raises.append((st, t))
    longs = []
    for i, (st, t) in enumerate(raises):
        nxt = raises[i + 1][1] if i + 1 < len(raises) else END
        if nxt - t > 180000:
            longs.append((st, round((t - E) / 1000, 1), round((nxt - t) / 1000, 1)))
    print(f"  steps over 180 s: {longs}")
    pool['stall'] += len(s1); pool['stall_heal'] += len(s2); pool['longstep'] += len(longs)
print("== pooled", dict(pool))
