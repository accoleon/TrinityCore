import sys; sys.path[:0]=['/tmp/nw/r']
from st import *
# crit share per ability outside heroism / inside; ref, other logs, ours at 8+; weights = log damage
for s in('Rogue-Subtlety','Warrior-Arms','Shaman-Elemental'):
    def g(srcs):
        R=C.defaultdict(lambda:[0,0,0,0])
        for p in srcs:
            sp=spans(p['a'],L,1)
            for x in p['d']:
                if x[5] in BOSS: continue
                h=any(a<=x[0]<b for a,b in sp)
                y=R[(x[1],bool(x[7]),h)];y[0]+=1;y[1]+=x[3];y[2]+=x[2]*x[3];y[3]+=x[2]*(not x[3])
        return R
    A=g([D['ref']['26968381'][s]]);B=g([X[s] for r,X in D['ref'].items() if s in X and r!='26968381']);O=g([X[s] for X in D['ours'].values()])
    print('==',s)
    ks=sorted({k[:2] for k in O},key=lambda k:-sum(O[k+(h,)][2]+O[k+(h,)][3] for h in(0,1)))[:15]
    for k in ks:
        o=[]
        for h in(False,True):
            for R in(A,B,O):
                y=R[k+(h,)]; o.append('%3.0f(%d)'%(100*y[1]/y[0],y[0]) if y[0]>20 else '-')
        # crit multiplier: mean crit / mean non
        m=[]
        for R in(A,B,O):
            c=[R[k+(h,)] for h in(False,True)]; nc=sum(y[1] for y in c);n=sum(y[0] for y in c)-nc
            m.append('%.2f'%((sum(y[2] for y in c)/nc)/(sum(y[3] for y in c)/n)) if nc>20 and n>20 and sum(y[3] for y in c) else '-')
        print(k[0],(N.get(k[0]) or '')[:22],'pet' if k[1] else '','no hero ref/oth/ours',*o[:3],'| hero',*o[3:],'| crit/non',*m)
