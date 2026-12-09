# Nek'zali's own casts and the encounter's enemy casts in long fights (raid finder, normal, heroic; kills and wipes):
# Soulcoil Ignition, Ritual of Awakening, Restless Amani, Invoke, Uncoiling, Call of Devotion, Anguished Echo.
# Run: WCL_RAW=<cache dir> python3 -I wcl_nekzali_timers.py code:fight ...
import sys, os, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wcl import q
from wcl_nekzali import FQ, events
WATCH = {1293664: 'Soulcoil Ignition (precast)', 1285681: 'Soulcoil Ignition', 1295124: 'Ritual of Awakening', 1295397: 'Restless Amani',
         1289919: 'Restless Amani (2)', 1299673: 'Invoke', 1290001: 'Uncoiling (event)', 1290003: 'Uncoiling', 1289923: 'Call of Devotion',
         1295585: 'Anguished Echo', 1295586: 'Anguished Echo (2)', 1287426: 'Essence Rend', 1284103: 'Possession Barrage', 1284034: 'Uncoiled Rage'}
for arg in sys.argv[1:]:
    code, fid = arg.split(':'); fid = int(fid)
    rep = q(FQ, {'c': code})['data']['reportData']['report']
    f = next(x for x in rep['fights'] if x['id'] == fid)
    actors = {a['id']: a for a in rep['masterData']['actors']}
    names = {a['gameID']: a['name'] for a in rep['masterData']['abilities']}
    who = lambda i: actors.get(i, {}).get('name', str(i))
    s0 = f['startTime']; t = lambda ev: round((ev['timestamp'] - s0) / 1000.0, 1)
    print(f'=== {code}#{fid} difficulty={f["difficulty"]} kill={f["kill"]} length={(f["endTime"]-s0)/1000:.1f}s')
    casts = events(code, fid, s0, f['endTime'], 'Casts', 'Enemies')
    c = collections.defaultdict(list)
    for e in casts:
        if e['type'] in ('cast', 'begincast') and (e['abilityGameID'] in WATCH or e['abilityGameID'] not in names or 'Nek' in who(e.get('sourceID'))):
            c[(e['abilityGameID'], who(e.get('sourceID')), e['type'])].append(t(e))
    for (a, s, ty), ts in sorted(c.items(), key=lambda kv: kv[1][0]):
        print(f'  {a} {WATCH.get(a, names.get(a, "?"))} [{s}] {ty} x{len(ts)}: {ts[:30]}')
    others = collections.Counter((e['abilityGameID'], names.get(e['abilityGameID'], '?'), who(e.get('sourceID'))) for e in casts if e['type'] == 'cast')
    print('  other enemy casts', [k for k in others if k[0] not in WATCH and 'Nek' not in k[2]][:40])
