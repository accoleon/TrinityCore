import json, pathlib, sys
root = pathlib.Path('/home/accoleon/wowmidnight')
sys.path.insert(0, str(root / 'tools' / 'lib'))
import wcl as wcllib
code, fight, actor = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
c = wcllib.Wcl(pathlib.Path.home() / 'wowmidnight-runtime/cache/warcraftlogs')
r = c.query('{ reportData { report(code: "%s") { fights(fightIDs:[%d]){startTime endTime} events(fightIDs: [%d], sourceID: %d, dataType: Casts, includeResources: true, limit: 2000) { data } } } }' % (code, fight, fight, actor))
rep = (r.get('data') or r)['reportData']['report']
st = rep['fights'][0]['startTime']
names={20473:'HS',85222:'LoD',156322:'EF',19750:'FoL',82326:'HL',275773:'Judg',375576:'DT',200025:'BoV',415091:'SotR',53600:'SotR',85673:'WoG',1241413:'HoW',31884:'AW',432459:'Bulwark',432472:'SacW'}
for e in rep['events']['data']:
    if e.get('type')!='cast': continue
    a=e.get('abilityGameID'); n=names.get(a,str(a))
    tgt=e.get('targetID'); hp=e.get('hitPoints'); mhp=e.get('maxHitPoints')
    pct = f"{100*hp/mhp:5.1f}" if hp and mhp else '  -  '
    print(f"{(e['timestamp']-st)/1000:7.1f} {n:8} src_hp {pct} x={e.get('x')} y={e.get('y')} tgt={tgt} hp={e.get('classResources')}")
