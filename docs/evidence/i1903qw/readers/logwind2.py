import sys,importlib.machinery,importlib.util,collections as C,math
from pathlib import Path
ROOT=Path('/home/accoleon/wowmidnight'); sys.path[:0]=[str(ROOT/'tools/lib'),str(ROOT/'dev-tools/wowdb2')]
l=importlib.machinery.SourceFileLoader('mpc',str(ROOT/'tools/mplus-compare/mplus-compare'));s=importlib.util.spec_from_loader('mpc',l);mpc=importlib.util.module_from_spec(s);sys.modules['mpc']=mpc;l.exec_module(mpc)
cache=mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs')
for rid in('22980036','26968381'):
    r=mpc.resolve_ref(rid,cache);pl=r.players(); O=7.1
    tk=[e for e in r.events('DamageTaken') if e['type']=='damage' and e.get('targetID') in pl]
    W=[e for e in tk if e['abilityGameID']==1252825]; print(rid,'Harsh Winds ticks',len(W))
    ph=[]
    for e in W:
        t=r.fs(e['timestamp'])-O
        if not ph or t-ph[-1][1]>8: ph.append([t,t,C.Counter(),[]])
        ph[-1][1]=t; ph[-1][2][pl[e['targetID']]['spec'].split('-')[1][:5]]+=1; mx=e.get('maxHitPoints') or 0; ph[-1][3].append(round(100*(e.get('amount',0)+e.get('absorbed',0))/mx,1) if mx>1000 else (e.get('amount',0)+e.get('absorbed',0)))
    for p in ph: print('  ',round(p[0]),round(p[1]-p[0],1),dict(p[2]),p[3][:14])
    pos=r.positions(); P={v['spec'].split('-')[1][:5]:pos.get(f'{k}.0',[]) for k,v in pl.items()}
    a,b=(467,770) if rid=='22980036' else (506,870)
    print('  tank walk',[(round(v[0]-O),round(v[2]),round(-v[1])) for v in P['Blood'] if a<=v[0]-O<=b][::6][:60])
