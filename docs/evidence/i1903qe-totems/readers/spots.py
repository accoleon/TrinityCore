import collections as C,math,json
from lib import *
def one(p):
    try:
        x=p.stem; r=ref(x); act,_=r.master(); ids={i for i,a in act.items() if a.get('gameID')==272074}; mg={i for i,a in act.items() if a.get('gameID')==248666}
        L={}; n=0
        for e in r.events('DamageDone','Friendlies',check=False,extra_ok=True):
            if e.get('targetID') in ids and 'x' in e and e.get('resourceActor')==2: L.setdefault((e['targetID'],e.get('targetInstance',0)),(r.fs(e['timestamp']),e['x']/100,e['y']/100))
        return x,json.loads(p.read_text()).get('wcl',{}).get('level'),list(L.values())
    except BaseException as ex: return p.stem,str(ex)[:60],[]
if __name__=='__main__':
    from multiprocessing import Pool
    F=[p for p in mc.MPLUS_STORE.glob('*/*.json') if 'alorakk' in p.read_text()[:4000] or 'alorakk' in str(p)]
    print(len(F)); S_=C.defaultdict(list); G=0
    with Pool(12) as P:
        for x,l,L in P.imap_unordered(one,F):
            print(x,l,len(L))
            for t,X,Y in L:
                for k in S_:
                    if math.hypot(k[0]-X,k[1]-Y)<1: S_[k].append((x,X,Y)); break
                else: S_[X,Y].append((x,X,Y))
    print(len(S_),'spots'); 
    for k,v in sorted(S_.items(),key=lambda z:-len(z[1])): print(k,len(v),len({a for a,_,_ in v}),'spread %.2f'%max(math.hypot(a-k[0],b-k[1]) for _,a,b in v))
    json.dump([k for k in S_],open('spots.json','w'))
