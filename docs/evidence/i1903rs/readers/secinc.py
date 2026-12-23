# the burner of the second incense in each log: its casts, buffs gained and position from 6 s before The Hoardmonger's death to 40 s after; the tank's first blow after the kill
import sys
exec(open('rog6.py').read().split("def run(")[0])
for rid in ('22980036','26968381','26976463','27177711','27217303','27263458'):
    r=m.resolve_ref(rid,c); pl=r.players(); own=r.owner(); act,names=r.master(); fs=lambda e:r.fs(e['timestamp'])
    dm=[e for e in m.ref_damage_events(r,0,1e9) if e.get('targetID') not in pl]
    B=[fs(e) for e in dm if act.get(e['targetID'],{}).get('gameID')==241812]; kill=max(B); b0=min(B)
    inc=[(fs(e),e.get('sourceID'),e['type']) for e in r.events('Casts') if 'Incense' in names.get(e['abilityGameID'],'') and fs(e)>kill-30]
    w=inc[0][1]; print('==',rid,'boss',round(b0),'to',round(kill,1),pl[w]['spec'],[(round(a-kill,1),t) for a,_,t in inc])
    tank=next(i for i,p in pl.items() if p['spec'].split('-')[1] in('Blood','Guardian','Brewmaster','Vengeance','Protection'))
    fb=min(fs(e) for e in dm if fs(e)>kill+3 ); tk=min(fs(e) for e in r.events('DamageTaken') if e.get('targetID') in pl and fs(e)>kill+3 and e.get('sourceID') not in pl)
    ft=min(fs(e) for e in dm if fs(e)>kill+3 and e.get('sourceID')==tank)
    print('  first blow by party +%.1f, by tank +%.1f, taken +%.1f'%(fb-kill,ft-kill,tk-kill))
    fw=[fs(e) for e in dm if (e.get('sourceID')==w or own.get(e.get('sourceID'))==w) and fs(e)<=kill+.5]; aw=[fs(e) for e in dm if (e.get('sourceID')==w or own.get(e.get('sourceID'))==w) and fs(e)>kill+3]
    print('  burner last boss blow %.1f, first blow after +%.1f'%(max(fw)-kill if fw else -99,min(aw)-kill))
    print('  casts',[(round(fs(e)-kill,1),names.get(e['abilityGameID'],e['abilityGameID'])) for e in r.events('Casts') if e.get('sourceID')==w and kill-6<fs(e)<kill+42 and e['type']=='cast'])
    try: print('  buffs',[(round(fs(e)-kill,1),e['type'][:5],names.get(e['abilityGameID'],e['abilityGameID'])) for e in r.events('Buffs','Friendlies',kill-6,kill+42) if e.get('targetID')==w and kill-6<fs(e)<kill+42 and e['type'] in('applybuff','removebuff')][:60])
    except BaseException as x: print('  no buffs cached',str(x)[-90:])
    P=r.positions().get(f'{w}.0',[]); print('  pos',[(round(v[0]-kill,1),round(v[2]),round(-v[1])) for v in P if kill-8<v[0]<kill+42][:60])
    P=r.positions().get(f'{tank}.0',[]); print('  tank',[(round(v[0]-kill,1),round(v[2]),round(-v[1])) for v in P if kill-3<v[0]<kill+32][::3][:30])
