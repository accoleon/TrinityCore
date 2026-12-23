import sys,json,collections as C
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903rc/tree/docs/evidence/i1903qs/readers'); from refs_lib import *
for id in ('26968381','22980036'):
    rf=mc.resolve_ref(id,wc); pl=rf.players(); act,names=rf.master(); p=rf.record['pulls'][-1]; a,b=p['fight_start_s'],p['fight_end_s']
    h=[i for i,x in pl.items() if x['spec'].endswith('Holy')][0]
    for e in rf.events('Healing',lo_s=a-5,hi_s=b,extra_ok=True):
        t=rf.fs(e['timestamp'])-a
        if e['type']=='absorbed' and e.get('extraAbilityGameID')==1242887: print(id,round(t,1),'target',pl.get(e['targetID'],{}).get('spec'),'by',pl.get(e['sourceID'],{}).get('spec'),e['abilityGameID'],names.get(e['abilityGameID']),e['amount'])
    c=[(round(t-a,1),names.get(x,x),x) for t,x,_,_ in mc.ref_player_casts(rf,a-6,b)[h]]
    print(id,'HOLY casts',[x for x in c if x[2] in (498,642,31821,633,6940,1022,148039,31884,216331,375576,114165,432459,432472,1241511,20594) or 'ulwark' in str(x[1]) or 'rmament' in str(x[1]) or 'arrier' in str(x[1])]); print(C.Counter(x[1] for x in c)); print(c)
