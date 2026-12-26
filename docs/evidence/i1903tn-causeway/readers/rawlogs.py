"""rawlogs.py OUT RUN...: the stored log events of raider.io runs from the local Warcraft Logs cache, in the form norm.py reads."""
import importlib.machinery,sys,types,pickle
from concurrent.futures import ProcessPoolExecutor
ROOT='/home/accoleon/wowmidnight/tools/'
sys.path[:0]=[ROOT+'lib',ROOT+'mplus-compare',ROOT+'mplus-run']
L=importlib.machinery.SourceFileLoader('mc',ROOT+'mplus-compare/mplus-compare')
mc=types.ModuleType('mc'); mc.__file__=L.path; sys.modules['mc']=mc
exec(compile(open(L.path).read(),L.path,'exec'),mc.__dict__)
def one(a):
    out,r=a; f=mc.resolve_ref(r,mc.WclCache(mc.runtime_root()/'cache'/'warcraftlogs')); act,ab=f.master(); T={}
    for ty,h in (('DamageDone','Friendlies'),('DamageTaken','Friendlies'),('Healing','Friendlies'),('Casts','Friendlies'),('Casts','Enemies'),('Interrupts','Friendlies'),('Deaths','Friendlies'),('Deaths','Enemies'),('Buffs','Friendlies'),('Debuffs','Friendlies'),('Debuffs','Enemies')):
        try: T[ty,h]=list(f.events(ty,h,-9,2100,check=False))
        except BaseException as x: T[ty,h]=[]; print(r,ty,h,repr(x)[:120])
    e=next(e for e in T['Casts','Friendlies']); zero=e['timestamp']-f.fs(e['timestamp'])*1000
    pickle.dump(dict(T=T,act=act,ab=ab,pl=f.players(),zero=zero),open(f'{out}/{r}.pkl','wb')); return r,{k[0][:8]+k[1][0]:len(v) for k,v in T.items()}
if __name__=='__main__':
    with ProcessPoolExecutor(9) as p:
        for x in p.map(one,[(sys.argv[1],r) for r in sys.argv[2:]]): print(*x,flush=True)
