# Latent Cultist (1288554 areatrigger debuff, 1292899 burst) against Essence Rend (1287434 removals) and Invoke casts.
# Run: WCL_RAW=<cache dir> python3 -I wcl_latent.py code:fight ...
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wcl import q
from wcl_nekzali import FQ
PQ = ('query($c:String!,$f:[Int]!,$s:Float,$e:Float,$x:String){reportData{report(code:$c){'
      'events(fightIDs:$f,startTime:$s,endTime:$e,dataType:All,filterExpression:$x,limit:10000){data nextPageTimestamp}}}}')
for arg in sys.argv[1:]:
    code, fid = arg.split(':'); fid = int(fid)
    rep = q(FQ, {'c': code})['data']['reportData']['report']
    f = next(x for x in rep['fights'] if x['id'] == fid)
    s0 = f['startTime']; t = lambda ev: round((ev['timestamp'] - s0) / 1000.0, 1)
    out, s = [], s0
    while s is not None:
        r = q(PQ, {'c': code, 'f': [fid], 's': s, 'e': f['endTime'], 'x': 'ability.id in (1288554,1292899,1287434,1299673,1290003,1295124)'})['data']['reportData']['report']['events']
        out += r['data']; s = r['nextPageTimestamp']
    pick = lambda a, ty: sorted({t(e) for e in out if e['abilityGameID'] == a and e['type'] == ty})
    lat = pick(1288554, 'applydebuff'); first = []
    for x in lat:
        if not first or x - first[-1] > 6: first.append(x)
    print(f'{code}#{fid}: Ritual {pick(1295124, "begincast")} Uncoiling {pick(1290003, "applybuff")} Invoke cast {pick(1299673, "cast")}')
    print(f'   Essence Rend removed {pick(1287434, "removedebuff")}')
    print(f'   Latent Cultist burst {pick(1292899, "damage")}; area debuff first applications (6 s groups) {first}')
