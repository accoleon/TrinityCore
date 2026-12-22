"""buffs.py : the auras 432502 and 432496 in the logged run: applications, seconds up per wielder, Sacred Weapon volleys per wielder minute."""
import importlib.machinery, importlib.util, sys, collections as C
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib')
l=importlib.machinery.SourceFileLoader('mc','/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); l.exec_module(mc)
ref=mc.resolve_ref('nMqTCFLx9XH31vG6#14',mc.WclCache(mc.runtime_root()/'cache'/'warcraftlogs')); E=ref.events('Buffs','Friendlies'); actors,_=ref.master()
for ab in (432502,432496,1239091,434255,433550,1271436):
    on={};up=0;up170=0;n=C.Counter();S=[]
    for e in E:
        if e.get('abilityGameID')!=ab: continue
        t=ref.fs(e['timestamp']);k=(e['targetID']);n[e['type']]+=1
        if e['type']=='applybuff': on[k]=t; S.append((round(t),k))
        elif e['type']=='removebuff':
            a=on.pop(k,None)
            if a is not None: up+=t-a; up170+=max(0,min(t,170)-min(a,170))
            S.append((round(t),-k))
    print(ab,dict(n),'up s',round(up),'first 170',round(up170),S[:24])
