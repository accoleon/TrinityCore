import sys,pickle
from lib import *
def one(x):
    try: return two(x)
    except Exception as e: return x,str(e)[:80]
def two(x):
    r=ref(x); act,ab=r.master(); pl=r.players(); out={}
    T={(t,h):r.events(t,h,check=False,extra_ok=True) for t in ('Casts','DamageTaken','DamageDone','Deaths','Buffs','Debuffs','Interrupts','Summons') for h in ('Friendlies','Enemies')}
    d=dict(ref=x,act=act,pl=pl,ab=ab,zero=r.zero_ms,end=r.fs(r.end_ms),T=T,pos=r.positions())
    pickle.dump(d,open(f'log-{x}.pkl','wb')); return x,{k:len(v) for k,v in T.items() if v}
if __name__=='__main__':
    from multiprocessing import Pool
    with Pool(14) as p:
        for z in p.imap_unordered(one,REFS): print(z,flush=True)
