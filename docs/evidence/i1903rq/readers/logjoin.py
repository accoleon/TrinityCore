exec(open('rog6.py').read().split("def run(")[0])
for rid in ('26968381','26976463','27177711','27217303','27263458'):
    r=m.resolve_ref(rid,c); pl=r.players(); own=r.owner(); act,names=r.master()
    dm=[e for e in m.ref_damage_events(r,0,1e9) if e.get('targetID') not in pl]; fs=lambda e:r.fs(e['timestamp'])
    hb=[fs(e) for e in dm if act.get(e['targetID'],{}).get('gameID')==241812]; kill=max(hb)
    inc=[(fs(e),pl.get(e.get('sourceID'),{}).get('spec','?').split('-')[1]) for e in r.events('Casts') if 'Incense' in names.get(e['abilityGameID'],'') and e['type']=='cast']
    out=[]
    for ref,(ti,who) in ((min(fs(e) for e in dm),inc[0]),(kill,inc[1])):
        first={}
        for e in dm:
            t=fs(e)
            if t>ref+(.0 if ref!=kill else 3): first.setdefault((e['targetID'],e.get('targetInstance')),t)
        ts=sorted(first.values()); t8=ts[7]
        J={}
        for i,q in pl.items():
            h=[(fs(e),(e['targetID'],e.get('targetInstance'))) for e in dm if (e.get('sourceID')==i or own.get(e.get('sourceID'))==i) and ref<fs(e)<t8+60]
            J[q['spec'].split('-')[1][:6]]=next((round(t-t8) for t,_ in h if len({g for u,g in h if t<=u<t+3})>=6),None)
        out.append((f'ref {ref:.0f} incense +{ti-ref:.0f} {who} | 8 struck +{t8-ref:.0f} | joins after 8',J))
    print(rid,*out,sep='\n   ')
