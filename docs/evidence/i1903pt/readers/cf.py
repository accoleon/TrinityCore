# counterfactual coverage: the circle at the dealer's feet, at the best spot within melee reach of its target, round the tank, and anywhere
from plib import *
lo,hi=int(sys.argv[1]),int(sys.argv[2])
RR={319175:10,197835:10,280720:10,282449:10,845:8,50622:8,446005:8}
for s in('Rogue-Subtlety','Warrior-Arms'):
    A=C.defaultdict(lambda:[0,0,0,0,0,0,0,0])
    for k,X in D['ours'].items():
        P=PR[k[1]];m=P['m'][s];tk=P['m']['DeathKnight-Blood']
        for sp,t,hit,al,dm in batches(X,s):
            if not lo<=len(al)<=hi or sp==282449: continue
            ms=t*1000+m['B'];row=spat(P,ms,300);p=pos(m,ms);tp=pos(tk,ms)
            if not row or not p or not tp: continue
            o=order(m,ms);R=RR[sp]
            U=[(u[1],u[2]) for u in row[7]]
            if len(U)<8: continue
            i=bisect.bisect_right(m['aT'],ms)-1;a=m['a'][i][1] if i>=0 else {}
            e=o[1]['target_entry'] if o else a.get('entry')
            c=[u for u in row[7] if u[0]==e] or row[7]
            q=min(c,key=lambda u:d2(*p,u[1],u[2]));q=(q[1],q[2])
            cnt=lambda x,y:sum(d2(x,y,*u)<=R+.5 for u in U)
            near=d2(*p,*q)<=6
            best=max(cnt(q[0]+r*math.cos(z*.524),q[1]+r*math.sin(z*.524)) for r in(1.5,4) for z in range(12))
            anyw=max(cnt(*u) for u in U)
            ph='draw' if row[1]<0 else '0-6' if row[1]<6 else '6+'
            for key in((ph,o[1]['role'] if o else 'none'),('all','all')):
                z=A[key];z[0]+=1;z[1]+=len(hit)/len(al);z[2]+=cnt(*p)/len(U);z[3]+=best/len(U);z[4]+=cnt(*tp)/len(U);z[5]+=anyw/len(U);z[6]+=near;z[7]+=len(U)
    print('==',s,'n | struck of living | circle at feet | best spot at its target | round the tank | round the best creature | near its target | creatures')
    for k,z in sorted(A.items()): print('  ',k,z[0],' '.join('%.2f'%(v/z[0]) for v in z[1:]))
