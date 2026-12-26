from wl import *
RES={20484:'Rebirth',61999:'Raise Ally',391054:'Intercession'}
for r in RUNS:
    try: f=ref(r);pl=f.players()
    except BaseException: continue
    fs=f.fs;pos=f.positions()
    for e in f.events('Casts','Friendlies',check=False):
        g=e.get('targetID')
        if e['type']=='cast' and e.get('abilityGameID') in RES and g in pl:
            t=fs(e['timestamp']);s=[x for x in pos.get(f'{g}.0',[]) if t-20<x[0]<t+7]
            print(r,level(r),RES[e['abilityGameID']],pl[g]['spec'],[(round(x[0]-t,2),round(100*x[4]/x[5]) if x[5] else x[4]) for x in s if x[0]>t-.3][:8])
