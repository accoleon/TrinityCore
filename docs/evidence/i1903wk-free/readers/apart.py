"""apart.py SET...: how the party is spread at the ridge while the Avatar lives. For each Tomb wave: shelter index each member is ordered to, members on two sides of the ring, the healer's yards to each prisoner;
the shelter orders' ways (`via`) with the share that names another shelter than the healer's; every member over 20 yd from the healer for 2 s and more: what its feet's owner was."""
import sys,math
from ev import *
from sec import at
SP={250:'Blood',65:'Holy',71:'Arms',262:'Elemental',261:'Subtlety'};SP.update({str(k):v for k,v in SP.items()})
for d in sys.argv[1:]:
    V=C.Counter();VS=C.Counter();far=C.Counter();n=0;cy=0;split=0;rows=[];farrows=[];H=C.Counter()
    for S in base.keys(d):
        if not any(r[3]==241869 and r[0]>=S['from']-1 for r in S['dealt']): continue
        n+=1;lo,hi,end=fight(S);h=S['healer'];cur={};by=C.defaultdict(dict)
        for x in S['ev']:
            if x[2]=='shelter' and x[3]=='target' and lo-5<=x[0]<=hi+5 and x[1] in S['members']:
                p=x[4];cur[x[1]]=(p.get('index'),p.get('via'),x[0],p.get('result'));by[p.get('cycle')][x[1]]=cur[x[1]]
                V[p.get('via')]+=1
                if x[1]!=h and h in cur and cur[h][0]!=p.get('index'): VS[p.get('via')]+=1
        for c,m in by.items():
            idx={v[0] for v in m.values() if v[3]!='wait'};cy+=1
            if len(idx)>1: split+=1;rows.append((S['label'],c,round(min(v[2] for v in m.values())),[(SP[S['members'][g][1]],v[0],v[1],v[3]) for g,v in m.items()]))
        for g,m in S['members'].items():
            if g==h: continue
            run=0;own=None
            for t in range(int(lo),int(hi)):
                a,b=at(S,g,t+.5),at(S,h,t+.5);f=bool(a and b and math.dist(a,b)>20);far[(SP[m[1]])]+=f;H[SP[m[1]]]+=1
                run=run+1 if f else 0
                if run==3:
                    E_=[x for x in S['ev'] if x[1]==g and t-6<=x[0]<=t and (x[3] in('claim','target') and x[2] in('owner','shelter') or x[2]=='avoid' and x[4].get('what') in('place','ground'))]
                    farrows.append((S['label'],SP[m[1]],t,round(math.dist(a,b)),[(round(x[0]-t,1),x[2],x[4].get('owner') or x[4].get('via') or x[4].get('need') or x[4].get('spell')) for x in E_][-4:],'held' if any(r[4]==1241464 and r[1]==g and abs(r[0]-t)<2 for r in S['taken']) else ''))
    print('=====',d,'fights',n,'shelter cycles',cy,'with members in two shelters',split,'| orders by via',dict(V),'| of them another shelter than the healer',dict(VS))
    print('  share of seconds over 20 yd from the healer',{k:round(far[k]/H[k],3) for k in H},'stretches',len(farrows),'by last order',C.Counter(str(r[4][-1][1:]) if r[4] else 'none' for r in farrows).most_common(10))
    for r in rows[:16]: print('   split',*r)
    for r in farrows[:30]: print('   far',*r)
