import pickle,collections,bisect,math,statistics as st
exec(open('/tmp/fs/spells.py').read().split("rows=coll")[0])
def at(v,t):
    i=bisect.bisect_left(v,(t,))-1
    return v[i][1] if i>=0 else 1.
def near(P,t):
    i=bisect.bisect_left(P,(t,)); c=[P[j] for j in(i-1,i) if 0<=j<len(P)]
    return min(c,key=lambda p:abs(p[0]-t)) if c else None
sm=collections.Counter(); W=collections.Counter(); det=[]
for o in O:
    if o['set']=='ref' or o['mx']<7: continue
    first=None
    for t,m in o['dead']:
        if first is None: first=(t,m)
    if not first: sm['no death']+=1; continue
    t,m=first; r={'t':'tank','h':'healer','d':'dealer'}[o['role'][m]]; sm['first death '+r]+=1
    a=o['alive'][min(int(t),len(o['alive'])-1)]
    P=near(o['mpos'].get(m,[]),t); Q=near(o['pos'],t); d=math.dist(P[1:3],Q[1:3]) if P and Q else -1
    v=o['hp'].get(m,[]); hs=[round(100*at(v,t-x)) for x in(10,6,4,2,1)]
    got=sum(h[3] for h in o['heals'] if h[1]==m and t-6<=h[0]<=t)
    cs=[(round(c[0]-t,1),N.get(c[2],c[2])) for c in o['casts'] if t-8<=c[0]<=t]
    last=max((s for s,f in v if f>=.8 and s<t),default=None); dur=t-last if last else None
    det.append((r,o['set'],a,round(d),hs,round(got/1e3),None if dur is None else round(dur,1),cs))
print(sm)
for r in('tank','dealer','healer'):
    x=[d for d in det if d[0]==r]; du=sorted(d[6] for d in x if d[6] is not None); print(r,len(x),'seconds from its last 80% to its death',[du[int(len(du)*q)] for q in(.1,.25,.5,.75,.9)] if du else None,'over 40 yd',sum(d[3]>40 for d in x),'median healing from the healer in 6 s',st.median(d[5] for d in x))
    c=collections.Counter(n for d in x for _,n in d[7]); print('   casts in the last 8 s, each',{k:round(v/len(x),2) for k,v in c.most_common(14)})
import random; random.seed(3)
for d in random.sample(det,22): print(d)
