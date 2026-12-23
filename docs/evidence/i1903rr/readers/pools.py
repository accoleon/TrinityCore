"""pools.py: hits of Rotten Ground (1297699, 1297701) on each member while the first gathers are fought, damage in shares of maximum health, both logs beside our +24 keys; and how far the tank moves in the fight"""
import sys,importlib.machinery,importlib.util,pickle,collections as C,math,bisect
from pathlib import Path
ROOT=Path('/home/accoleon/wowmidnight'); sys.path[:0]=[str(ROOT/'tools/lib'),str(ROOT/'dev-tools/wowdb2')]
l=importlib.machinery.SourceFileLoader('mpc',str(ROOT/'tools/mplus-compare/mplus-compare')); s=importlib.util.spec_from_loader('mpc',l); mpc=importlib.util.module_from_spec(s); l.exec_module(mpc)
sys.path.insert(0,'.'); import lib
cache=mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs'); S=lib.load('S.pkl')
def way(s,a,b):
    P=s.s['pos']['Blood']; tt=[x[0] for x in P]; at=lambda t:P[max(0,bisect.bisect(tt,t)-1)][1:]
    return sum(math.dist(at(t),at(t+1)) for t in range(a,b)),max(math.dist(at(a),at(t)) for t in range(a,b+1))
def show(nm,s,a,b,h):
    n=C.Counter(); sec=C.defaultdict(set); am=C.Counter()
    for t,q,v in h:
        if a<=t<=b: n[q]+=1; sec[q].add(int(t)); am[q]+=v
    w=way(s,a,b); m=(b-a)/60
    print('%-9s %3d-%3d s'%(nm,a,b),'hits a minute',{q:round(n[q]/m,1) for q in n},'seconds hit',{q:len(v) for q,v in sec.items()},'M taken',{q:round(v/1e6,2) for q,v in am.items()},'| tank walks %.0f yd, at most %.0f yd from the first place'%w)
for rid,a,b in(('26968381',38,98),('22980036',36,92)):
    r=mpc.resolve_ref(rid,cache); pl=r.players(); f=lambda e:r.fs(e['timestamp'])-7.1; h=[]
    for e in r.events('DamageTaken'):
        if e['type']=='damage' and e.get('abilityGameID') in(1297699,1297701) and e.get('targetID') in pl and f(e)<140:
            p=pl[e['targetID']]; h.append((f(e),p.get('spec') or p.get('name'),e.get('amount',0)+e.get('absorbed',0)))
    show(rid,S[rid],a,b,h)
for k,a,b in(('ba',44,100),('bb',43,98),('bc',40,96),('bd',38,94)):
    P=pickle.load(open(f'/tmp/i1903rm/rg/{k}.pkl','rb')); h=[(e[0],P['mem'][e[1]],e[4].get('amount',0)+(e[4].get('absorbed') or 0)) for e in P['ev'] if e[2]=='damage' and e[3]=='taken' and e[1] in P['mem'] and e[4].get('spell') in(1297699,1297701) and e[0]<140]
    show('rg'+k,S['rg'+k],a,b,h)
