import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib')
import refs_lib as R, json, wcl
w=wcl.GuardedWcl(R.mc.runtime_root()/'cache'/'warcraftlogs',reserve=300)
runs=json.load(open('runs.json'))['runs']
X=[('nMqTCFLx9XH31vG6',14),('VqtQ1w4mBkYLD68A',29)]+[(r['code'],r['fight']) for r in runs if isinstance(r,dict)]
out={}
for c,f in X:
    e=w.query('{ reportData { report(code: "%s") { events(dataType: CombatantInfo, fightIDs: [%d], limit: 100) { data } } } }'%(c,f))['reportData']['report']['events']['data']
    d=[x for x in e if x.get('specID')==250]
    if not d: print(c,'none',len(e)); continue
    d=d[0]; out[c]=d
    print(c,{k:v for k,v in d.items() if isinstance(v,(int,float))}, 'ench',[(g['id'],g.get('permanentEnchant'),g.get('bonusIDs')) for g in d['gear'] if g.get('permanentEnchant')][:12],'auras',[a.get('name') for a in d.get('auras',[])])
json.dump(out,open('ci.json','w'))
