# the logged tank at the ridge: when each creature that joins the Avatar's fight is first struck or strikes, against the Avatar's first event, its tombs, its death. usage: logpulls.py
import pickle,collections as C
from parts import *
E='/home/accoleon/wowmidnight-runtime/evidence/'
refs={r['run']:r for r in pickle.load(open(E+'i1903nm-spirit/work/refs.pkl','rb'))}; A=pickle.load(open(E+'i1903np-ridge/work/avatar.pkl','rb'))
for run in (26968381,23320902,23351536,24460440,24953478):
    r=refs[run]; route='blood' if run==26968381 else f'log-{run}'; L=log(route,refs); print('##',run,'ridge begins',round(L['b'][3]),'ends',round(L['b'][4]))
    for (aid,ai),ev in A[run].items():
        u=r['U'].get((aid,ai)) or r['U'].get((aid,0))
        if not u or not u['ev']: continue
        a,z=u['ev'][0][0],u['ev'][-1][0]; tb=[round(t-a) for t,ty,s in ev if s==1241463 and ty=='cast']; pv=[round(t-a) for t,ty,s in ev if s==1240280 and ty=='cast']
        J=[]
        for k,v in r['U'].items():
            if not v['ev'] or v['name']=='Glacial Tomb': continue
            t=v['ev'][0][0]
            if a-25<=t<=z+15: J.append((round(t-a),v['name'][:18],v['entry'],round(v['ev'][-1][0]-a)))
        g=[]
        for j in sorted(J):
            if g and j[0]-g[-1][0]<=4: g[-1][1].append(j)
            else: g.append([j[0],[j]])
        print(f"  Avatar {ai} from {a:.0f} lives {z-a:.0f} s, tombs {tb}, Pulverize {pv}")
        for t,x in g: print('     +%d'%t,len(x),dict(C.Counter(n for _,n,_,_ in x)),'dead at',sorted(q[3] for q in x)[-1])
