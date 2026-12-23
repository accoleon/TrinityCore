from plib import *
PT=[(4423.1,-5575.2,6.3,5.2),(4402.7,-5531.5,4.1,4.4),(4423.1,-5506.5,9.4,9.2),(4517.7,-5538.7,11.7,9.0),(4499.0,-5533.3,10.4,14.8),(4508.0,-5540.0,9.0,7.5),(4523.4,-5498.2,9.6,9.2),(4533.6,-5515.9,7.1,12.1),(4456.5,-5457.8,8.3,7.3),(4467.9,-5394.1,5.3,4.9),(4488.1,-5344.6,3.6,3.5),(4539.8,-5375.1,16.9,6.5)]
ins=lambda e,x,y,m:((x-e[0])/max(.5,e[2]-m))**2+((y-e[1])/max(.5,e[3]-m))**2<=1
R=C.defaultdict(lambda:[0,0,0,0,0,0,0]);X=C.Counter()
for k,P in PR.items():
    for s in('Rogue-Subtlety','Warrior-Arms'):
        m=P['m'][s]
        for r in P['sp']:
            if len(r[7])<8 or r[1]<8 or r[3]!='shelter': continue
            p=pos(m,r[0])
            if not p: continue
            U=[(u[1],u[2]) for u in r[7]];f=lambda x,z:sum(d2(x,z,*u)<=8.5 for u in U);b=max(f(*u) for u in U)
            es=[(i,e) for i,e in enumerate(PT) if ins(e,p[0],p[1],0)]
            i=es[0][0] if es else -1;best=0
            if es:
                for _,e in es:
                    for a in range(0,360,15):
                        for q in(.0,.33,.66,1):
                            best=max(best,f(e[0]+q*(e[2]-1.25)*math.cos(math.radians(a)),e[1]+q*(e[3]-1.25)*math.sin(math.radians(a))))
            z=R[s[:3],i];z[0]+=1;z[1]+=f(*p);z[2]+=best;z[3]+=b;z[4]+=d2(*p,r[4],r[5]);z[5]+=min(d2(*p,*u) for u in U)>5.5;z[6]+=bool(es) and any(ins(e,r[4],r[5],0) for _,e in es)
for a,z in sorted(R.items(),key=lambda q:-(q[1][3]-q[1][1])): print(a,'%.0f s'%(z[0]/2),'strikes %.1f best inside the shelter %.1f best anywhere %.1f'%(z[1]/z[0],z[2]/z[0],z[3]/z[0]),'yd to tank %.1f'%(z[4]/z[0]),'no creature within 5.5 yd %.0f%%'%(100*z[5]/z[0]),'tank in the same %.0f%%'%(100*z[6]/z[0]))
