exec(open('rog6.py').read().split("def run(")[0])
for rid in ('26968381','22980036','26976463','27177711','27217303','27263458'):
    try:
        r=m.resolve_ref(rid,c); pl=r.players(); act,names=r.master()
        ev=sorted(r.events('Buffs'),key=lambda e:e['timestamp'])
    except Exception as x: print(rid,x); continue
    dm=m.ref_damage_events(r,0,1e9); t0=min(e['timestamp'] for e in dm)
    hb=[e['timestamp'] for e in dm if act.get(e['targetID'],{}).get('gameID')==241812]
    app=[e for e in ev if e['abilityGameID']==1271545 and e['type'] in('applybuff','refreshbuff')]
    print(rid,'Hoardmonger',round((min(hb)-t0)/1e3),round((max(hb)-t0)/1e3),[ (round((e['timestamp']-t0)/1e3),pl.get(e['targetID'],{}).get('spec','?'),e['type'][:5]) for e in app][:14])
    rm=[round((e['timestamp']-t0)/1e3) for e in ev if e['abilityGameID']==1271545 and e['type']=='removebuff'][:8]; print('   removed',rm)
    # casts near applying
    for e in r.events('Casts'):
        n=names.get(e['abilityGameID'],'')
        if 'Incense' in n or 'ncense' in n: print('   cast',round((e['timestamp']-t0)/1e3),pl.get(e.get('sourceID'),{}).get('spec'),n,e['type'])
