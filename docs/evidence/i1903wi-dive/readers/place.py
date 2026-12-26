"""place.py FILE.sqlite...: the first effigy of the second gather, both sides: seconds it lived, its place against the tank 8, 12 and 16 s after the summon (yards), the members within 12 yd of it and those that
struck it (share of its health), seconds from the summon until the tank stands (moves under 3 yd in 2 s), and the later effigies' lives beside it."""
from hunger import *
def pos(K,u):
    P=K['pos'].get(u) or K['pos'].get(f'u{u}');return P[0] if P else None
def dist(a,b): return ((a[1]-b[1])**2+(a[2]-b[2])**2)**.5 if a and b else None
def rows(K):
    E=[e for e in extra(K)[0] if e[0]>90 and (e[2] or 0)-e[0]>2]
    # the second gather's first effigy is the first after a gap of 30 s or more
    if not E: return None
    e=E[0];p=pos(K,e[4]);tk=next(g for g in K['members'] if K['members'][g][2]=='tank')
    d=[dist(p,near(K,tk,e[0]+s)) for s in(0,4,8,12)]
    st=None
    for i in range(0,80):
        t=e[0]-10+i*.5;a,b=near(K,tk,t),near(K,tk,t+2)
        if a and b and dist(a,b)<3 and dist(near(K,tk,t),near(K,tk,t+4))<5: st=t-e[0];break
    T=sum(e[3].values()) or 1
    return dict(l=e[2]-e[0],t=e[0],d=d,st=st,sh=sorted(((round(v/T,2),str(SP.get(K['members'][g][1],K['members'][g][1]))[:18]) for g,v in e[3].items()),reverse=True)[:4],K=K)
if __name__=='__main__':
    sets=[('logs +18 and above',[K for K in map(log,[r for r in RUNS if r not in('22759760','27702609')]) if K['level']>=18])]+[(f,keys(f)) for f in sys.argv[1:]]
    allr=[]
    for n,L in sets:
        R=[r for r in map(rows,L) if r]
        print(n,'n',len(R),'life median',round(q([r['l'] for r in R]),1),'| yd to the tank at 0,4,8,12 s median',[round(q([r['d'][i] for r in R if r['d'][i] is not None])) for i in range(4)],'| tank stands',q([r['st'] for r in R if r['st'] is not None]))
        for r in sorted(R,key=lambda r:r['l']): print('   ',r['K']['label'],round(r['t']),'s lived',round(r['l'],1),'yd',[x and round(x) for x in r['d']],'stands',r['st'],r['sh'],'dead',[round(t) for t,_ in r['K']['dead'] if 90<t<230])
        if n[:4]!='logs': allr+=R
    for a,b in((0,15),(15,25),(25,99)):
        v=[r['l'] for r in allr if r['d'][2] is not None and a<=r['d'][2]<b];w=[r for r in allr if r['d'][2] is not None and a<=r['d'][2]<b]
        print('ours, effigy',a,'-',b,'yd from the tank 8 s after the summon:',len(v),'lived',round(q(v),1),'p75',round(q(v,.75),1),'keys with a death 110-230 s',sum(any(110<t<230 for t,_ in r['K']['dead']) for r in w))
