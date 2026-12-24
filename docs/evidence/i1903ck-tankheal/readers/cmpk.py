"""Both specs, per key: damage of the first 30 s, best 30 s and whole gathers 1 and 2; casts; survival. args: before,dbs after,dbs"""
import sys; A=sys.argv[1:]; sys.path.insert(0,'/tmp/ck/r')
from common import load; m=load()
import statistics as S, random, itertools
from collections import defaultdict,Counter
wc=m.WclCache(m.runtime_root()/'cache'/'warcraftlogs'); r=m.resolve_ref('26968381',wc); sp=m.Spells(r.master()[1])
BL,HP='DeathKnight-Blood','Paladin-Holy'
def best(ev,w=30000):
    ev=sorted(ev); j=0;c=0;b=0;at=None
    for t,x in ev:
        c+=x
        while ev[j][0]<t-w: c-=ev[j][1]; j+=1
        if c>b: b=c;at=t-w
    return b,at
def key(db,P,o):
    g={v['spec']:k for k,v in P.members.items()}; R={}
    ch=[x for c,x in P.chains().items() if x['stand'] and x['pack']>=8]
    ev=defaultdict(list)
    for who,t,am in o.q('select guid,t,amount+absorbed from damage_done where run_id=? and t>=? and target is not null and guid in (%s)'%','.join(map(str,P.members)),P.run,P.start): ev[who].append((t,am or 0))
    for i,(lo,hi) in enumerate([(0,None),(0,None)],1):
        if len(ch)<i: continue
        st=ch[i-1]['stand']; en=min(ch[i]['stand']-1 if len(ch)>i else P.last, st+75000)
        W=[(t,x) for w in ev for t,x in ev[w] if st-5000<=t<=en]
        b,at=best(W)
        for n,s in(('Blood',BL),('Holy',HP)):
            d=ev[g[s]]
            f=lambda a,z: sum(x for t,x in d if a<=t<=z)/1e6
            R[f'{n} g{i} stand 30 s']=f(st,st+30000)
            R[f'{n} g{i} party-best 30 s']=f(at,at+30000)
            R[f'{n} g{i} stand 75 s']=f(st,en)
        R[f'party g{i} best 30 s']=b/1e6
    end=min(P.last,P.start+300000); mn=(end-P.start)/60000
    for n,s in(('Blood',BL),('Holy',HP)):
        R[f'{n} first 300 s damage']=sum(x for t,x in ev[g[s]] if t<=end)/1e6
        C=Counter(sp.name(s2) for t,s2,*_ in m.dedupe_casts(m.our_casts(P,g[s],P.start,end,m.ALL_SOURCES)))
        for a in({'Blood':['Blood Boil','Death Strike','Heart Strike','Vampiric Strike','Marrowrend','Death and Decay',"Dancing Rune Weapon"],'Holy':['Shield of the Righteous','Word of Glory','Judgment','Holy Shock','Consecration','Avenging Wrath','Flash of Light','Holy Light','Hammer of Wrath']}[n]): R[f'{n} casts {a}']=C[a]
    return R,g,end
if __name__=='__main__':
    T={}
    for side in(0,1):
        T[side]=[]
        for db in A[side].split(','):
            o=m.Ours(f'/tmp/ck/{db}/be.sqlite')
            for P in o.parties(24): T[side].append((db+P.suffix,)+key(db,P,o)[:1])
    ks=[];[ks.append(k) for s in T for _,R in T[s] for k in R if k not in ks]
    for k in ks:
        x=[R[k] for _,R in T[0] if k in R]; y=[R[k] for _,R in T[1] if k in R]
        d=abs(S.mean(y)-S.mean(x)); z=x+y; random.seed(1); c=0
        for _ in range(4000):
            random.shuffle(z); c+=abs(S.mean(z[:len(y)])-S.mean(z[len(y):]))>=d-1e-9
        print(f'{k:34s} before {S.mean(x):7.2f} (n {len(x)}, {min(x):.1f}..{max(x):.1f})  after {S.mean(y):7.2f}  x{S.mean(y)/S.mean(x) if S.mean(x) else 0:.2f}  chance {c/4000:.3f}  after per key',' '.join(f'{v:.1f}' for v in y))
