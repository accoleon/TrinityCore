# Every Raid Finder Nek'zali kill in ../../retail-health/candidates.json (copied list below): the boss's energy over
# the fight (read from the damage she takes), the stage changes, Restless Amani rises, Soulcoil Rite direct hits,
# Soulcoil Well hits with the player's position, Corpse Blight, Uncoiled Rage.
import sys, os, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wcl import q
from wcl_nekzali import FQ, events
KILLS = [('4FPYv9xTKHgcLfrM', 2), ('vNkXcCVTYx2p8BZD', 3), ('YrXcwT3CxzbGtPQg', 1), ('w68y9BRMdG3mPXj2', 16), ('RTPdH9cFtjm32CNX', 2),
         ('qpVbc7Xv6MJgtBL2', 21), ('c8N64RMyFKbCwGJD', 2), ('vA1kCT6mPNJVq8yc', 4), ('4XywCMHbAdz9fcKr', 15), ('T39wyHdYvPLpJMRG', 43), ('4MAwrvqaP6b1fmpN', 7)]
def main():
  for code, fid in KILLS:
      rep = q(FQ, {'c': code})['data']['reportData']['report']
      f = next(x for x in rep['fights'] if x['id'] == fid)
      actors = {a['id']: a for a in rep['masterData']['actors']}
      who = lambda i: actors.get(i, {}).get('name', str(i))
      s0 = f['startTime']; t = lambda ev: round((ev['timestamp'] - s0) / 1000.0, 1)
      print(f'=== {code}#{fid} kill={f["kill"]} size={f["size"]} length={(f["endTime"]-s0)/1000:.1f}s')
      buffs = events(code, fid, s0, f['endTime'], 'Buffs', 'Enemies')
      taken = events(code, fid, s0, f['endTime'], 'DamageTaken', 'Enemies')
      hurt = events(code, fid, s0, f['endTime'], 'DamageTaken', 'Friendlies')
      deaths = events(code, fid, s0, f['endTime'], 'Deaths', 'Enemies')
      stage = [(t(e), e['abilityGameID'], e['type']) for e in buffs if e['abilityGameID'] in (1289683, 1290003, 1284034, 1289696, 1288773) and e['type'] in ('applybuff', 'removebuff', 'applybuffstack')]
      print('  auras', stage)
      rises = sorted({t(e) for e in buffs if e['abilityGameID'] == 1287533 and e['type'] == 'applybuff'})
      print('  Amani rise (Gravebound Advance)', rises)
      curve = []; last = None
      for e in taken:
          if who(e.get('targetID')).startswith("Nek'zali") and e.get('resourceActor') == 2 and e.get('classResources'):
              en = e['classResources'][0]['amount']
              if en != last: curve.append((t(e), en, round(100 * e['hitPoints'] / max(e['maxHitPoints'], 1), 1))); last = en
      print('  energy changes (t, energy, hp%)', curve)
      rite = sorted({t(e) for e in hurt if e['abilityGameID'] == 1288772 and not e.get('tick')})
      print('  Soulcoil Rite direct hits at', rite)
      well = [(t(e), round(e.get('x', 0) / 100, 1), round(e.get('y', 0) / 100, 1)) for e in hurt if e['abilityGameID'] == 1290390 and e.get('resourceActor') == 2]
      print('  Soulcoil Well hits (t, wcl x, wcl y)', well[:20])
      cb = sorted({t(e) for e in hurt if e['abilityGameID'] == 1294729 and not e.get('tick')})
      print('  Corpse Blight 1294729 hits', cb, '1307939 ticks', sum(1 for e in hurt if e['abilityGameID'] == 1307939))
      ad = [(t(e), who(e.get('targetID'))) for e in deaths if who(e.get('targetID')) in ('Restless Amani', 'Latent Cultist', 'Echo of Jawae')]
      print('  add deaths', collections.Counter(n for _, n in ad), [x[0] for x in ad if x[1] == 'Restless Amani'])
      ang = sorted({t(e) for e in hurt if e['abilityGameID'] == 1294846})
      print('  Anguished Echoes hits', ang)

if __name__ == '__main__':
    main()
