import sys,json,collections as C
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903rc/tree/docs/evidence/i1903qs/readers'); from refs_lib import *
rf=mc.resolve_ref('26968381',wc); pl=rf.players(); p=rf.record['pulls'][-1]; a,b=p['fight_start_s'],p['fight_end_s']
h=[i for i,x in pl.items() if x['spec'].endswith('Holy')][0]
for e in rf.events('DamageTaken',lo_s=a,hi_s=b):
    t=rf.fs(e['timestamp'])-a
    if e['type']=='damage' and e['targetID']==h: print(round(t,1),e['abilityGameID'],'unmit',round(e.get('unmitigatedAmount',0)/1e3),'amt',round(e['amount']/1e3),'abs',round(e.get('absorbed',0)/1e3),'hp after',round(100*e.get('hitPoints',0)/max(1,e.get('maxHitPoints',1))),e.get('buffs'))
