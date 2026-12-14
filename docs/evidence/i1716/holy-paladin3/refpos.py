import json, pathlib, sys, math
root = pathlib.Path('/home/accoleon/wowmidnight')
sys.path.insert(0, str(root / 'tools' / 'lib'))
import wcl as wcllib
c = wcllib.Wcl(pathlib.Path.home() / 'wowmidnight-runtime/cache/warcraftlogs')
code, fight, actor = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
q='{ reportData { report(code: "%s") { fights(fightIDs:[%d]){startTime} events(fightIDs: [%d], %s, includeResources: true, limit: 10000) { data } } } }'
rep=(lambda r:(r.get('data') or r)['reportData']['report'])(c.query(q % (code, fight, fight, 'sourceID: %d, dataType: DamageDone' % actor)))
st=rep['fights'][0]['startTime']
# melee swings (ability 1) and Judgment hits with the target's position from the damage event
from collections import Counter
cnt=Counter(); d=[]
for e in rep['events']['data']:
    if e.get('type')!='damage': continue
    cnt[e.get('abilityGameID')]+=1
print('damage events by ability', cnt.most_common(12))
# own position at casts vs boss position at boss casts
rep2=(lambda r:(r.get('data') or r)['reportData']['report'])(c.query(q % (code, fight, fight, 'sourceID: %d, dataType: Casts' % actor)))
mine=[(e['timestamp'],e['x'],e['y']) for e in rep2['events']['data'] if 'x' in e]
bossid=int(sys.argv[4])
boss=[(e['timestamp'],e['x'],e['y']) for e in rep['events']['data'] if e.get('type')=='damage' and 'x' in e and e.get('targetID')==bossid and e.get('abilityGameID') not in (81297,)]
print('own cast positions', len(mine), 'boss positions', len(boss))
import bisect
bt=[b[0] for b in boss]; ds=[]
for t,x,y in mine:
    i=bisect.bisect_left(bt,t); i=min(max(i,0),len(boss)-1)
    _,bx,by=boss[i]
    if abs(boss[i][0]-t)>3000: continue
    ds.append(math.hypot(x-bx,y-by)/100)
ds.sort()
print('distance to boss (yd) at own casts: median %.1f p25 %.1f p75 %.1f max %.1f; within 8 yd %d/%d' % (ds[len(ds)//2], ds[len(ds)//4], ds[3*len(ds)//4], ds[-1], sum(1 for x in ds if x<=8), len(ds)))
sw=collections_ = __import__('collections').Counter((e.get('abilityGameID'), e.get('targetID')) for e in rep['events']['data'] if e.get('type')=='damage' and e.get('abilityGameID') in (1,415091,275773))
print('melee swing / Shield of the Righteous / Judgment hits by target id:', sorted(sw.items()))
