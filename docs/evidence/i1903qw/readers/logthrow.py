import sys,importlib.machinery,importlib.util,collections as C
from pathlib import Path
ROOT=Path('/home/accoleon/wowmidnight'); sys.path[:0]=[str(ROOT/'tools/lib'),str(ROOT/'dev-tools/wowdb2')]
l=importlib.machinery.SourceFileLoader('mpc',str(ROOT/'tools/mplus-compare/mplus-compare'));s=importlib.util.spec_from_loader('mpc',l);mpc=importlib.util.module_from_spec(s);sys.modules['mpc']=mpc;l.exec_module(mpc)
cache=mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs')
for rid in('22980036','26968381'):
    r=mpc.resolve_ref(rid,cache);pl=r.players()
    ev=r.events('DamageTaken'); thr=[e for e in ev if e.get('abilityGameID')==1234734 and e['type']=='damage' and e.get('targetID') in pl]
    z=[(round(r.fs(e['timestamp'])),pl[e['sourceID']]['spec']) for e in r.events('Casts') if e.get('abilityGameID')==51052 and e['type']=='cast']
    print(rid,'Anti-Magic Zone casts (fight s)',z)
    if thr: print({k:thr[0].get(k) for k in thr[0]})
    w=[]
    for e in thr:
        t=r.fs(e['timestamp'])
        if not w or t-w[-1][0]>1: w.append((t,[]))
        mx=e.get('maxHitPoints') or 0
        w[-1][1].append((pl[e['targetID']]['spec'].split('-')[1][:5],round(100*(e.get('amount',0)+e.get('absorbed',0))/mx) if mx else (e.get('amount',0)+e.get('absorbed',0))//1000,round(100*e['hitPoints']/mx) if mx else None, 'dead' if e.get('overkill') else '', e.get('unmitigatedAmount',0)//1000))
    print('waves',len(w))
    for t,h in w: print(' ',round(t,1),h)
