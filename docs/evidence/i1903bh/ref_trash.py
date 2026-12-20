#!/usr/bin/env python3
"""Per creature and ability of a retail Den of Nalorakk Mythic+ fight (Warcraft Logs), from the run start to the end of
The Hoardmonger's pull: casts, creature-minutes alive (first to last event of each enemy instance), casts per minute alive,
landed hits on players, damage (amount + absorbed) per hit (also over the non-tank players' hits) and per cast, unmitigated per hit, direct/tick split.
Usage: ref_trash.py RUN_ID [RUN_ID...]  (docs/reference/mplus/den-of-nalorakk/<RUN_ID>.json)  --json OUT optional"""
import json
import os
import sys
from collections import defaultdict
from pathlib import Path
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib')
import wcl  # noqa: E402
REF = Path('/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk')
w = wcl.Wcl(Path(os.environ.get('RUNTIME_ROOT', '/home/accoleon/wowmidnight-runtime')) / 'cache' / 'warcraftlogs')


def ev(code, fight, start, end, dt, host, expr=None):
    out = []
    while True:
        f = (', filterExpression: "%s"' % expr) if expr else ''
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d%s, '
             'limit: 10000) { data nextPageTimestamp } } } }' % (code, dt, host, fight, start, end, f))
        e = w.query(q)['reportData']['report']['events']
        out += e['data']
        start = e.get('nextPageTimestamp')
        if not start:
            return out


def actors(code):
    q = '{ reportData { report(code: "%s") { masterData { actors { id gameID name type petOwner } abilities { gameID name } } } } }' % code
    m = w.query(q)['reportData']['report']['masterData']
    return {a['id']: a for a in m['actors']}, {a['gameID']: a['name'] for a in m['abilities']}


def run(rid):
    d = json.loads((REF / f'{rid}.json').read_text())
    wc = d['wcl']
    code, fight, fs = wc['report'], wc['fight'], wc['fight_start_ms'] - wc['report_start_ms']
    hoard = next(p for p in d['pulls'] if p['boss'] == 'The Hoardmonger')
    end = fs + int(hoard['fight_end_s'] * 1000)
    act, abil = actors(code)
    pd = w.query('{ reportData { report(code: "%s") { playerDetails(fightIDs: [%d]) } } }' % (code, fight))['reportData']['report']
    tanks = {p['id'] for p in ((pd['playerDetails'].get('data') or {}).get('playerDetails') or {}).get('tanks', [])}
    npc = {i: a for i, a in act.items() if a['type'] == 'NPC'}
    casts = ev(code, fight, fs, end, 'Casts', 'Enemies')
    taken = ev(code, fight, fs, end, 'DamageTaken', 'Friendlies')
    done = ev(code, fight, fs, end, 'DamageDone', 'Friendlies')
    life = {}
    for e in casts + taken + done:
        for k, ik in (('sourceID', 'sourceInstance'), ('targetID', 'targetInstance')):
            i = e.get(k)
            if i in npc:
                key = (i, e.get(ik, 0))
                lo, hi = life.get(key, (e['timestamp'], e['timestamp']))
                life[key] = (min(lo, e['timestamp']), max(hi, e['timestamp']))
    alive_min = defaultdict(float)
    count = defaultdict(set)
    for (i, inst), (lo, hi) in life.items():
        alive_min[npc[i]['gameID']] += (hi - lo) / 60000.0
        count[npc[i]['gameID']].add((i, inst))
    rows = defaultdict(lambda: dict(casts=0, hits=0, amount=0, unmit=0, ticks=0, tick_amount=0, direct=0, direct_amount=0,
                                    nt_hits=0, nt_amount=0))
    for e in casts:
        if e['type'] != 'cast' or e.get('sourceID') not in npc:
            continue
        rows[(npc[e['sourceID']]['gameID'], e['abilityGameID'])]['casts'] += 1
    for e in taken:
        # A landed hit only (hitType 0 miss, 7 dodge, 8 parry, 10 immune are not).
        if e['type'] != 'damage' or e.get('sourceID') not in npc or e.get('hitType') in (0, 7, 8, 10):
            continue
        r = rows[(npc[e['sourceID']]['gameID'], e['abilityGameID'])]
        a = e.get('amount', 0) + e.get('absorbed', 0)
        r['hits'] += 1
        r['amount'] += a
        r['unmit'] += e.get('unmitigatedAmount', a)
        if e.get('targetID') not in tanks:
            r['nt_hits'] += 1
            r['nt_amount'] += a
        if e.get('tick'):
            r['ticks'] += 1
            r['tick_amount'] += a
        else:
            r['direct'] += 1
            r['direct_amount'] += a
    names = {npc[i]['gameID']: npc[i]['name'] for i in npc}
    return dict(run=rid, key=d['mythic_level'], hoard=(hoard['fight_start_s'], hoard['fight_end_s']), names=names,
                alive_min=dict(alive_min), count={k: len(v) for k, v in count.items()}, abil=abil,
                rows={f'{k[0]}:{k[1]}': v for k, v in rows.items()})


def main():
    args = sys.argv[1:]
    out = None
    if '--json' in args:
        i = args.index('--json')
        out = args[i + 1]
        del args[i:i + 2]
    res = [run(r) for r in args]
    if out:
        Path(out).write_text(json.dumps(res))
    for r in res:
        print(f"##### run {r['run']} +{r['key']} (The Hoardmonger {r['hoard'][0]:.1f}-{r['hoard'][1]:.1f} s)")
        print("%-26s %7s %3s %6s  %-26s %5s %6s %5s %9s %9s %9s %6s" % ("creature", "entry", "n", "min", "ability", "casts", "cpm",
              "hits", "dmg/hit", "unmit/hit", "dmg/cast", "ticks"))
        for k in sorted(r['rows'], key=lambda k: (int(k.split(':')[0]), -r['rows'][k]['amount'])):
            ent, sp = (int(x) for x in k.split(':'))
            v = r['rows'][k]
            m = r['alive_min'].get(ent, 0)
            print("%-26s %7d %3d %6.2f  %-26s %5d %6.2f %5d %9.0f %9.0f %9.0f %6d" % (r['names'].get(ent, '?')[:26], ent,
                  r['count'].get(ent, 0), m, ((r['abil'].get(sp) or '?')[:18] + ' ' + str(sp)), v['casts'],
                  v['casts'] / m if m else 0, v['hits'], v['amount'] / v['hits'] if v['hits'] else 0,
                  v['unmit'] / v['hits'] if v['hits'] else 0, v['amount'] / v['casts'] if v['casts'] else 0, v['ticks']))


main()
