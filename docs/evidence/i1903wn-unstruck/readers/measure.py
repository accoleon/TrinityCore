"""measure.py NEW.sqlite OLD.sqlite...: the window from the first pull to the clearing of the second gather (`pull` `cleared` pull_n 2), per key and pooled: deaths, falls of a member (no tank) below 25 % of its
maximum health a party minute, the window's length, the first effigy's life. p: Fisher (keys with a death, two-sided) and permutation of the keys (20000 draws)."""
from hunger import *
from lows import falls
import lows,random,math
lows.P=.25
def rows(p):
    R=[]
    for K in keys(p):
        b=next((t for t,g,f,ty,d in K['ev'] if f=='pull' and ty=='pull' and d.get('result')=='pulling'),None)
        e=next((t for t,g,f,ty,d in K['ev'] if f=='pull' and ty=='pull' and d.get('result')=='cleared' and (d.get('pull_n') or 0)>=2),None)
        E=[x for x in extra(K)[0] if x[0]>90 and x[2] and x[2]-x[0]>2]
        hi=e if e else HI
        F=[x for x in falls(K) if x[1]<=hi];D=[(round(t),SP.get(K['members'][q_][1],q_)) for t,q_ in K['dead'] if t<=hi]
        R.append(dict(l=K['label'].split()[1],b=b,e=e,hi=hi,f=len(F),d=D,life=E[0][2]-E[0][0] if E else None))
    return R
def fisher(a,n,b,m):
    k=a+b;N=n+m;pr=lambda x:math.comb(n,x)*math.comb(m,k-x)/math.comb(N,k)
    p0=pr(a);return sum(pr(x) for x in range(max(0,k-m),min(k,n)+1) if pr(x)<=p0*1.0000001)
def perm(A,B,stat):
    o=abs(stat(A)-stat(B));P=A+B;r=random.Random(1);c=0
    for _ in range(20000):
        r.shuffle(P);c+=abs(stat(P[:len(A)])-stat(P[len(A):]))>=o-1e-12
    return c/20000
rate=lambda R:sum(x['f'] for x in R)/(sum(x['hi']-(x['b'] or 0) for x in R)/60)
dur=lambda R:q([x['e']-x['b'] for x in R if x['e']])
life=lambda R:q([x['life'] for x in R if x['life']])
def show(n,R):
    print(f"{n}: keys {len(R)}, cleared {sum(bool(x['e']) for x in R)} | deaths {sum(len(x['d']) for x in R)} in {sum(bool(x['d']) for x in R)} keys | falls below 25% {sum(x['f'] for x in R)}, {rate(R):.3f} a party minute | first pull to the second gather's end: median {dur(R):.1f} s, p90 {q([x['e']-x['b'] for x in R if x['e']],.9):.1f} | first effigy of it: life median {life(R):.1f} s, p90 {q([x['life'] for x in R if x['life']],.9):.1f}, over 14 s {sum((x['life'] or 0)>14 for x in R)}")
S={p:rows(p) for p in sys.argv[1:]}
for p,R in S.items(): show(p,R)
new=S[sys.argv[1]];old=[x for p in sys.argv[2:] for x in S[p]]
if old:
    show('older sets together',old);a,b=sum(bool(x['d']) for x in new),sum(bool(x['d']) for x in old)
    print(f"p: keys with a death {fisher(a,len(new),b,len(old)):.3f}, falls a minute {perm(new,old,rate):.3f}, length {perm([x for x in new if x['e']],[x for x in old if x['e']],dur):.3f}, effigy life {perm([x for x in new if x['life']],[x for x in old if x['life']],life):.3f}")
for x in new: print('  ',x['l'],'begin',x['b'] and round(x['b'],1),'end',x['e'] and round(x['e'],1),'falls',x['f'],'deaths',x['d'],'effigy life',x['life'] and round(x['life'],1))
