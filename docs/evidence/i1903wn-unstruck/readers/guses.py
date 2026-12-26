"""guses.py [SPELL...]: the logs at +18 and above: spells a player casts at the gate's creatures (entries given in ENT) in the first two gathers: health at the cast and up to 6 s before, under a Dive or not, yards to the healer."""
from reach import *
from lows import nm
SPELLS=set(map(int,sys.argv[1:])) or set(range(1238990,1239600))
FS[:]=[]
r=[];S=C.Counter()
for K in L:
    hi=end2(K);he=next(g for g in K['members'] if K['members'][g][2]=='healer');P={g:sorted(K['pos'].get(g,())) for g in K['members']};T=trains(K)
    for t,g,sp,tg in K['casts']:
        if 0<=t<=hi and sp in SPELLS:
            p=at(P[g],t);b=at(P[g],t-5);h=at(P[he],t);S[(sp,nm(K,sp),K['unit'].get(tg,(0,tg))[1] if isinstance(tg,str) else 'member')]+=1
            r.append((K['label'],round(t),K['members'][g][1],K['members'][g][2],nm(K,sp),p and round(p[3]/p[4],2),b and round(b[3]/b[4],2),p and h and round(yd(p,h)),any(d['g']==g and d['a']-.3<=t<=d['b'] for d in T)))
print(S);[print(*x) for x in r if K['members'] and x[3]!='tank'][:0]
nt=[x for x in r if x[3]!='tank' and x[5]];print(len(nt),'uses by others than the tank; health at the use: min',min(x[5] for x in nt),'p10',q([x[5] for x in nt],.1),'median',q([x[5] for x in nt]),'| 5 s before: min',min(x[6] for x in nt if x[6]),'p10',q([x[6] for x in nt if x[6]],.1))
for x in nt:
    if x[8] or x[5]<.75 or (x[6] or 1)<.75: print(*x)
