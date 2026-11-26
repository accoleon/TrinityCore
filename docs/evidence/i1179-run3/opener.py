"""Item 1179 check 4 over a bots-events window (read-only): opener.py <window.sqlite> <t0 ms> [groups,comma].
Per finder party: for each creature a party member (or its pet: damage.done rows carry `source`) damaged or was
damaged by, the first such row. Counted ("non-tank opener") when that first row is a non-tank's damage.done and no
party member dealt or took damage in the 5 s before it (the party was not fighting: no tank opener, no pack fight).
A first hit on a creature some member's melee posture geometry row showed on a party member (its victim) in the
15 s before, or whose entry a member's assist pick named as hitting or attacking a member in the 5 s before, is
"already on a party member"; one of several creatures hit in the same ms by one source is "area
splash". "in_fight" lists the other non-tank first hits (the party was fighting, the creature had not touched it yet).
Also the run's Group.pull.open_refused rows (only-the-tank-opens refusals) by role and kind."""
import sqlite3, sys, json, collections
c = sqlite3.connect('file:' + sys.argv[1] + '?mode=ro', uri=True)
one = lambda sql, *a: c.execute(sql, a).fetchone()[0]
T0 = int(sys.argv[2])
E0 = one("select min(t) from event where feature='run' and type='enter' and map=33 and t>=?", T0)
G = sys.argv[3].split(',') if len(sys.argv) > 3 else [r[0] for r in c.execute("select json_extract(payload,'$.group') from event where feature='run' and type='enter' and map=33 and t>=? group by 1 having min(t) <= ? order by 1", (T0, E0 + 60000))]
tot = collections.Counter()
for g in G:
    mem = [r[0] for r in c.execute("select distinct guid from event where feature='run' and type='enter' and t>=? and json_extract(payload,'$.group')=? and guid is not null", (T0, g))]
    q = ','.join(map(str, mem))
    E = one("select min(t) from event where feature='run' and type='enter' and t>=? and json_extract(payload,'$.group')=?", T0, g)
    END = one("select min(t) from event where feature='run' and type='end' and t>=? and json_extract(payload,'$.group')=?", T0, g) or one("select max(t) from event")
    names = {r[0]: (r[1], r[2]) for r in c.execute(f"select guid,name,class from bot where guid in ({q})")}
    tanks = {r[0] for r in c.execute("select distinct guid from event where feature='pull' and type='pull' and t between ? and ? and json_extract(payload,'$.result')='pulling' and json_extract(payload,'$.group')=?", (E, END, g))}
    rows = c.execute(f"select t, guid, type, case when type='done' then json_extract(payload,'$.target_guid') else json_extract(payload,'$.source_guid') end, case when type='done' then json_extract(payload,'$.target') else json_extract(payload,'$.source') end, json_extract(payload,'$.source') from event where subsystem='Combat' and feature='damage' and guid in ({q}) and t between ? and ? order by t", (E, END)).fetchall()
    first, last_any = {}, None
    opened, infight, onparty, splash = [], [], [], []
    times = [r[0] for r in rows]
    # Every party member's melee posture geometry row names its target's low guid and that target's victim: a
    # creature whose victim was a party member before the hit was already fighting the party (it aggroed on the tank
    # walking in, or by proximity, before any damage row).
    pnames = {n for n, _ in names.values()}
    geo = collections.defaultdict(list)
    for t, tg, vic in c.execute(f"select t, json_extract(payload,'$.target_guid'), json_extract(payload,'$.victim') from event where subsystem='Combat' and feature='spacing' and type='posture' and json_extract(payload,'$.what')='geometry' and guid in ({q}) and t between ? and ?", (E, END)):
        if vic in pnames:
            geo[int(tg)].append(t)
    # A member's assist pick on the creature's entry whose reason is the creature attacking a member ("it is hitting
    # the tank", "it is attacking ...") is the same fact for a creature no melee member stood at.
    onrow = collections.defaultdict(list)
    for t, ent, why in c.execute(f"select t, json_extract(payload,'$.entry'), json_extract(payload,'$.reason') from event where subsystem='Combat' and feature='target' and type='assist' and json_extract(payload,'$.what')='attack' and guid in ({q}) and t between ? and ?", (E, END)):
        if why and ('hitting' in why or 'attacking' in why):
            onrow[ent].append(t)
    hitat = collections.defaultdict(set)
    for t, guid, typ, cg, cname, src in rows:
        if typ == 'done' and cg and cg.startswith('Creature-'):
            hitat[(t, guid, src)].add(cg)
    import bisect
    for t, guid, typ, cg, cname, src in rows:
        if not cg or not cg.startswith('Creature-') or cg in first:
            continue
        first[cg] = t
        if typ != 'done' or guid in tanks:
            continue
        i = bisect.bisect_left(times, t - 5000)
        fighting = any(times[j] < t for j in range(i, len(times)) if times[j] < t)
        low = int(cg.rsplit('-', 1)[1], 16)
        entry = int(cg.split('-')[5])
        victimParty = any(t - 15000 <= gt <= t for gt in geo.get(low, ())) or any(t - 5000 <= at <= t for at in onrow.get(entry, ()))
        rec = (round((t - E) / 1000, 1), names[guid][0], names[guid][1], src or '-', cname)
        if fighting:
            infight.append(rec)
        elif victimParty:
            onparty.append(rec)
        elif len(hitat[(t, guid, src)]) > 1:
            splash.append(rec)
        else:
            opened.append(rec)
    ref = collections.Counter((json.loads(p).get('role'), json.loads(p).get('kind')) for (p,) in c.execute("select payload from event where feature='pull' and type='open_refused' and t between ? and ? and json_extract(payload,'$.group')=?", (E, END, g)))
    print(f"== {g} tank {','.join(names[t][0] for t in tanks if t in names)} creatures {len(first)}")
    print(f"  non-tank opener (party not fighting, creature on nobody in the party): {len(opened)} {opened}")
    print(f"  non-tank first hit, creature already on a party member (posture geometry victim, 15 s): {len(onparty)} {onparty}")
    print(f"  non-tank first hit as one of several creatures hit in the same ms by the same source (area spell): {len(splash)} {splash}")
    print(f"  non-tank first hit in a fight: {len(infight)}")
    print(f"  open_refused rows: {dict(ref)}")
    tot['opened'] += len(opened); tot['onparty'] += len(onparty); tot['splash'] += len(splash); tot['infight'] += len(infight); tot['refused'] += sum(ref.values())
print(f"== pooled non-tank openers {tot['opened']}, on a party member already {tot['onparty']}, area splash {tot['splash']}, non-tank first hits in a fight {tot['infight']}, open_refused {tot['refused']}")
