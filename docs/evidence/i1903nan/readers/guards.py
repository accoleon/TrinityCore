"""Defensives and healing cooldowns of a log in Nanea's fight, seconds from the totems' cast begin (nearest V( in -12..+20)."""
import pickle,sys,collections as C
W={871:'Shield Wall',12975:'Last Stand',118038:'Die by the Sword',97462:'Rallying Cry',1966:'Feint',5277:'Evasion',31224:'Cloak',185311:'Crimson Vial',198589:'Blur',196718:'Darkness',22812:'Barkskin',61336:'Surv. Instincts',22842:'Frenzied Reg',108271:'Astral Shift',98008:'Spirit Link',108280:'Healing Tide',114052:'Ascendance',198838:'Earthen Wall',207399:'Ancestral Prot',378081:"Nature's Swiftness",1291894:'VESSEL',47585:'Dispersion',19236:'Desperate Prayer',586:'Fade',15286:'Vampiric Embrace',31821:'Aura Mastery',633:'Lay on Hands',498:'Divine Prot',642:'Divine Shield',31884:'Avenging Wrath',6940:'Sacrifice',115203:'Fort Brew',322507:'Celestial Brew',116849:'Cocoon',48792:'IBF',48707:'AMS',51052:'AMZ',55233:'Vamp Blood',49028:'DRW',1234768:'pot',1064:'Chain Heal',77472:'HW',8004:'HS',61295:'Rip',73920:'HR',5394:'HST',197995:'Wellspring',443454:'Anc Swift',108281:'AG',378270:'DRE'}
for f in sys.argv[1:]:
    d=pickle.load(open(f,'rb')); T=d['T']; act=d['act']; z=d['zero']; pl=d['pl']; ab=d['ab']
    ids={i for i,a in act.items() if a.get('gameID')==244889}
    V=[e['timestamp'] for e in T['Casts','Enemies'] if e.get('sourceID') in ids and e['abilityGameID']==1309925 and e['type']=='begincast']
    print('==',f[-12:-4],{i:(act[i].get('icon'),act[i].get('name','')[:4]) for i in pl if i in act})
    for v in V:
        c=[((e['timestamp']-v)/1000,W[e['abilityGameID']],(act.get(e['sourceID'],{}).get('icon') or act.get(e['sourceID'],{}).get('subType') or '')[:9]) for e in T['Casts','Friendlies'] if e['type']=='cast' and e['abilityGameID'] in W and -4<(e['timestamp']-v)/1000<13]
        print(' V(',round((v-z)/1000),' '.join(f'{t:+.1f}:{n}/{s}' for t,n,s in c))
