# The debuffs players put on Restless Amani (261509) in Nek'zali fights: which slows, roots, stuns and knockbacks land.
# Run: WCL_RAW=<cache dir> python3 -I wcl_amani_cc.py code:fight ...
import sys, os, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wcl import q
from wcl_nekzali import FQ
PQ = ('query($c:String!,$f:[Int]!,$s:Float,$e:Float,$x:String){reportData{report(code:$c){'
      'events(fightIDs:$f,startTime:$s,endTime:$e,dataType:All,filterExpression:$x,limit:10000){data nextPageTimestamp}}}}')
total = collections.Counter()
for arg in sys.argv[1:]:
    code, fid = arg.split(':'); fid = int(fid)
    rep = q(FQ, {'c': code})['data']['reportData']['report']
    f = next(x for x in rep['fights'] if x['id'] == fid)
    names = {a['gameID']: a['name'] for a in rep['masterData']['abilities']}
    out, s = [], f['startTime']
    while s is not None:
        r = q(PQ, {'c': code, 'f': [fid], 's': s, 'e': f['endTime'], 'x': 'target.name = "Restless Amani" and type in ("applydebuff", "refreshdebuff")'})['data']['reportData']['report']['events']
        out += r['data']; s = r['nextPageTimestamp']
    c = collections.Counter((e['abilityGameID'], names.get(e['abilityGameID'], '?')) for e in out)
    total.update(c)
    print(f'{code}#{fid}: {sum(c.values())} debuffs on Restless Amani')
print('all fights:')
for (a, n), k in total.most_common(40):
    print(f'  {a} {n}: {k}')
