#!/usr/bin/env python3
"""Retail interrupts in Den of Nalorakk, from the run start to the end of The Hoardmonger's pull (Warcraft Logs): per player
(spec, role) the interrupts and what they cut; per interrupted spell, the other enemy casts open at that moment (which cast a
player kicks first when two are open); per player the gap between their consecutive interrupts (the rotation: does one player
take every cast its kick is back for, or do the kicks alternate). Usage: ref_kicks.py RUN_ID [RUN_ID...]"""
import json
import os
import statistics
import sys
from collections import defaultdict, Counter
from pathlib import Path
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib')
import wcl  # noqa: E402
REF = Path('/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk')
w = wcl.Wcl(Path(os.environ.get('RUNTIME_ROOT', '/home/accoleon/wowmidnight-runtime')) / 'cache' / 'warcraftlogs')


def ev(code, fight, start, end, dt, host):
    out = []
    while True:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d, '
             'limit: 10000) { data nextPageTimestamp } } } }' % (code, dt, host, fight, start, end))
        e = w.query(q)['reportData']['report']['events']
        out += e['data']
        start = e.get('nextPageTimestamp')
        if not start:
            return out


def run(rid):
    d = json.loads((REF / f'{rid}.json').read_text())
    wc = d['wcl']
    code, fight, fs = wc['report'], wc['fight'], wc['fight_start_ms'] - wc['report_start_ms']
    hoard = next(p for p in d['pulls'] if p['boss'] == 'The Hoardmonger')
    end = fs + int(hoard['fight_end_s'] * 1000)
    q = '{ reportData { report(code: "%s") { masterData { actors { id gameID name type subType petOwner } abilities { gameID name } } } } }' % code
    m = w.query(q)['reportData']['report']['masterData']
    act = {a['id']: a for a in m['actors']}
    abil = {a['gameID']: a['name'] for a in m['abilities']}
    pd = w.query('{ reportData { report(code: "%s") { playerDetails(fightIDs: [%d]) } } }' % (code, fight))['reportData']['report']
    role = {}
    for r, lst in (((pd['playerDetails'].get('data') or {}).get('playerDetails')) or {}).items():
        for p in lst:
            role[p['id']] = (r, p.get('specs', [{}])[0].get('spec', '') if p.get('specs') else '', p.get('type', ''))
    casts = ev(code, fight, fs, end, 'Casts', 'Enemies')
    ints = ev(code, fight, fs, end, 'Interrupts', 'Friendlies')
    # open enemy casts: begincast .. cast/interrupt (by source + instance)
    opened = []   # (start, end, spell, src)
    pending = {}
    for e in casts:
        key = (e.get('sourceID'), e.get('sourceInstance', 0))
        if e['type'] == 'begincast':
            pending[key] = (e['timestamp'], e['abilityGameID'], key, e.get('duration', 0))
        elif e['type'] == 'cast' and key in pending and pending[key][1] == e['abilityGameID']:
            s = pending.pop(key)
            opened.append((s[0], e['timestamp'], s[1], key))
    for e in ints:
        key = (e.get('targetID'), e.get('targetInstance', 0))
        if key in pending and pending[key][1] == e.get('extraAbilityGameID'):
            s = pending.pop(key)
            opened.append((s[0], e['timestamp'], s[1], key))
    for s in pending.values():
        opened.append((s[0], s[0] + max(s[3], 1500), s[1], s[2]))
    return d, act, abil, role, ints, opened


per_player = defaultdict(Counter)
pair = Counter()        # (kicked, other open) -> n
gaps = defaultdict(list)
order_tbl = []
for rid in sys.argv[1:]:
    d, act, abil, role, ints, opened = run(rid)
    print(f"run {rid} +{d['mythic_level']} {d['wcl']['report']}#{d['wcl']['fight']}: {len(ints)} interrupts")
    last = {}
    for e in ints:
        src = e.get('sourceID')
        a = act.get(src, {})
        owner = a.get('petOwner')
        if owner:
            src = owner
            a = act.get(src, {})
        r = role.get(src, ('?', '?', a.get('subType', '?')))
        who = f"{r[1]} {r[2]} ({r[0]})"
        cut = e.get('extraAbilityGameID')
        per_player[(rid, d['mythic_level'], who)][f"{abil.get(cut, cut)} {cut}"] += 1
        per_player[(rid, d['mythic_level'], who)]['_kick ' + abil.get(e['abilityGameID'], str(e['abilityGameID']))] += 1
        if src in last:
            gaps[(rid, who)].append((e['timestamp'] - last[src]) / 1000)
        last[src] = e['timestamp']
        t = e['timestamp']
        key = (e.get('targetID'), e.get('targetInstance', 0))
        others = sorted({o[2] for o in opened if o[0] < t < o[1] and o[3] != key})
        for o in others:
            pair[(cut, o)] += 1
    print()

print("per player: interrupts, the kick used, and what it cut")
for (rid, lvl, who), c in sorted(per_player.items(), key=lambda x: (x[0][1], x[0][0])):
    tot = sum(v for k, v in c.items() if not k.startswith('_kick'))
    g = gaps.get((rid, who), [])
    gm = f"gap median {statistics.median(g):.1f} s" if g else ""
    print(f"  +{lvl:<2} {who:<40} {tot:>3}  {gm:<20} " + ", ".join(f"{k} x{v}" for k, v in c.most_common()))
print()
print("kicked cast vs another enemy cast open at the same moment (count)")
for (a, b), n in pair.most_common(30):
    print(f"  kicked {str(a):>8} while {str(b):>8} open: {n}")

# Per spell over the same window (to the end of The Hoardmonger's pull): begun (begincast), went off (cast), interrupted (an
# Interrupts event naming it), and the rest (begun - went off - interrupted: the caster died, was stunned or feared mid-cast).
print()
print("per spell: begun, went off, interrupted (kick), cut otherwise (death, stun), interrupted share of begun")
tot = defaultdict(Counter)
for rid in sys.argv[1:]:
    d, act, abil, role, ints, opened = run(rid)
    wc = d['wcl']
    fs = wc['fight_start_ms'] - wc['report_start_ms']
    hoard = next(p for p in d['pulls'] if p['boss'] == 'The Hoardmonger')
    casts = ev(wc['report'], wc['fight'], fs, fs + int(hoard['fight_end_s'] * 1000), 'Casts', 'Enemies')
    for e in casts:
        if e['type'] == 'begincast':
            tot[e['abilityGameID']]['begun'] += 1
        elif e['type'] == 'cast':
            tot[e['abilityGameID']]['went'] += 1
    for e in ints:
        tot[e.get('extraAbilityGameID')]['int'] += 1
for sp in (1241214, 1297696, 1238801, 1239394, 461904):
    c = tot[sp]
    b = c['begun']
    if not b:
        continue
    print(f"  {sp:>8} begun {b:>3} went off {c['went']:>3} interrupted {c['int']:>3} cut otherwise {b - c['went'] - c['int']:>3}  "
          f"interrupted share {c['int'] / b:.2f}  not went off {(b - c['went']) / b:.2f}")
