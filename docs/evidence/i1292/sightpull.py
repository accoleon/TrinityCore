#!/usr/bin/env python3
"""Item 1292: per finder party in a bots-events window (Shadowfang Keep, map 33), the boss case of the Shadowy Attendant
47231 pulls: the Group.pull.sight_pull rows (started / moving / arrived / released), the tank's verified taunts on an
Attendant (Combat.rotation.cast_verified spell 355, target_entry 47231), the tank's gap_closer refusals, the kill of
each Attendant whose melee points were refused for Baron Silverlaine (hold_spot kept_boss or a sight_pull row), the
party's deaths (killer) and wipes in the window. The pooled line counts the boss-case Attendants, those killed, wipes.
usage: sightpull.py <bots-events.sqlite> <t0 ms> [t_end ms]"""
import json, sqlite3, sys
from collections import defaultdict

db, t0 = sys.argv[1], int(sys.argv[2])
t1 = int(sys.argv[3]) if len(sys.argv) > 3 else 1 << 62
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
names = dict(c.execute("select guid, name from bot"))
s = lambda t: (t - t0) / 1000.0
rows = lambda sql, *a: c.execute(sql, a).fetchall()

groups = defaultdict(set)
for guid, g in rows("select guid, json_extract(payload,'$.group') from event where t between ? and ? and feature='run' and type='enter' and map=33", t0, t1):
    if guid is not None and g:
        groups[g].add(guid)
pooled = defaultdict(int)
for g in sorted(groups):
    members = sorted(groups[g])
    ml = ",".join(map(str, members))
    tank = rows("select guid from event where t between ? and ? and feature='pull' and type='pull' and json_extract(payload,'$.group')=? limit 1", t0, t1, g)
    tank = tank[0][0] if tank else None
    print(f"== {g} tank {names.get(tank)} ({tank}) members " + ",".join(f"{names.get(m)}({m})" for m in members))
    case = {}
    for t, p in rows("select t, payload from event where t between ? and ? and type='sight_pull' and json_extract(payload,'$.group')=? order by t", t0, t1, g):
        d = json.loads(p)
        sp = d.get('spawn_id')
        if d.get('entry') == 47231 and sp:
            case.setdefault(sp, t)
        extra = ""
        if d['result'] == 'started':
            extra = f"point ({d.get('x', 0):.1f},{d.get('y', 0):.1f}) walk {d.get('walk_yd', 0):.1f} stop_boss_yd {d.get('stop_boss_yd', -1):.1f} boss_yd {d.get('boss_yd', -1):.1f} victim {d.get('victim')} tested {d.get('tested')}"
        elif d['result'] == 'moving':
            extra = f"why {d.get('why')} waited_ms {d.get('waited_ms')} victim {d.get('victim')}"
        else:
            extra = f"why {d.get('why', '')} elapsed_ms {d.get('elapsed_ms')} nearest_yd {d.get('nearest_yd', -1):.1f} margin {d.get('margin_yd', 0):.1f} victim {d.get('victim', '')}"
        print(f"  sight_pull {s(t):7.1f}s {d['result']:8} spawn {sp} {extra}")
    for t, p in rows("select t, payload from event where t between ? and ? and type='hold_spot' and json_extract(payload,'$.group')=? and json_extract(payload,'$.result')='kept_boss' and json_extract(payload,'$.entry')=47231 order by t", t0, t1, g):
        d = json.loads(p)
        tg = d.get('target_guid', '')
        sp = rows("select json_extract(payload,'$.spawn_id') from event where t between ? and ? and type='kill' and json_extract(payload,'$.guid')=? limit 1", t0, t1, tg)
        key = sp[0][0] if sp else tg
        case.setdefault(key, t)
    taunts = rows("select t, json_extract(payload,'$.cast_distance') from event where t between ? and ? and guid=? and type='cast_verified' and json_extract(payload,'$.spell')=355 and json_extract(payload,'$.target_entry')=47231 order by t", t0, t1, tank)
    print(f"  tank taunts on Attendants (cast_verified 355): {len(taunts)} " + " ".join(f"{s(t):.1f}s@{dd:.1f}yd" for t, dd in taunts))
    gc = rows("select count(*), coalesce(sum(json_extract(payload,'$.refused')),0) from event where t between ? and ? and guid=? and type='move_refused' and json_extract(payload,'$.kind')='gap_closer'", t0, t1, tank)[0]
    print(f"  tank gap_closer refusals: rows {gc[0]} refused {gc[1]}")
    for key, first in sorted(case.items(), key=lambda kv: kv[1]):
        k = rows("select t from event where t between ? and ? and type='kill' and json_extract(payload,'$.group')=? and json_extract(payload,'$.spawn_id')=?", t0, t1, g, key)
        pooled['boss_case'] += 1
        pooled['killed'] += bool(k)
        print(f"  boss-case Attendant spawn {key}: first row {s(first):.1f}s, killed " + (f"{s(k[0][0]):.1f}s" if k else "no"))
    for t, guid, p in rows(f"select t, guid, payload from event where t between ? and ? and type='died' and feature='death' and guid in ({ml}) order by t", t0, t1):
        d = json.loads(p)
        print(f"  death {s(t):.1f}s {names.get(guid)} killer {d.get('killer_name')} {d.get('killer_entry')}")
        pooled['deaths'] += 1
    w = rows("select count(*) from event where t between ? and ? and feature='wipe' and type='wipe' and json_extract(payload,'$.result')='detected' and json_extract(payload,'$.group')=?", t0, t1, g)[0][0]
    pooled['wipes'] += w
    print(f"  wipes (detected): {w}")
print("pooled:", dict(pooled))
