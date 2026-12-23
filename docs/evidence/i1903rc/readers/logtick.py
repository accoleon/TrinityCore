import sys
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903rc/tree/docs/evidence/i1903qs/readers'); from refs_lib import *
# each 432607 absorb event on the healer against first amount + 22k-ish ticks since the last time it was used up
for id in ('26968381','22980036'):
    rf=mc.resolve_ref(id,wc); pl=rf.players(); p=rf.record['pulls'][-1]; a,b=p['fight_start_s'],p['fight_end_s']
    h=[i for i,x in pl.items() if x['spec'].endswith('Holy')][0]
    ev=[e for dt in('Buffs','Healing') for e in rf.events(dt,lo_s=a,hi_s=b,extra_ok=True,check=False) if e.get('targetID')==h and e.get('abilityGameID') in(432496,432607)]
    for e in sorted(ev,key=lambda e:e['timestamp']):
        if e['type'] in('refreshbuff','applybuff','removebuff','absorbed'): print(id,round(rf.fs(e['timestamp'])-a,1),e['type'],e['abilityGameID'],{k:v for k,v in e.items() if k in('amount','absorb','extraAbilityGameID','overheal')})
