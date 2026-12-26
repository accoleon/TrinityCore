"""taken.py FILE.sqlite...: what the members beside the tank take in key seconds 0 to 230, in maximum healths a party by ability, and hits a party; Earth Bolt: casts begun is not read, hits of 40 % and more."""
from hunger import *
from lows import nm,falls
def row(n,L):
    s=C.Counter();h=C.Counter();big=0;f=0;at=C.Counter();d=0
    for K in L:
        for x in K['taken']:
            if K['members'][x[1]][2]!='tank' and x[9] and 0<=x[0]<=HI:
                k=nm(K,x[4]) if x[4] else 'melee '+str(K['unit'].get(x[2],(0,'?'))[1]);s[k]+=(x[5]+x[6])/x[9]/len(L);h[k]+=1/len(L)
                if k=='Earth Bolt' and x[5]/x[9]>=.4: big+=1
        P=[z for z in falls(K) if z[1]<=HI];f+=len(P)
        for z in P: at[K['members'][z[0]][2]]+=1
        d+=sum(t<=HI for t,_ in K['dead'])
    print(f"{n} ({len(L)}): total {sum(s.values()):.1f} | "+', '.join(f'{k} {v:.2f} ({h[k]:.1f} hits)' for k,v in s.most_common(9))+f" | Earth Bolts of 40% and more a party {big/len(L):.2f} | falls below 25% a party {f/len(L):.2f} {dict(at)}, deaths {d}")
import lows;lows.P=.25
L=[K for K in map(log,[r for r in RUNS if r not in('22759760','27702609')]) if K['level']>=18]
if __name__=='__main__':
    row('logs +18 and above',L);row('logs +20 to +22',[K for K in L if 20<=K['level']<=22]);row('log 22980036',[K for K in L if K['route']=='22980036'])
    for p in sys.argv[1:]: row(p,keys(p))
