"""e3.py PKL..: a dealer's seconds with an accepted order on an Effigy: its damage a second in all, on the Effigy, on the median living creature of the stack (not Spirit, Effigy) and on the Spirit; the number of creatures living. extra = on the Effigy less on a stack creature, over (total / living): what an order moves, in shares of the creatures"""
import sys; sys.path.insert(0,'rd')
from common import *
gid=lambda k:int(k.split('-')[-1],16) if isinstance(k,str) else int(k)
A=C.defaultdict(list)
for f in sys.argv[1:]:
    for s,P in pickle.load(open(f,'rb')).items():
        op={};iv=[]
        for t,m,k,d in P['other']:
            if k!='controller.order' or d.get('kind')!='target': continue
            key=(m,d['order_id'])
            if d['state']=='accepted' and d['target_entry']==EFFIGY: op[key]=(t,gid(d['target_guid']))
            elif d['state'] in('landed','missed','refused','cancelled','expired') and key in op: a,g=op.pop(key); iv.append((m,g,a,t))
        D=C.defaultdict(list)
        for x in P['done']: D[gid(x[5])].append(x)
        span={g:(min(x[0] for x in v),max(x[0] for x in v),v[0][4],sum(x[3] for x in v)) for g,v in D.items()}
        for m,g,a,z in iv:
            a+=1
            if z-a<2 or g not in span: continue
            w=[x for x in P['done'] if x[1]==m and a<=x[0]<=z]; tot=sum(x[3] for x in w)/(z-a)
            by=C.Counter()
            for x in w: by[gid(x[5])]+=x[3]/(z-a)
            live=[h for h,(l,u,e,am) in span.items() if l<=a+1 and u>=z-1 and e not in(EFFIGY,SPIRIT)]
            sp=[h for h,(l,u,e,am) in span.items() if e==SPIRIT and l<=a and u>=z]
            if len(live)<5: continue
            n=len(live)+1+len(sp); off=med([by[h] for h in live])
            A[m].append((tot,by[g],off,by[sp[0]] if sp else None,n,(by[g]-off)*n/tot if tot else None))
for m,v in A.items():
    print(m,len(v),*(f'{k} {med([x[i] for x in v if x[i] is not None])/(1e3 if i<4 else 1):.2f}' for i,k in enumerate(('total','on it','stack creature','Spirit','living','extra share'))))
