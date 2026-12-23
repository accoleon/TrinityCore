import sys,os,importlib.util,importlib.machinery,collections as C
from pathlib import Path
R="/home/accoleon/wowmidnight"; sys.path[:0]=[R+"/tools/lib",R+"/tools/mplus-compare",R+"/dev-tools/wowdb2"]
l=importlib.machinery.SourceFileLoader("mc",R+"/tools/mplus-compare/mplus-compare"); s=importlib.util.spec_from_loader("mc",l); m=importlib.util.module_from_spec(s); sys.modules["mc"]=m; l.exec_module(m)
for rid,lv in(("22980036",21),("26968381",24)):
    r=m.resolve_ref(rid,m.WclCache(m.runtime_root()/'cache'/'warcraftlogs')); A,_=r.master(); 
    mx=C.defaultdict(C.Counter); f=0
    for e in r.events('DamageDone'):
        if f<1 and e['type']=='damage': print({k:e[k] for k in list(e)[:30]}); f+=1
        a=A.get(e.get('targetID'),{}); g=a.get('gameID')
        if g in(241869,241874,241872,241911,241876,250478,244100): mx[g][e.get('maxHitPoints') or 0]+=1
    print(rid,lv,{g:v.most_common(3) for g,v in mx.items()})
