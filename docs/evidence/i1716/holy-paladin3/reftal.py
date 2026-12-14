import json, pathlib, sys
root = pathlib.Path('/home/accoleon/wowmidnight')
sys.path.insert(0, str(root / 'tools' / 'lib'))
import wcl as wcllib
c = wcllib.Wcl(pathlib.Path.home() / 'wowmidnight-runtime/cache/warcraftlogs')
out={}
for code,fight,actor in [('Qd8PDF6ZC7MtLWXG',22,324),('YrXcwT3CxzbGtPQg',1,9),('YrXcwT3CxzbGtPQg',1,13)]:
    r = c.query('{ reportData { report(code: "%s") { events(fightIDs:[%d], sourceID:%d, dataType: CombatantInfo, limit: 5) { data } } } }' % (code, fight, actor))
    ev=(r.get('data') or r)['reportData']['report']['events']['data']
    tt = ev[0].get('talentTree') or []
    out[f'{code}#{fight}/{actor}'] = sorted(set(t['id'] for t in tt))
json.dump(out, open('/tmp/i1716hp3/reftal.json','w'))
for k,v in out.items(): print(k, len(v))
