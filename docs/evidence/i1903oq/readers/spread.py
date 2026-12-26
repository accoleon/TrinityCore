import sys; sys.path.insert(0,'/tmp/oq')
from osim import *
SL={'Insidious Chill','Numbing Poison','Thunder Clap','Phalanx'}
q=lambda z:'/'.join('%.1f'%sorted(z)[int(p*(len(z)-1))] for p in(.1,.5,.9)) if z else '-'
# 1. decay by tank movement
G=C.defaultdict(list)
def path(v,e,n=8):
    T=[z[0] for z in v['pos']]; p=[at(v['pos'],T,e+i*.5) for i in range(2*n+1)]; return sum(math.dist(a,b) for a,b in zip(p,p[1:]) if a and b)
for k,v,t,e,who,nx in logstuns():
    sw=C.defaultdict(list)
    for x in v['sw']:
        if x[3]==v['tk'] and x[1] in who and e<=x[0]<e+24: sw[x[1]].append(x[0])
    p=profile(sw,e,nx)
    if p[0] is None or p[0]<.9: continue
    dk=any('DeathKnight' in x['spec'] or 'Warrior-Prot' in x['spec'] for x in v['pl'].values()); m=path(v,e)
    G['log '+('slow ' if dk else 'none ')+('moves' if m>10 else 'stands')].append(p)
for k,v,t,e,who,nx,sw in ourstuns():
    p=profile(sw,e,nx)
    if p[0] is None or p[0]<.9: continue
    G['ours '+('moves' if path(v,e)>10 else 'stands')].append(p)
for a,b in sorted(G.items()): show(a,b)
# 2. how the creatures stand: every second with >=6 creatures swinging at the tank within 2.2 s
def stand(D,name,lvl=None):
    dist=[];sd=[];near=[];ang=[];same=[];tot=0
    for k,v in D.items():
        if lvl and (v['lvl'] or 0)<lvl: continue
        X=[(x[0],x[1]) for x in v['sw'] if x[3]==v['tk']]; T=[x[0] for x in X]; pt=[z[0] for z in v['pos']]; cT={}
        for t in range(20,int(T[-1]) if T else 0,3):
            W={x[1] for x in X[bisect.bisect(T,t-1.1):bisect.bisect(T,t+1.1)]}
            if len(W)<6: continue
            a=at(v['pos'],pt,t); P=[]
            for s in W:
                z=v['cpos'].get(s,[]); cT.setdefault(s,[y[0] for y in z]); b=at(z,cT[s],t)
                if b: P.append(b)
            if not a or len(P)<6: continue
            d=[math.dist(a,b) for b in P]; dist+=d; sd.append(S.pstdev(d)); tot+=1
            for i,b in enumerate(P):
                n=min(math.dist(b,c) for j,c in enumerate(P) if j!=i); near.append(n); same.append(n<.5)
            ux=sum((b[0]-a[0])/max(.1,math.dist(a,b)) for b in P)/len(P); uy=sum((b[1]-a[1])/max(.1,math.dist(a,b)) for b in P)/len(P); ang.append(math.hypot(ux,uy))
    print(f'{name:12} moments {tot:5} yd to tank p10/50/90 {q(dist)} | sd of distance in a pack {q(sd)} | yd to the nearest other {q(near)}, within 0.5 yd {S.mean(same):.2f} | one side (1) or all round (0) {q(ang)}')
stand(L,'logs'); stand(L,'logs 18+',18)
for t in('om','ol','oj'): stand({k:v for k,v in O.items() if k[0]==t},'ours '+t)
