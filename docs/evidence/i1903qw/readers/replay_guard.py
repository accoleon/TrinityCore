"""replay of PlanGuards at each burst of the recorded pulls: before (declared next burst counted certain, whole-party mean health) and after"""
import sys,bisect
sys.path.insert(0,'/tmp/qw/x/r'); import mj
REC=240.0; EV=40.1; SL=.4
def chance(inn,left): return 1. if inn<=left else (max(0.,1-(inn-left)/(SL*left)) if left else 0.)
def pick(op):
    n=len(op); most=[0]*(n+1); bef=[0]*(n+1)
    for i in range(1,n+1):
        b=i-1
        while b and op[i-1][0]-op[b-1][0]<REC: b-=1
        bef[i]=b; most[i]=max(most[i-1],op[i-1][1]+most[b])
    out=[]; i=n
    while i:
        if op[i-1][1]+most[bef[i]]+.001<most[i]: i-=1; continue
        out.append(op[i-1][0]); i=bef[i]
    return out
T=[0,0,0]
for P in mj.load('/tmp/qw/qr/p'):
    mem=P['mem']; ev=P['ev']; zc=[e[0] for e in ev if e[3]=='cast' and e[2]=='cooldown' and e[4].get('spell')==51052]
    for x in P['enc']:
        if x[0]!='The Hoardmonger': continue
        a,b=x[1],x[2]; D=[(e[0],e[4]['amount']) for e in ev if a<=e[0]<=b and e[2]=='damage' and e[3]=='done' and e[4].get('target_entry')==241812]; tot=sum(d[1] for d in D)/(1 if x[3]=='kill' else .18)
        bs=[]
        for e in ev:
            if a<=e[0]<=b and e[4].get('spell')==1234734 and e[2]=='damage' and e[3]=='taken' and (not bs or e[0]-bs[-1]>10): bs.append(e[0])
        T[0]+=len(bs); real=[z for z in zc if a<z<b]
        res=[]
        for fixed in (0,1):
            ready=max([z+REC for z in zc if z<a] or [0]); used=[]
            if x[1]==next((y[1] for y in P['enc'] if y[0]=='The Hoardmonger' and y[3]=='kill'),0) and P['s']=='bd': ready=0
            for t in bs:
                s=t-.3; now=s-.95
                if not fixed and P['lv']==20: continue
                if ready>s-.3: continue
                lost=sum(d[1] for d in D if d[0]<=now); left=(tot-lost)*(now-a)/lost if lost else 0
                op=[(s,1.)]; nx=s+EV; k=1
                c=chance(nx+4.4-now,left) if fixed else 1.
                if c>0: op.append((nx,c))
                while k<12:
                    nx+=EV; k+=1; c=chance(nx+4.4-now,left)
                    if c<=0: break
                    op.append((nx,c))
                if s in pick(op): used.append(round(t-a,1)); ready=max(now,ready)+REC
            res.append(used)
        T[1]+=len(res[0]); T[2]+=len(res[1]); print(P['s'],P['lv'],x[3],'bursts',len(bs),'recorded',[round(z-a,1) for z in real],'replay before',res[0],'after',res[1])
print(T)
