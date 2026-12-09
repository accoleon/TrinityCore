# Raid Finder Nek'zali kills: Ritual of Awakening cast, Echo of Jawae deaths, Stage Two, Restless Amani rises and the
# Amani that reached the well (a Soulcoil Rite direct hit outside Soulcoil Ignition and Invoke).
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wcl import q
from wcl_nekzali import FQ, events
from wcl_nekzali_all import KILLS
for code, fid in KILLS:
    rep = q(FQ, {'c': code})['data']['reportData']['report']
    f = next(x for x in rep['fights'] if x['id'] == fid)
    actors = {a['id']: a for a in rep['masterData']['actors']}
    who = lambda i: actors.get(i, {}).get('name', str(i))
    s0 = f['startTime']; t = lambda ev: round((ev['timestamp'] - s0) / 1000.0, 1)
    casts = events(code, fid, s0, f['endTime'], 'Casts', 'Enemies')
    buffs = events(code, fid, s0, f['endTime'], 'Buffs', 'Enemies')
    deaths = events(code, fid, s0, f['endTime'], 'Deaths', 'Enemies')
    ritual = [t(e) for e in casts if e['abilityGameID'] == 1295124 and e['type'] == 'cast']
    s2 = [t(e) for e in buffs if e['abilityGameID'] == 1290003 and e['type'] == 'applybuff']
    echo = [t(e) for e in deaths if who(e.get('targetID')) == 'Echo of Jawae']
    rises = sorted({t(e) for e in buffs if e['abilityGameID'] == 1287533 and e['type'] == 'applybuff'})
    warn = sorted({t(e) for e in casts if e['abilityGameID'] in (1295397, 1289919)})
    r = ritual[0] if ritual else 0; st = s2[0] if s2 else 0
    print(f'{code}#{fid} len={(f["endTime"]-s0)/1000:.0f} ritual={r} echoDeaths={echo} S2={st} rises={rises} warn={warn} '
          f'rises-ritual={[round(x - r, 1) for x in rises if r < x < st]} rises-S2={[round(x - st, 1) for x in rises if x > st]}')
