import sys,importlib.machinery,importlib.util,json,collections as C,statistics as st,sqlite3,os
from pathlib import Path
ROOT=Path('/home/accoleon/wowmidnight'); sys.path.insert(0,str(ROOT/'tools/lib'))
l=importlib.machinery.SourceFileLoader('mpc',str(ROOT/'tools/mplus-compare/mplus-compare')); s=importlib.util.spec_from_loader('mpc',l); mpc=importlib.util.module_from_spec(s); l.exec_module(mpc)
r=mpc.resolve_ref('26582959',mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs')); A,B=1295,1398

N=C.defaultdict(C.Counter); W=[(923,1140),(1301,1397),(1438,1646)]; big=C.defaultdict(C.Counter); secs=sum(b-a for a,b in W); cnt=C.Counter(); sd=0; sdt=0
for a in range(0,1830,30):
    for e in r.events('DamageDone','Friendlies',a,a+30):
        if e.get('sourceID')==4 and e['type']=='damage' and e.get('hitType') in(1,2):
            t=r.fs(e['timestamp']); k=e['abilityGameID']; N[k][e['hitType']]+=1
            if any(x<=t<=y for x,y in W):
                big[k][e['hitType']]+=1
for k in(1,12294,260798,1269383,1464,7384,845,50622,445579,446005,262115,388539,1306624,167105):
    n=sum(N[k].values()); p=N[k][2]/n; print(k,'run crit',round(p,2),'+-',round((p*(1-p)/n)**.5,2),n,'| boss windows hits/min',round(60*sum(big[k].values())/secs,1),'crit',round(big[k][2]/max(1,sum(big[k].values())),2))
