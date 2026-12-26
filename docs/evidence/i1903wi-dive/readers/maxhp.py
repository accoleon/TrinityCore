"""maxhp.py FILE.sqlite...: the least maximum health of each member (share of its own usual one) in the first 260 s, both sides, and the seconds a member stands below 90 % of it."""
from dives import *
def row(n,L,v=False):
    A=[];secs=[];det=[]
    for K in L:
        for g,(nme,sp,ro) in K['members'].items():
            p=[(x[0],x[4]) for x in K['pos'].get(g,()) if 0<=x[0]<=230 and x[4]]
            if not p: continue
            w=sorted(m for _,m in p);u=w[len(w)//2];lo=min(w)/u;A.append(lo)
            s=0
            for a,b in zip(p,p[1:]): s+=min(3,b[0]-a[0])*(a[1]<.9*u)
            secs.append(s)
            if lo<.75: det.append((round(lo,2),K['label'],SP.get(sp,sp),ro,round(min(p,key=lambda x:x[1])[0]),round(s)))
    A.sort();print(f"{n}: members {len(A)}, below 90% ever {sum(a<.9 for a in A)}, below 75% {sum(a<.75 for a in A)}, below 50% {sum(a<.5 for a in A)}; seconds below 90% a member {sum(secs)/len(secs):.1f}")
    for d in sorted(det)[:14]: print('    ',d)
if __name__=='__main__':
    L=[log(r) for r in RUNS if r not in('22759760','27702609')]
    row('logs +18 and above',[K for K in L if K['level']>=18]);row('logs below',[K for K in L if K['level']<18])
    for f in sys.argv[1:]: row(pathlib.Path(f).stem,keys(f))
