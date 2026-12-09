# Nek'zali fights: Ritual of Awakening, Echo of Jawae deaths, Stage Two (Uncoiling), Restless Amani rises (Gravebound
# Advance), Nek'zali's energy and health at each rise. Run: WCL_RAW=<cache dir> python3 -I wcl_nekzali_rises.py code:fight ...
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wcl import q
from wcl_nekzali import FQ, events
for arg in sys.argv[1:]:
    code, fid = arg.split(':'); fid = int(fid)
    rep = q(FQ, {'c': code})['data']['reportData']['report']
    f = next(x for x in rep['fights'] if x['id'] == fid)
    actors = {a['id']: a for a in rep['masterData']['actors']}
    who = lambda i: actors.get(i, {}).get('name', str(i))
    s0 = f['startTime']; t = lambda ev: round((ev['timestamp'] - s0) / 1000.0, 1)
    casts = events(code, fid, s0, f['endTime'], 'Casts', 'Enemies')
    buffs = events(code, fid, s0, f['endTime'], 'Buffs', 'Enemies')
    deaths = events(code, fid, s0, f['endTime'], 'Deaths', 'Enemies')
    ritual = next((t(e) for e in casts if e['abilityGameID'] == 1295124 and e['type'] == 'begincast'), None)
    s2 = next((t(e) for e in buffs if e['abilityGameID'] == 1290003 and e['type'] == 'applybuff'), None)
    echo = [t(e) for e in deaths if who(e.get('targetID')) == 'Echo of Jawae']
    echo_spawn = sorted({t(e) for e in casts if who(e.get('sourceID')) == 'Echo of Jawae'})[:1]
    rises = sorted({t(e) for e in buffs if e['abilityGameID'] == 1287533 and e['type'] == 'applybuff'})
    waves = []
    for r in rises:
        if not waves or r - waves[-1][-1] > 5: waves.append([r])
        else: waves[-1].append(r)
    amani_deaths = sorted(t(e) for e in deaths if who(e.get('targetID')) == 'Restless Amani')
    print(f'{code}#{fid} diff={f["difficulty"]} kill={f["kill"]} len={(f["endTime"]-s0)/1000:.1f} ritual={ritual} echo_first_cast={echo_spawn} '
          f'echoDeaths={echo} S2={s2}')
    for w in waves:
        stage = 'S1' if ritual is None or w[0] < ritual else ('INT' if s2 is None or w[0] < s2 else 'S2')
        ref = 0 if stage == 'S1' else (ritual if stage == 'INT' else s2)
        print(f'   wave {stage} first rise {w[0]} (+{round(w[0] - ref, 1)} from stage start) n={len(w)}')
    print(f'   Amani deaths {len(amani_deaths)}: {amani_deaths[:20]}')
