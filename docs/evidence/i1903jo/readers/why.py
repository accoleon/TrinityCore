"""why.py DB RUN PKL: seconds 0..31 (alive, first Spirit alive) by member: its single-target strikes on the Spirit (S), on others or none, split by the target order held and by the Spirit's distance (centre) from the member: near <=8, far >8, absent (not in the pack row)."""
import sys; sys.path.insert(0,'rd')
src=open('rd/where.py').read().split('print(" " * 11')[0]
exec(src)
from sec import pos,near
tot=C.defaultdict(C.Counter); rr={}
for m in ("tank","Feral","Arms","Outlaw"):
    rr[m]=sum(ch=='S' for ch in line(R,m)[-LO:-LO+31])
    for k,P in O.items():
        a,b=ours(P,m); D=pos(P); S=[]
        for t,d,U in P.get('pack',[]):
            c1=[(t,float(u[1]),float(u[2])) for u in U if u[0]==str(SPIRIT)]
            if c1: S.append(c1[0])
        for i in range(31):
            ch=a[i-LO]; od=b[i-LO]
            if ch=='x': tot[m]['dead']+=1; continue
            p,q=near(D[m],i+.5),near(S,i+.5)
            w='absent' if not q else 'near' if not p or ((p[1]-q[1])**2+(p[2]-q[2])**2)**.5<=8 else 'far'
            tot[m][('S' if ch in 'Ss' else '-', w if ch not in 'Ss' else '', {'f':'Spirit','c':'escort','g':'guard','o':'other','e':'Effigy'}.get(od,'none') if ch not in 'Ss' else '', 'nothing' if ch=='.' else 'held' if ch=='h' else '' if ch in 'Ss' else 'strikes another')]+=1
n=len(O)
for m in tot:
    print(m,'ref on the Spirit',rr[m],'of 31; ours a party:')
    for k,v in tot[m].most_common(): 
        if v/n>=.25: print(f'   {v/n:5.1f} s',k)
