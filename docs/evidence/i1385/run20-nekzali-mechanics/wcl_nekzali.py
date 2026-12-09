# Raid Finder Nek'zali kills (DungeonEncounter 3470) from Warcraft Logs: enemy casts, enemy auras, the boss's energy,
# the Restless Amani and Echo of Jawae positions. Run: WCL_RAW=<cache dir> python3 -I wcl_nekzali.py
import sys, os, json, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wcl import q
KILLS = [('4FPYv9xTKHgcLfrM', 2), ('vNkXcCVTYx2p8BZD', 3), ('w68y9BRMdG3mPXj2', 16)]
FQ = 'query($c:String!){reportData{report(code:$c){fights{id encounterID kill startTime endTime size difficulty} masterData{actors(type:"NPC"){id gameID name} abilities{gameID name}}}}}'
EQ = ('query($c:String!,$f:[Int]!,$s:Float,$e:Float,$t:EventDataType,$h:HostilityType){reportData{report(code:$c){'
      'events(fightIDs:$f,startTime:$s,endTime:$e,dataType:$t,hostilityType:$h,includeResources:true,limit:10000){data nextPageTimestamp}}}}')
def events(code, fid, s, e, t, h):
    out = []
    while s is not None:
        r = q(EQ, {'c': code, 'f': [fid], 's': s, 'e': e, 't': t, 'h': h})['data']['reportData']['report']['events']
        out += r['data']; s = r['nextPageTimestamp']
    return out
def main():
  for code, fid in KILLS:
      rep = q(FQ, {'c': code})['data']['reportData']['report']
      f = next(x for x in rep['fights'] if x['id'] == fid)
      actors = {a['id']: a for a in rep['masterData']['actors']}
      names = {a['gameID']: a['name'] for a in rep['masterData']['abilities']}
      s0 = f['startTime']
      t = lambda ev: (ev['timestamp'] - s0) / 1000.0
      who = lambda i: actors.get(i, {}).get('name', str(i))
      print(f'=== {code}#{fid} kill={f["kill"]} size={f["size"]} diff={f["difficulty"]} length={(f["endTime"]-s0)/1000:.1f}s')
      casts = events(code, fid, s0, f['endTime'], 'Casts', 'Enemies')
      buffs = events(code, fid, s0, f['endTime'], 'Buffs', 'Enemies')
      dmg = events(code, fid, s0, f['endTime'], 'DamageTaken', 'Friendlies')
      json.dump({'casts': casts, 'buffs': buffs}, open(os.path.join(os.environ['WCL_RAW'], f'{code}-{fid}-enemy.json'), 'w'))
      cnt = collections.Counter((ev['abilityGameID'], who(ev.get('sourceID')), ev['type']) for ev in casts)
      print('-- enemy casts (ability, caster, type): count, first times')
      for (a, c, ty), n in sorted(cnt.items(), key=lambda kv: kv[0][0]):
          ts = [round(t(ev), 1) for ev in casts if ev['abilityGameID'] == a and who(ev.get('sourceID')) == c and ev['type'] == ty]
          print(f'  {a} {names.get(a,"?")} [{c}] {ty}: {n}  {ts[:14]}')
      bc = collections.Counter((ev['abilityGameID'], who(ev.get('sourceID')), who(ev.get('targetID')), ev['type']) for ev in buffs)
      print('-- enemy auras (ability, source, target, type): count, times')
      for (a, so, ta, ty), n in sorted(bc.items(), key=lambda kv: kv[0][0]):
          ts = [round(t(ev), 1) for ev in buffs if ev['abilityGameID'] == a and who(ev.get('sourceID')) == so and who(ev.get('targetID')) == ta and ev['type'] == ty]
          extra = [ev.get('stack') for ev in buffs if ev['abilityGameID'] == a and ev['type'] == ty and 'stack' in ev][:30]
          print(f'  {a} {names.get(a,"?")} [{so} -> {ta}] {ty}: {n}  {ts[:30]} stacks {extra}')
      print('-- boss energy (from its own casts, classResources)')
      for ev in casts:
          if who(ev.get('sourceID')).startswith("Nek'zali") and ev.get('classResources') and ev.get('resourceActor') == 1:
              print(f'  t={t(ev):.1f} {ev["abilityGameID"]} {names.get(ev["abilityGameID"],"?")} res={ev["classResources"]} hp={ev.get("hitPoints")} xy=({ev.get("x")},{ev.get("y")})')
      print('-- positions of adds (first sample per actor instance)')
      seen = set()
      for ev in casts + buffs:
          n = who(ev.get('sourceID'))
          if n in ('Echo of Jawae', 'Restless Amani', 'Latent Cultist', "Nek'zali the Soulcoiler", 'Soulcoil Well') and ev.get('resourceActor') == 1 and ev.get('x') is not None:
              k = (n, ev.get('sourceInstance'), ev['abilityGameID'])
              if k in seen: continue
              seen.add(k); print(f'  t={t(ev):.1f} {n}#{ev.get("sourceInstance")} {ev["abilityGameID"]} xy=({ev["x"]},{ev["y"]})')
      dc = collections.Counter((ev['abilityGameID'], who(ev.get('sourceID'))) for ev in dmg if ev['type'] == 'damage')
      print('-- damage to players by ability, source')
      for (a, so), n in dc.most_common(40):
          print(f'  {a} {names.get(a,"?")} [{so}]: {n}  first {[round(t(ev),1) for ev in dmg if ev["abilityGameID"]==a and ev["type"]=="damage"][:8]}')
      print('-- deaths')

if __name__ == '__main__':
    main()
