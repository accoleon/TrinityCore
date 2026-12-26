"""Earthquake 1247367 / patch: logs v wave. Hits a fight minute, share of max health, and totems near a patch."""
import pickle,collections as C,math,statistics as S,sys
import os
for x in ('24460440','23351536','23320902','24953478','26582959','26019547','27677950'):
    d=pickle.load(open(f'/tmp/qe/log-{x}.pkl','rb')); T=d['T']; z=d['zero']; ab=d['ab']; act=d['act']; pl=d['pl']
    ids={i for i,a in act.items() if a.get('gameID')==244889}; ti={i for i,a in act.items() if a.get('gameID')==272074}
    q=[e for e in T['DamageTaken','Friendlies'] if e.get('abilityGameID') in(1247366,1247367)]
    pc=[100*(e.get('amount',0)+e.get('absorbed',0))/e['maxHitPoints'] for e in q if e.get('maxHitPoints')]
    boss=[e['timestamp'] for e in T['DamageDone','Friendlies'] if e.get('targetID') in ids]
    c=[e for e in T['Casts','Enemies'] if e.get('abilityGameID') in(1296722,1247366,1309925)]
    f=[e for e in T['DamageTaken','Friendlies'] if e.get('abilityGameID')==1309931]
    fp=[100*(e.get('unmitigatedAmount') or e.get('amount',0)+e.get('absorbed',0))/e['maxHitPoints'] for e in f if e.get('maxHitPoints')]
    dth=[e for e in T['Deaths','Friendlies'] if boss and boss[0]<=e['timestamp']<=boss[-1]]
    print(x,'boss s',round((boss[-1]-boss[0])/1000) if boss else None,'quake hits',len(q),'pct',[round(v) for v in pc][:14],'casts',C.Counter((e['abilityGameID'],e['type']) for e in c),'flames',len(f),'pct unmit',round(S.median(fp)) if fp else None,'deaths',len(dth))
