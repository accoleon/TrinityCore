"""First death of each fight of the window: who, the last 8 s of losses by spell and creature in percent of health, the creatures alive and whom each targets, the tank. deaths.py DB [LABEL]"""
import sys,collections as C;from sides import *
from names import sn
def at(v,t,lim=1.5):
    i=bisect.bisect_right([x[0] for x in v],t)-1
    return v[i] if i>=0 and t-v[i][0]<=lim else None
for db in sys.argv[1:]:
  for S in keys(db):
    last=-99
    for t,g in S['dead']:
        M=S['members'];nm=lambda q:M[q][0] if q in M else S['unit'].get(q,(0,'?'))[1]
        first=t-last>40;last=t
        if not first: print('      then',round(t,1),M[g][0],M[g][1]);continue
        h=[x for x in S['taken'] if x[1]==g and t-8<=x[0]<=t+.3];mx=max([x[9] or 0 for x in h]+[1])
        A=C.defaultdict(lambda:[0,0,0])
        for x in h: a=A[sn(x[4]),S['unit'].get(x[2],(0,'?'))[1]];a[0]+=x[5];a[1]+=x[6];a[2]+=1
        print(f"\n== {db} {S['label']} {S['route']} death {t:.1f} {M[g][0]} spec {M[g][1]} {M[g][2]}"); print('   8 s:', '; '.join(f'{k[0]}<{k[1]} -{100*v[0]/mx:.0f}% abs {100*v[1]/mx:.0f}% x{v[2]}' for k,v in sorted(A.items(),key=lambda i:-i[1][0])[:7]))
        p=at(S['pos'].get(g,[]),t,3);tk=at(S['pos'][S['tank']],t,3)
        for dt in (-12,-6,-2,-.4):
            tgt=C.Counter();u=[]
            for q,v in S['ctarget'].items():
                a=at(v,t+dt);b=at(S['pos'][q],t+dt)
                if a and b and b[3]>0 and a[1]: tgt[(S['unit'][q][1],'|'+(nm(int(a[1])) if a[1] else '-')[:9])]+=1
            hp=' '.join(f"{M[m][0][:5]}:{100*z[3]/max(1,z[4]):.0f}%" for m in M if (z:=at(S['pos'][m],t+dt,3)))
            print(f"   {dt:+}s {hp} | "+', '.join(f'{k[0]}{k[1]}x{n}' for k,n in tgt.items()))
        if p and tk: print('   to tank',round(__import__("math").dist(p[1:3],tk[1:3])),'pos',[round(z) for z in p[1:3]])
