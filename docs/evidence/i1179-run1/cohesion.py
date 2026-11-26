"""Item 1179 acceptance over a bots-events window (read-only): cohesion.py <window.sqlite> [radius].
Per finder party (entered map 33 within 60 s of the first entry) and pooled:
  gather  - per non-engaged pull row: worst living member distance to the tank at open, from each member's last
            event row within AGE ms (default 2000) before the pull row (the same reconstruction for every run); the row's own
            gather_worst_yd / gather_all_sight where the build writes them.
  extra   - per non-engaged pull: distinct creatures that damaged a member between this pull row and the next
            non-engaged one, first seen in that window, minus the pull's committed pack size (floor 0); and the
            build's Group.pull.add rows by link (none = joined by proximity).
  baron   - first damage between a member and Baron Silverlaine 3887 vs the group's first Guide row on step 7.
  wipes, deaths, boss kills (minutes from entry)."""
import sqlite3, sys, json, statistics, collections, math
W = sys.argv[1]
R = float(sys.argv[2]) if len(sys.argv) > 2 else 15.0
AGE = int(sys.argv[3]) if len(sys.argv) > 3 else 2000   # ms: a member's position row must be this fresh
c = sqlite3.connect('file:' + W + '?mode=ro', uri=True)
one = lambda sql, *a: c.execute(sql, a).fetchone()[0]
E0 = one("select min(t) from event where feature='run' and type='enter' and map=33")
G = [r[0] for r in c.execute("select json_extract(payload,'$.group') from event where feature='run' and type='enter' and map=33 group by 1 having min(t) <= ? order by 1", (E0 + 60000,))]
BOSSES = ['Baron Ashbury', 'Baron Silverlaine', 'Commander Springvale', 'Lord Walden', 'Lord Godfrey']
P = collections.defaultdict(list)
print(f"window {W}  first entry {E0}  radius {R}  position age {AGE} ms")
for g in G:
    mem = [r[0] for r in c.execute("select distinct guid from event where feature='run' and type='enter' and json_extract(payload,'$.group')=? and guid is not null", (g,))]
    q = ','.join(map(str, mem))
    E = one("select min(t) from event where feature='run' and type='enter' and json_extract(payload,'$.group')=?", g)
    END = one("select max(t) from event where json_extract(payload,'$.group')=?", g)
    names = {r[0]: r[1] for r in c.execute(f"select guid,name from bot where guid in ({q})")}
    pulls = c.execute("select t,guid,x,y,payload from event where feature='pull' and type='pull' and json_extract(payload,'$.group')=? and json_extract(payload,'$.result')='pulling' order by t", (g,)).fetchall()
    # members dead at t: a death row (Combat kill of a member) not followed by a resurrect - approximated by
    # 'no event row in the last 5 s or last row is a corpse/death state' -> skipped as unknown
    worst, rowworst, rowsight, unknown = [], [], [], 0
    np = [p for p in pulls if json.loads(p[4]).get('picker') != 'engaged']
    for t, tank, tx, ty, pl in np:
        d = 0.0
        for m in mem:
            if m == tank:
                continue
            r = c.execute("select x,y,t,feature,type from event where guid=? and t<=? and t>=? and x is not null order by t desc limit 1", (m, t, t - AGE)).fetchone()
            if not r:
                unknown += 1
                continue
            d = max(d, math.hypot(r[0] - tx, r[1] - ty))
        worst.append(round(d, 1))
        p = json.loads(pl)
        if 'gather_worst_yd' in p:
            rowworst.append(round(p['gather_worst_yd'], 1))
            rowsight.append(bool(p['gather_all_sight']))
    over = sum(1 for d in worst if d > R)
    # extra creatures per non-engaged pull
    dmg = c.execute(f"select t, json_extract(payload,'$.source_guid') from event where feature='damage' and type='taken' and guid in ({q}) and json_extract(payload,'$.source_guid') like 'Creature-%' and t>=? order by t", (E,)).fetchall()
    first = {}
    for t, s in dmg:
        first.setdefault(s, t)
    extra = []
    for i, (t, tank, tx, ty, pl) in enumerate(np):
        t2 = np[i + 1][0] if i + 1 < len(np) else END + 1
        n = sum(1 for s, ft in first.items() if t <= ft < t2)
        extra.append(max(0, n - json.loads(pl)['pack']))
    adds = collections.Counter(json.loads(r[0]).get('link') for r in c.execute("select payload from event where feature='pull' and type='add' and json_extract(payload,'$.group')=?", (g,)))
    addrows = c.execute("select json_extract(payload,'$.pull_n'), json_extract(payload,'$.name'), json_extract(payload,'$.link'), round(json_extract(payload,'$.tank_yd'),1), round(json_extract(payload,'$.pack_yd'),1) from event where feature='pull' and type='add' and json_extract(payload,'$.group')=? and json_extract(payload,'$.link')='none' order by t", (g,)).fetchall()
    bt = one(f"select min(t) from event where feature='damage' and guid in ({q}) and (json_extract(payload,'$.source_entry')=3887 or json_extract(payload,'$.target_entry')=3887)")
    s7 = one("select min(t) from event where subsystem='Guide' and type in ('point_z','tip','hold','done','open') and json_extract(payload,'$.group')=? and json_extract(payload,'$.step')=7", g)
    baron_early = bt is not None and (s7 is None or bt < s7)
    bp = c.execute("select json_extract(payload,'$.picker'), json_extract(payload,'$.entry') from event where feature='pull' and type='pull' and json_extract(payload,'$.result')='pulling' and json_extract(payload,'$.group')=? and t<=? order by t desc limit 1", (g, bt or 0)).fetchone()
    wipes = one("select count(*) from event where feature='wipe' and type='wipe' and json_extract(payload,'$.result')='detected' and json_extract(payload,'$.group')=?", g)
    deaths = one(f"select count(*) from event where guid in ({q}) and subsystem='Combat' and feature='kill' and t>=?", E) if False else None
    endrow = c.execute("select payload from event where feature='run' and type='end' and json_extract(payload,'$.group')=?", (g,)).fetchone()
    kills = {}
    for b in BOSSES:
        t = one("select min(t) from event where feature='pull' and type='kill' and json_extract(payload,'$.group')=? and json_extract(payload,'$.name')=?", g, b)
        kills[b] = None if t is None else round((t - E) / 60000.0, 1)
    print(f"== {g} members {','.join(names[m] for m in mem if m in names)} entry {E}")
    print(f"  gather: non-engaged pulls {len(np)} (engaged {len(pulls)-len(np)}); worst member yd at open median {statistics.median(worst) if worst else None} max {max(worst) if worst else None}; over {R:g} yd {over}; member positions unknown {unknown}")
    if rowworst:
        print(f"  gather (pull row): gather_worst_yd max {max(rowworst)} over {R:g} {sum(1 for d in rowworst if d > R)}; all_sight false {rowsight.count(False)} of {len(rowsight)}")
    print(f"  extra creatures per non-engaged pull: {extra} total {sum(extra)} pulls>0 {sum(1 for e in extra if e)}")
    print(f"  Group.pull.add rows by link: {dict(adds)}; proximity adds (link none): {addrows}")
    print(f"  baron: first damage {None if bt is None else round((bt-E)/1000,1)} s, step 7 entered {None if s7 is None else round((s7-E)/1000,1)} s, before step 7: {baron_early}, pull at that time {bp}")
    er = json.loads(endrow[0]) if endrow else {}
    print(f"  wipes detected {wipes}; run end ended_by {er.get('ended_by')} deaths {er.get('deaths')} pulls {er.get('pulls')} wipes {er.get('wipes')}")
    print(f"  boss kills (min from entry): {kills}")
    P['worst'] += worst; P['over'].append(over); P['extra'] += extra; P['baron'].append(baron_early); P['wipes'].append(wipes)
    P['addnone'].append(adds.get('none', 0)); P['rowsightfalse'].append(rowsight.count(False)); P['rowover'].append(sum(1 for d in rowworst if d > R))
print("== pooled")
print(f"  non-engaged pulls {len(P['worst'])}; worst member yd median {statistics.median(P['worst']) if P['worst'] else None} max {max(P['worst']) if P['worst'] else None}; pulls over {R:g} yd {sum(P['over'])}")
print(f"  pull-row gather over radius {sum(P['rowover'])}, pull-row all_sight false {sum(P['rowsightfalse'])}")
print(f"  extra creatures total {sum(P['extra'])} in {sum(1 for e in P['extra'] if e)} pulls; Group.pull.add link=none {sum(P['addnone'])}")
print(f"  parties engaging Baron Silverlaine before step 7: {sum(P['baron'])} of {len(G)}; wipes {sum(P['wipes'])}")
