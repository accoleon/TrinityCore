#!/usr/bin/env python3
"""Item 1078 cause 1: the tank on an idle pull target while creatures hit it.

Usage: switch.py <bots-events.sqlite> <run_id> <map>

For every Group.pull.pull result=pulling row (its guid is the puller, the party tank), the puller's assist hold on a
creature of the pull row's entry (a Combat.target.assist what=attack row of that entry to the next what=drop row) is
read against the puller's Combat.spacing.posture what=geometry rows (about one a second): `hit` is the first row of the
hold with the target's victim `none` (the pull target targets nobody) and a non-empty attackers list (creatures are
hitting the tank). An episode ends at the hold's drop row:
  switched  the drop reason is "it switches to ..." - the tank left the idle pull target for another creature
  died      the pull target died
  other     any other drop (the party no longer fights it, out of reach, ...) or the window's end
Printed per party and pooled: episodes, switched, the seconds from `hit` to the switch (median, max), and the seconds
the tank stayed on the idle target under attack in the episodes that did not switch.
"""
import json
import sqlite3
import statistics
import sys
from collections import defaultdict


def med(v):
    return round(statistics.median(v), 2) if v else None


def main():
    db, run_id, mapid = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
    con = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
    pulls = con.execute(
        "SELECT t, guid, payload FROM event WHERE run_id=? AND map=? AND subsystem='Group' AND feature='pull' "
        "AND type='pull' AND json_extract(payload,'$.result')='pulling' ORDER BY t", (run_id, mapid)).fetchall()
    by_group = defaultdict(list)
    for t, guid, p in pulls:
        d = json.loads(p)
        by_group[d['group']].append((t, guid, d))

    rows = defaultdict(list)
    for t, guid, typ, p in con.execute(
            "SELECT t, guid, type, payload FROM event WHERE run_id=? AND subsystem='Combat' AND ("
            "(feature='target' AND type='assist') OR (feature='spacing' AND type='posture' "
            "AND json_extract(payload,'$.what')='geometry')) ORDER BY t, id", (run_id,)):
        rows[guid].append((t, typ, json.loads(p)))

    pooled = dict(episodes=0, switched=0, to_switch=[], stayed=[], died=0, other=0)
    print('group | pulls | idle-hit episodes | switched | s to switch (median, max) | not switched: died/other, s stayed (median, max)')
    for g, lst in sorted(by_group.items()):
        acc = dict(episodes=0, switched=0, to_switch=[], stayed=[], died=0, other=0)
        for k, (t0, guid, d) in enumerate(lst):
            t1 = lst[k + 1][0] if k + 1 < len(lst) else 9e15
            entry = d.get('entry')
            hold = False
            hit = None
            last = t0
            for t, typ, r in rows.get(guid, []):
                if t < t0 or t >= t1:
                    continue
                last = t
                if typ == 'assist' and r.get('what') == 'attack':
                    hold = r.get('entry') == entry
                    hit = None
                elif typ == 'assist' and r.get('what') == 'drop' and hold:
                    if hit is not None:
                        acc['episodes'] += 1
                        why = r.get('reason', '')
                        if why.startswith('it switches to'):
                            acc['switched'] += 1
                            acc['to_switch'].append((t - hit) / 1000.0)
                        else:
                            acc['died' if why == 'it died' else 'other'] += 1
                            acc['stayed'].append((t - hit) / 1000.0)
                    hold = False
                    hit = None
                elif typ == 'posture' and hold and hit is None and r.get('victim') == 'none' \
                        and r.get('attackers', '').strip():
                    hit = t
            if hold and hit is not None:
                acc['episodes'] += 1
                acc['other'] += 1
                acc['stayed'].append((last - hit) / 1000.0)
        for key in ('episodes', 'switched', 'died', 'other'):
            pooled[key] += acc[key]
        pooled['to_switch'] += acc['to_switch']
        pooled['stayed'] += acc['stayed']
        print(f"{g[-2:]} | {len(lst)} | {acc['episodes']} | {acc['switched']} | {med(acc['to_switch'])}, "
              f"{max(acc['to_switch'], default=None)} | {acc['died']}/{acc['other']}, {med(acc['stayed'])}, "
              f"{max(acc['stayed'], default=None)}")
    print(f"pooled | {sum(len(v) for v in by_group.values())} | {pooled['episodes']} | {pooled['switched']} | "
          f"{med(pooled['to_switch'])}, {max(pooled['to_switch'], default=None)} | {pooled['died']}/{pooled['other']}, "
          f"{med(pooled['stayed'])}, {max(pooled['stayed'], default=None)}")


if __name__ == '__main__':
    main()
