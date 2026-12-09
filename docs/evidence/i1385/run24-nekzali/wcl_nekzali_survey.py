# Raid Finder Nek'zali kills: every enemy cast and aura by ability with its times, every NPC actor, every
# friendly damage-taken ability from an enemy. Run: WCL_RAW=<cache dir> python3 -I wcl_nekzali_survey.py
import sys, os, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wcl import q
from wcl_nekzali import FQ, events
from wcl_nekzali_all import KILLS
for code, fid in KILLS:
    rep = q(FQ, {'c': code})['data']['reportData']['report']
    f = next(x for x in rep['fights'] if x['id'] == fid)
    actors = {a['id']: a for a in rep['masterData']['actors']}
    names = {a['gameID']: a['name'] for a in rep['masterData']['abilities']}
    who = lambda i: actors.get(i, {}).get('name', str(i))
    s0 = f['startTime']; t = lambda ev: round((ev['timestamp'] - s0) / 1000.0, 1)
    print(f'=== {code}#{fid} length={(f["endTime"]-s0)/1000:.1f}s')
    print('  NPCs', sorted({(a['gameID'], a['name']) for a in rep['masterData']['actors']}))
    casts = events(code, fid, s0, f['endTime'], 'Casts', 'Enemies')
    buffs = events(code, fid, s0, f['endTime'], 'Buffs', 'Enemies')
    hurt = events(code, fid, s0, f['endTime'], 'DamageTaken', 'Friendlies')
    for label, evs in (('cast', casts), ('aura', buffs)):
        c = collections.defaultdict(list)
        for e in evs:
            c[(e['abilityGameID'], who(e.get('sourceID')), e['type'])].append(t(e))
        for (a, s, ty), ts in sorted(c.items()):
            print(f'  {label} {a} {names.get(a, "?")} [{s}] {ty} x{len(ts)}: {ts[:24]}')
    c = collections.defaultdict(list)
    for e in hurt:
        if e['type'] == 'damage' and who(e.get('sourceID')) in {a['name'] for a in rep['masterData']['actors']}:
            c[(e['abilityGameID'], who(e.get('sourceID')))].append(t(e))
    for (a, s), ts in sorted(c.items()):
        print(f'  hurt {a} {names.get(a, "?")} [{s}] x{len(ts)}: {sorted(set(ts))[:24]}')
