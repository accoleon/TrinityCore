# Every event of the named abilities in Nek'zali fights, both hostilities (filterExpression ability.id in (...)): who, at whom, when.
# Run: WCL_RAW=<cache dir> python3 -I wcl_ability_probe.py <ability,ability,...> code:fight ...
import sys, os, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wcl import q
from wcl_nekzali import FQ
PQ = ('query($c:String!,$f:[Int]!,$s:Float,$e:Float,$x:String){reportData{report(code:$c){'
      'events(fightIDs:$f,startTime:$s,endTime:$e,dataType:All,filterExpression:$x,limit:10000){data nextPageTimestamp}}}}')
abilities = [int(a) for a in sys.argv[1].split(',')]
for arg in sys.argv[2:]:
    code, fid = arg.split(':'); fid = int(fid)
    rep = q(FQ, {'c': code})['data']['reportData']['report']
    f = next(x for x in rep['fights'] if x['id'] == fid)
    actors = {a['id']: a for a in rep['masterData']['actors']}
    who = lambda i: actors.get(i, {}).get('name', 'player' if i not in (None, -1) else '-')
    s0 = f['startTime']; t = lambda ev: round((ev['timestamp'] - s0) / 1000.0, 1)
    print(f'=== {code}#{fid} difficulty={f["difficulty"]} length={(f["endTime"]-s0)/1000:.1f}s')
    allout, s = [], s0
    expr = 'ability.id in (' + ','.join(map(str, abilities)) + ')'
    while s is not None:
        r = q(PQ, {'c': code, 'f': [fid], 's': s, 'e': f['endTime'], 'x': expr})['data']['reportData']['report']['events']
        allout += r['data']; s = r['nextPageTimestamp']
    for a in abilities:
        out = [e for e in allout if e.get('abilityGameID') == a]
        c = collections.defaultdict(list)
        for e in out:
            c[(e['type'], who(e.get('sourceID')), who(e.get('targetID')))].append(t(e))
        print(f'  {a}: {len(out)} events')
        for k, ts in sorted(c.items(), key=lambda kv: kv[1][0]):
            print(f'    {k} x{len(ts)}: {ts[:20]}')
