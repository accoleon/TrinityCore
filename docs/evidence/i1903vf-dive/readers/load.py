"""load.py FILE.sqlite...: what the damage dealers and the healer take before The Hoardmonger, in maximum healths a party, by ability, and how long each creature lives in the fight from
its first blow to its last, both sides."""
from dives import *
from lows import nm
def row(n,L):
    s=C.Counter();life=C.defaultdict(list)
    for K in L:
        for x in K['taken']:
            if K['members'][x[1]][2]!='tank' and x[9] and x[0]<=K['end']: s[nm(K,x[4]) if x[4] else 'melee']+=(x[5]+x[6])/x[9]/len(L)
        u={}
        for t,g,q,e,*_ in K['taken']+K['dealt']:
            if t<=K['end'] and e: v=u.setdefault((q,e),[t,t]);v[0]=min(v[0],t);v[1]=max(v[1],t)
        for (q,e),v in u.items(): life[e].append(v[1]-v[0])
    print(n+': '+', '.join(f'{k} {v:.1f}' for k,v in s.most_common(7))+' | total %.1f'%sum(s.values())+' | seconds lived, median (count a party): '+', '.join(f"{e} {sorted(life[e])[len(life[e])//2]:.0f} ({len(life[e])/len(L):.1f})" for e in(241816,245855,241814,241808,241813) if life[e]))
A=[log(r) for r in RUNS if r not in('22759760','27702609')];row('logs +20 to +22',[K for K in A if 20<=K['level']<=22]);row('log 22980036',[K for K in A if K['route']=='22980036']);row('logs +23 to +25',[K for K in A if K['level']>=23])
for f in sys.argv[1:]:
    L=keys(f)
    for r in sorted({K['route'] for K in L}): row(pathlib.Path(f).stem+' '+r,[K for K in L if K['route']==r])
