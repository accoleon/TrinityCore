# Anguished Echoes (1294846) hits in the raid finder kills: time, the player's position, its distance from the Soulcoil
# Well centre and from Nek'zali at the hit. Run: WCL_RAW=<cache dir> python3 -I wcl_anguished.py
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wcl import q
from wcl_nekzali import FQ, events
from wcl_nekzali_all import KILLS
WELL = (204.9, 0.1)
for code, fid in KILLS:
    rep = q(FQ, {'c': code})['data']['reportData']['report']
    f = next(x for x in rep['fights'] if x['id'] == fid)
    s0 = f['startTime']; t = lambda ev: round((ev['timestamp'] - s0) / 1000.0, 1)
    hurt = events(code, fid, s0, f['endTime'], 'DamageTaken', 'Friendlies')
    boss = None
    for e in hurt:
        if e['abilityGameID'] == 1294846 and e['type'] == 'damage':
            gx, gy = e.get('y', 0) / 100, -e.get('x', 0) / 100
            print(f"{code}#{fid} t={t(e)} amount={e.get('amount')} unmit={e.get('unmitigatedAmount')} target=({e.get('x')},{e.get('y')}) "
                  f"r_well={math.dist((e.get('x', 0) / 100, e.get('y', 0) / 100), (0.1, 204.9)):.1f}")
