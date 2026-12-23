import pickle,collections as C,sys,re
exec(open('tl.py').read().split('for t,g,f,ty')[0].split('CD=')[1].join(['CD=','']) if 0 else '')
CD={498:'DivProt',642:'DivShield',6940:'Sac',1022:'BoP',633:'LoH',31821:'AuraMast',97462:'Rally',51052:'AMZ',48707:'AMS',118038:'DbtS',108271:'Astral',5277:'Evasion',1966:'Feint',31224:'Cloak',185311:'Vial',20594:'Stonefm',65116:'Stonefm',55233:'VBlood',48792:'IBF',49028:'DRW',98008:'SLT',108280:'HTT',114052:'Asc',31884:'Wings',207399:'APT',198103:'EarthEl',432459:'Armam',432472:'Armam',375576:'DivToll',49039:'Lichb',194679:'RuneTap',219809:'Tombst',48743:'DPact',108281:'AncGuid',202168:'ImpVic',23920:'SpRefl',190456:'IgnPain',212295:'x',327574:'SacPact',5512:'HStone',31850:'x',148039:'BarrFaith',114165:'HolyPrism',200652:'Tyr',388007:'BlSummer',216331:'AvCrus',192077:'WindRush',378773:'GrPurge',974:'EarthSh',36554:'x',59628:'x',1856:'Vanish',114018:'Shroud',1271884:'pot',1295247:'pot'}
L=pickle.load(open('refn.pkl','rb')); ks=set(sys.argv[2].split(',')) if len(sys.argv)>2 else None
def sp(x): return {'Blood':'DK ','Holy':'HP ','Arms':'ARM','Elemental':'ELE','Subtlety':'SUB'}.get(x,x)
names=C.Counter()
for r in L[int(sys.argv[1]):int(sys.argv[1])+1] if len(sys.argv)>1 else L:
    a=r['a']; T=lambda e:(e['timestamp']-a)/1000
    print('=====',r['lv'],r['code'],r['fight'],f"{(r['b']-a)/1000:.0f} s")
    rows=[]
    for e in r['ev']['Casts/F']:
        if e.get('sourceID') in r['spec'] and e['type']=='cast':
            s=e['abilityGameID']; names[s]+=1
            if s in CD: rows.append((T(e),f"{sp(r['spec'][e['sourceID']])} CAST {CD[s]} -> {sp(r['spec'].get(e.get('targetID'),''))}"))
    for e in r['ev']['Casts/E']:
        if e['abilityGameID'] in (1242860,1297792,1297797,1243002) and e['type']=='begincast' or e['abilityGameID']==1243002 and e['type']=='cast': rows.append((T(e),f"-- BOSS {({1242860:'Maul',1297792:'Onslaught',1297797:'Slam',1243002:'Fury'})[e['abilityGameID']]}"))
    for e in r['ev']['DamageTaken/F']:
        if e.get('targetID') not in r['spec'] or e['type']!='damage': continue
        if e['abilityGameID'] in (1242887,1297793,1255577,1243408,1297797,1262253,6940):
            m=e.get('maxHitPoints') or 1
            rows.append((T(e),f"{sp(r['spec'][e['targetID']])} hit {e['abilityGameID']} -{100*e.get('amount',0)/m:3.0f}% abs {100*(e.get('absorbed') or 0)/m:3.0f} raw {(e.get('unmitigatedAmount') or 0)/1e6:.2f}M -> {100*(e.get('hitPoints') or 0)/m:3.0f}% max {m/1e6:.2f}M {'OVERKILL' if e.get('overkill') else ''}{' tick' if e.get('tick') else ''} ({e.get('x',0)/100:.0f},{e.get('y',0)/100:.0f})"))
    for e in r['ev']['Deaths/F']: rows.append((T(e),f"{sp(r['spec'].get(e.get('targetID'),''))} DIED"))
    for t,s in sorted(rows):
        if t>-15: print(f"{t:7.2f} {s}")
