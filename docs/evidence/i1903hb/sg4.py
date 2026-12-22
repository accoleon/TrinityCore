import sys; sys.path.insert(0,'/tmp/gy'); from rl import *
for x in('26582959','27596246','27700909','24884139','26135323'):
    r,act,ab,pl,tk,df,de,ca,ce,h,own,t0=load(x)
    sh=[p for p,i in pl.items() if 'Shaman-Restoration' in i['spec']][0]
    c=[e for e in ca if e['sourceID']==sh and e['type']=='cast' and e['abilityGameID'] in(444995,108287,1221348)]
    print(x,Counter((e['abilityGameID']) for e in c),[(k,v) for k,v in act.items() if 'Surging' in str(v.get('name'))][:2], next(iter(c)) )
    ac=[r.fs(e['timestamp']) for e in de if 'Acid Rain' in str(ab.get(e['abilityGameID']))]
    hr=[r.fs(e['timestamp']) for e in h if e['abilityGameID'] in(73921,)or 'Healing Rain' in str(ab.get(e['abilityGameID']))]
    # rain heals (any) while no enemy event: idle seconds the totem still stands
    print('  healing rain pulses',len(hr),'first 130 s at',sorted({int(t) for t in hr if t<130}))
    print('  acid seconds <130',sorted({int(t) for t in ac if t<130}))
