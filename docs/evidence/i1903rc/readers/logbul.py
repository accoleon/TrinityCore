import sys,json,collections as C
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903rc/tree/docs/evidence/i1903qs/readers'); from refs_lib import *
for id in ('26968381','22980036'):
    rf=mc.resolve_ref(id,wc); pl=rf.players(); p=rf.record['pulls'][-1]; a,b=p['fight_start_s'],p['fight_end_s']
    h=[i for i,x in pl.items() if x['spec'].endswith('Holy')][0]
    for dt in ('Buffs','Casts','Healing','Summons'):
        try: ev=list(rf.events(dt,lo_s=a,hi_s=b,extra_ok=True,check=False))
        except BaseException as x: print(dt,'no',x); continue
        print(id,dt,len(ev),C.Counter(e['type'] for e in ev))
        for e in ev:
            if (e.get('abilityGameID') in (432496,432607,432459,432472,1239002)) and e.get('targetID')==h or e.get('abilityGameID') in (432459,): print(' ',round(rf.fs(e['timestamp'])-a,1),dt,e['type'],e['abilityGameID'],pl.get(e.get('targetID'),{}).get('spec'),e.get('amount'),e.get('absorb'),e.get('absorbed'),e.get('attackerID') and e.get('extraAbilityGameID'))
