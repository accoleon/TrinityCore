#!/usr/bin/env python3
"""Item 1162 Phase B readout (read-only): phase-b.py <bots-events.sqlite> <since epoch ms> [group ...]

Per finder party entered at or after <since>: members and puller, the five Shadowfang Keep boss kills (minutes after
the run's start), deaths (Combat.death.died of a member on map 33), wipes (Group.wipe.wipe result detected), the
Travel.door.cut holds per door spawn and the longest, and the Cell Door 224816 holds.
A hold (item 1160's holds.py rule): one member's Travel.door.cut rows on one door spawn with gaps of at most 10 s form
a cluster; the hold runs from its first cut to the member's next event row at a position more than 2 yd from where
the last cut was written.
"""
import json, sqlite3, sys

BOSSES = ['Baron Ashbury', 'Baron Silverlaine', 'Commander Springvale', 'Lord Walden', 'Lord Godfrey']
db, since = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect('file:' + db + '?mode=ro', uri=True)
q = lambda s, a=(): c.execute(s, a).fetchall()
groups = sys.argv[3:] or [r[0] for r in q(
    "select distinct json_extract(payload,'$.group') from event where t>=? and feature='run' and type='enter' "
    "and json_extract(payload,'$.what')='start' order by t", (since,))]
pooled = []
for g in groups:
    start = q("select min(t), json_extract(payload,'$.puller') from event where t>=? and feature='run' and type='enter' "
              "and json_extract(payload,'$.what')='start' and json_extract(payload,'$.group')=?", (since, g))[0]
    t0, puller = start
    members = [r[0] for r in q("select distinct guid from event where t>=? and feature='run' and type='enter' and "
                               "json_extract(payload,'$.what')='member' and json_extract(payload,'$.group')=?", (since, g))]
    names = dict(q("select guid, name from bot where guid in (%s)" % ','.join(map(str, members)))) if members else {}
    end = q("select max(t) from event where t>=? and guid in (%s) and map=33" % ','.join(map(str, members)), (t0,))[0][0]
    mins = lambda t: round((t - t0) / 60000.0, 1)
    kills = {r[0]: mins(r[1]) for r in q(
        "select json_extract(payload,'$.name'), min(t) from event where t>=? and feature='pull' and type='kill' "
        "and json_extract(payload,'$.group')=? group by 1", (t0, g)) if r[0] in BOSSES}
    faction = q("select json_extract(payload,'$.faction') from event where t>=? and feature='run' and type='enter' and "
                "json_extract(payload,'$.what')='guide' and json_extract(payload,'$.group')=?", (since, g))
    mem = ','.join(map(str, members))
    deaths = q("select count(*) from event where t>=? and t<=? and feature='death' and type='died' and map=33 and guid in (%s)" % mem, (t0, end))[0][0]
    wipes = q("select count(*) from event where t>=? and feature='wipe' and type='wipe' and json_extract(payload,'$.result')='detected' "
              "and json_extract(payload,'$.group')=?", (t0, g))[0][0]
    holds = []
    rows = q("select guid, json_extract(payload,'$.door_spawn'), t from event where t>=? and t<=? and feature='door' and type='cut' "
             "and guid in (%s) order by guid, 2, t" % mem, (t0, end))
    cur = None
    spans = []
    for gu, door, t in rows:
        if cur and cur[0] == gu and cur[1] == door and t - cur[3] <= 10000:
            cur[3] = t
        else:
            if cur: spans.append(cur)
            cur = [gu, door, t, t]
    if cur: spans.append(cur)
    for gu, door, a, b in spans:
        p = q("select x, y from event where guid=? and t=? and x is not null limit 1", (gu, b))
        nxt = q("select t from event where guid=? and t>? and map=33 and ((x-?)*(x-?)+(y-?)*(y-?))>4 order by t limit 1",
                (gu, b, p[0][0], p[0][0], p[0][1], p[0][1])) if p else []
        holds.append((round(((nxt[0][0] if nxt else b) - a) / 1000.0, 1), door, names.get(gu, gu)))
    holds.sort(reverse=True)
    pooled += holds
    print(f"== {g} faction {faction[0][0] if faction else '?'} puller {puller} members {','.join(names.get(m, str(m)) for m in members)}")
    print(f"   span {mins(end)} min; bosses " + '; '.join(f"{b} {kills[b]}" if b in kills else f"{b} -" for b in BOSSES)
          + f"; all five: {'yes' if all(b in kills for b in BOSSES) else 'no'}")
    print(f"   deaths {deaths}; wipes {wipes}; door.cut clusters {len(holds)}; longest hold "
          + (f"{holds[0][0]} s door {holds[0][1]} ({holds[0][2]})" if holds else "none")
          + f"; holds over 10 s {sum(1 for h in holds if h[0] > 10)}")
    cell = [h for h in holds if h[1] == 224816]
    print(f"   Cell Door 224816 holds {len(cell)}: {[h[0] for h in cell]}")
    stair = q("select count(*), round(max(t - ?) / 60000.0, 1) from event where t>=? and t<=? and guid in (%s) and map=33 and "
              "x between -186 and -177 and y between 2180 and 2190 and z between 97 and 116" % mem, (t0, t0, end))[0]
    print(f"   rows at the spiral-stair gap (-181.5, 2185.2, z 98.6-114.7): {stair[0]} (last at minute {stair[1]})")
print(f"pooled door.cut clusters {len(pooled)}; over 10 s {sum(1 for h in pooled if h[0] > 10)}; worst "
      + (f"{max(pooled)[0]} s door {max(pooled)[1]}" if pooled else "none"))
