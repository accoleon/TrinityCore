import sys; sys.path.insert(0,'/tmp/gy'); from rl import *
import pickle,bisect
REFS=['26582959','27596246','27681167','27700909','22980036','22537757']
w=lambda a:(a+math.pi)%(2*math.pi)-math.pi
A=[Counter() for _ in range(2)];out=[]
for x in REFS:
    r,act,ab,pl,tk,df,de,ca,ce,h,own,t0=load(x);pos=r.positions();P=pos[f'{tk}.0'];ts=[p[0] for p in P]
    for a,b,c in zip(P,P[1:],P[2:]):
        if c[0]-a[0]<2 and math.dist(a[1:3],b[1:3])>4 and math.dist(b[1:3],c[1:3])>4:
            hd=math.atan2(b[2]-a[2],b[1]-a[1]);hd2=math.atan2(c[2]-b[2],c[1]-b[1])
            if abs(w(hd-hd2))<.3:
                A[0][round(math.degrees(w(hd-b[3]))/20)*20]+=1;A[1][round(math.degrees(w(hd+b[3]))/20)*20]+=1
    def near(t):
        i=bisect.bisect_left(ts,t);c=[P[j] for j in(i-1,i) if 0<=j<len(P)];b=min(c,key=lambda p:abs(p[0]-t));return b if abs(b[0]-t)<.5 else None
    for e in df:
        if e.get('targetID')!=tk or e.get('abilityGameID')!=1: continue
        t=r.fs(e['timestamp']);p=near(t);a=r.near(f"{e['sourceID']}.{e.get('sourceInstance',0)}",t,.7)
        i=bisect.bisect_left(ts,t-.6);j=bisect.bisect_left(ts,t+.6);q=P[max(0,i-1):j+1]
        v=math.dist(q[0][1:3],q[-1][1:3])/(q[-1][0]-q[0][0]) if len(q)>1 and .2<q[-1][0]-q[0][0]<3 else None
        out.append((x,pl[tk]['spec'],t-r.fs(t0),v,p and p[3],math.atan2(a[2]-p[2],a[1]-p[1]) if a and p and math.dist(a[1:3],p[1:3])>.7 else None,HT.get(e['hitType'],e['hitType'])))
print('heading-facing',sorted(A[0].items()));print('heading+facing',sorted(A[1].items()))
pickle.dump(out,open('/tmp/gy/fr2.pkl','wb'))
