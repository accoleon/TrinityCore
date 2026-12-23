# every Warding Incense application of the logs: who receives it, and since when each member fights (its first blow dealt or taken in the 12 s before, without a gap over 5 s)
exec(open('rog6.py').read().split("def run(")[0])
for rid in ('22980036','26968381','26976463','27177711','27217303','27263458'):
    r=m.resolve_ref(rid,c); pl=r.players(); own=r.owner(); act,names=r.master(); fs=lambda e:r.fs(e['timestamp'])
    dm=[e for e in m.ref_damage_events(r,0,1e9) if e.get('targetID') not in pl]; tk=r.events('DamageTaken')
    for x in [e for e in r.events('Casts') if 'Incense' in names.get(e['abilityGameID'],'') and e['type']=='cast']:
        t=fs(x)
        try: ev=[e for e in r.events('Buffs','Friendlies',t-3,t+8) if e['abilityGameID']==1271545]
        except BaseException: print(rid,round(t,1),'buffs not cached'); continue
        print(rid,round(t,1),'burner',pl[x['sourceID']]['spec'])
        for i,p in pl.items():
            f=sorted([fs(e) for e in dm if (e.get('sourceID')==i or own.get(e.get('sourceID'))==i) and t-15<fs(e)<t+15]+[fs(e) for e in tk if e.get('targetID')==i and t-15<fs(e)<t+15 and act.get(e.get('sourceID'),{}).get('gameID')])
            print('    ',p['spec'],[(round(fs(e)-t,2),e['type']) for e in ev if e.get('targetID')==i],'blows',[round(q-t,1) for q in f if q<t][-3:],'|',[round(q-t,1) for q in f if q>t][:2])
