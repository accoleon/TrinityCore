import pickle,collections as C
R=pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903ix/work/pk/ref.pkl','rb')); L={}
for t,m,u,e,a in R['done']: x=L.setdefault(u,[t,t,e,0]); x[1]=t; x[3]+=a
rows=sorted(L.items(),key=lambda k:k[1][0]); print(R['forces'],str(R['enemies'])[:600])
for u,x in rows:
    if x[3]>5e5: print(f"{x[0]:7.1f}-{x[1]:7.1f} {x[2]} {R['name'].get(x[2])} {x[3]/1e6:.1f}M dead {[round(d) for d in R['dead'].get(u,[])]}")
