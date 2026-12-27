"""compare.py BASE.sqlite NEW.sqlite: gather by gather at the same places, both archives and the logs +18 and above: blows of creatures at members other than the tank, seconds a creature was on one,
party damage a second, seconds from the first blow to the last death, a dealer's seconds without a strike; medians, means, and p of a permutation of the two archives (means, 20000 draws)."""
import random,statistics as S,sys
from threat import *
random.seed(1)
def per(K,mode):
    out=[]
    for a,b,U in gathers(K,mode):
        O=Out();sub=dict(K);sub['dealt']=[x for x in K['dealt'] if a<=x[0]<=b];sub['taken']=[x for x in K['taken'] if a<=x[0]<=b];measure(sub,'all',O)
        if O['n']==1: out.append((O['sw_healer']+O['sw_dps'],sum(O['ep_s']),O['dps'][0]/1e6,O['dur'][0],O['idle']/max(1,O['dealer']),O['sw_healer'],O['sw_dps']))
    return out
def p(a,b):
    d=abs(S.mean(a)-S.mean(b));z=a+b;n=0
    for _ in range(20000):
        random.shuffle(z);n+=abs(S.mean(z[:len(a)])-S.mean(z[len(a):]))>=d-1e-12
    return n/20000
N=['blows at others','seconds on others','party damage/s M','first blow to last death s','a dealer\'s idle s','blows at healer','blows at dealers']
PART={'first':'x','stairs':'y'}   # the round's halves by the letter before a name's last
G=logs();B=keys(sys.argv[1]);C2=keys(sys.argv[2]);halves=any(K['label'][-2] in 'xy' and K['label'][-1] in 'abcdefghijklmn' for K in C2) and len(C2)>14
for mode in('first','stairs'):
    l,b,c=([x for K in L for x in per(K,mode)] for L in(G,B,[K for K in C2 if not halves or K['label'][-2]==PART[mode]]));print(f'== {mode}: gathers logs {len(l)}, base {len(b)}, new {len(c)}')
    if not c or not b: continue
    for i,n in enumerate(N):
        v=[[x[i] for x in L] for L in(l,b,c)];print(f"  {n:28} mean logs {S.mean(v[0]):.2f} base {S.mean(v[1]):.2f} new {S.mean(v[2]):.2f} | median {S.median(v[0]):.2f} {S.median(v[1]):.2f} {S.median(v[2]):.2f} | p {p(v[1],v[2]):.3f}")
