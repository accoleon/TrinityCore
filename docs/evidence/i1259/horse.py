#!/usr/bin/env python3
"""Item 1259: per finder party in a bots-events window - deaths (killer), wipes, bosses, Lord Godfrey kill time,
and the Shadowfang Keep horse-pack pull (Fel Steed 3864 / Shadow Charger 3865): pack mix, hold_spot rows, the
tank's out-of-melee seconds per pack entry and its threat per pack member.
usage: horse.py <bots-events.sqlite> <t0 ms> [group-substring ...]"""
import json, sqlite3, sys
from collections import defaultdict

db, t0 = sys.argv[1], int(sys.argv[2])
only = sys.argv[3:]
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
names = dict(c.execute("select guid, name from bot"))
HORSE = {16440, 16441, 16442, 87898, 87899, 87900}
BOSSES = ('Baron Ashbury', 'Baron Silverlaine', 'Commander Springvale', 'Lord Walden', 'Lord Godfrey')
s = lambda t: (t - t0) / 1000.0

def rows(sql, *a):
    return c.execute(sql, a).fetchall()

groups = defaultdict(set)
for guid, p in rows("select guid, payload from event where t >= ? and subsystem='Group' and json_extract(payload,'$.group') is not null", t0):
    if guid is not None:
        groups[json.loads(p)["group"]].add(guid)
pooled = defaultdict(int)
for g in sorted(groups):
    if only and not any(o in g for o in only):
        continue
    members = sorted(groups[g])
    pulls = rows("select t, guid, payload from event where t >= ? and feature='pull' and type='pull' and json_extract(payload,'$.group')=? order by t", t0, g)
    if not pulls:
        continue
    tank = pulls[0][1]
    ml = ",".join(str(m) for m in members)
    print(f"== {g} tank {names.get(tank)} ({tank}) members " + ",".join(f"{names.get(m)}({m})" for m in members))
    deaths = rows(f"select t, guid, payload from event where t >= ? and type='died' and feature='death' and guid in ({ml}) order by t", t0)
    for t, guid, p in deaths:
        d = json.loads(p)
        print(f"  death {s(t):7.1f}s {names.get(guid)} killer {d.get('killer_name')} {d.get('killer_entry')} at ({d.get('x'):.1f},{d.get('y'):.1f})")
        pooled['deaths'] += 1
        if d.get('killer_entry') in (3864, 3865):
            pooled['horse_deaths'] += 1
    wipes = rows("select t from event where t >= ? and feature='wipe' and type='wipe' and json_extract(payload,'$.group')=?", t0, g)
    pooled['wipes'] += len(wipes)
    kills = rows("select json_extract(payload,'$.name'), min(t) from event where t >= ? and feature='pull' and type='kill' and json_extract(payload,'$.group')=? and json_extract(payload,'$.name') in (%s) group by 1" % ",".join("?" * len(BOSSES)), t0, g, *BOSSES)
    kd = dict(kills)
    pooled['bosses'] += len(kd)
    god = kd.get('Lord Godfrey')
    print(f"  deaths {len(deaths)}  wipes {len(wipes)}  bosses {len(kd)}/5  Lord Godfrey killed at {s(god):.1f}s" if god else f"  deaths {len(deaths)}  wipes {len(wipes)}  bosses {len(kd)}/5  Lord Godfrey not killed")
    for t, guid, p in pulls:
        d = json.loads(p)
        spawns = {int(x) for x in str(d.get('pack_spawns', '')).split(',') if x}
        if not spawns & HORSE:
            continue
        n = d['pull_n']
        chargers = sum(1 for x in spawns if x >= 87898 and x <= 87900)
        steeds = sum(1 for x in spawns if x in (16440, 16441, 16442))
        pooled['horse_pulls'] += 1
        if chargers >= 2:
            pooled['two_plus_chargers'] += 1
        end = rows("select min(t) from event where guid=? and t > ? and feature='rotation' and type='fight_end'", tank, t)[0][0] or t + 120000
        end = min(end, t + 120000)
        print(f"  horse pull_n {n} at {s(t):.1f}s: {chargers} Shadow Charger + {steeds} Fel Steed (spawns {d.get('pack_spawns')}); fight ends {s(end):.1f}s ({(end - t) / 1000:.1f} s)")
        for tt, p2 in rows("select t, payload from event where guid=? and t between ? and ? and feature='pull' and type='hold_spot'", tank, t - 100, end):
            h = json.loads(p2)
            print(f"    hold_spot {s(tt):.1f}s result={h.get('result')} spot_yd={h.get('spot_yd', h.get('back_yd'))} target={h.get('target', '')}")
        opened = rows("select min(t) from event where guid=? and t between ? and ? and feature='pull' and type='hold_spot' and json_extract(payload,'$.result') in ('dropped','kept_far','returning')", tank, t, end)[0][0]
        out = defaultdict(float)
        after = defaultdict(float)
        for tt, p2 in rows("select t, payload from event where guid=? and t between ? and ? and feature='spacing' and type='out_of_melee' and json_extract(payload,'$.what')='summary'", tank, t, end):
            h = json.loads(p2)
            out[h.get('enemy')] += h.get('out_s') or 0.0
            if opened and tt > opened:
                after[h.get('enemy')] += min(h.get('out_s') or 0.0, (tt - opened) / 1000.0)
        print("    tank out-of-melee s per entry (summary rows, pull to fight end): " + ", ".join(f"{k} {v:.1f}" for k, v in out.items()))
        if opened:
            print(f"    fight opened {s(opened):.1f}s ({(opened - t) / 1000:.1f} s walk-in); tank out-of-melee s per entry after it: " + ", ".join(f"{k} {v:.1f}" for k, v in after.items()))
        thr = defaultdict(float)
        last = None
        for tt, p2 in rows("select t, payload from event where guid=? and t between ? and ? and feature='spacing' and type='posture' order by t, id", tank, t, end):
            h = json.loads(p2)
            if h.get('what') == 'melee':
                last = (tt, h)
            elif h.get('what') == 'geometry' and last and last[0] == tt:
                k = f"{h.get('target')}#{h.get('target_guid')}"
                thr[k] = max(thr[k], float(last[1].get('threat') or 0))
        print("    tank max threat per pack member (posture rows): " + ", ".join(f"{k} {v:.0f}" for k, v in sorted(thr.items())))
        dmg = rows("select json_extract(payload,'$.target_guid'), json_extract(payload,'$.target'), sum(json_extract(payload,'$.amount')) from event where guid=? and t between ? and ? and feature='damage' and type='done' and json_extract(payload,'$.target_entry') in (3864,3865) group by 1", tank, t, end)
        print("    tank damage per pack member: " + ", ".join(f"{n2}#{g2[-4:]} {a}" for g2, n2, a in dmg))
print("pooled:", dict(pooled))
