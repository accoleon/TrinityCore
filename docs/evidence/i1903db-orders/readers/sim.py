"""How long the fetch of the pack beside the Spirit of Hunger 11000565 waits for its walk, by the phase of the walk: the shares of the 90-odd seconds of the loop.
usage: sim.py REACH_YD TAIL_YD TAIL_REACH_YD PACE"""
import math,sys
R,TY,TR,PACE=(float(v) for v in sys.argv[1:5])
W=[(4161,-5116,0),(4168,-5133,0),(4194,-5152,5.3),(4168,-5133,0),(4161,-5116,0),(4162,-5091,0),(4167,-5071,5.3),(4162,-5091,0)]
def track(p,v=2.5):
    out=[(0,)+W[0][:2]]; t=0
    for k in range(1,60):
        a,b=W[(k-1)%8],W[k%8]; t+=math.dist(a[:2],b[:2])/v; out.append((t,)+b[:2])
        if b[2]: t+=b[2]; out.append((t,)+b[:2])
    return out
TRK=track(0); LOOP=sum(math.dist(W[i][:2],W[(i+1)%8][:2]) for i in range(8))/2.5+10.6
def at(tr,t):
    for a,b in zip(tr,tr[1:]):
        if t<b[0]: f=(t-a[0])/(b[0]-a[0]) if b[0]>a[0] else 1; return a[1]+f*(b[1]-a[1]),a[2]+f*(b[2]-a[2])
class Way:
    def __init__(s,p): s.p=[(0,)+p[0]]; [s.p.append((s.p[-1][0]+math.dist(a,b),)+b) for a,b in zip(p,p[1:])]
    def at(s,y):
        if y<=0: return s.p[0][1:]
        for a,b in zip(s.p,s.p[1:]):
            if y<b[0]: f=(y-a[0])/(b[0]-a[0]); return a[1]+f*(b[1]-a[1]),a[2]+f*(b[2]-a[2])
        return s.p[-1][1:]
DRAW=(4188,-5068)
OUTS={"west":Way([(4130,-5130),(4141,-5118),(4150,-5103),(4165,-5090),DRAW]),"south":Way([(4206,-5176),(4183,-5166),(4168,-5145),(4164,-5120),(4167,-5096),DRAW])}
OUTS["south-west"]=Way([(4206,-5176),(4177,-5169),(4150,-5142),(4141,-5121),(4150,-5103),(4165,-5090),DRAW]); OUTS["log"]=Way([(4129,-5126),(4140,-5117),(4151,-5107),(4161,-5097),(4172,-5087),(4183,-5078),DRAW])
B={"walk":Way([DRAW,(4189,-5079),(4162,-5118),(4168,-5145),(4183,-5166),(4210,-5178),(4232,-5189)]),"west":Way([DRAW,(4162,-5091),(4150,-5097),(4141,-5106),(4141,-5121),(4150,-5142),(4177,-5169),(4222,-5181),(4232,-5189)]),"east":Way([DRAW,(4188,-5135),(4188,-5153),(4201,-5170),(4232,-5189)])}
def met(out,back,wait,phase):
    o=out.p[-1][0]/PACE; n=o+2+back.p[-1][0]/PACE; low=1e9; t=0
    while t<n:
        q=at(TRK,phase+wait+t)
        if t<o: pts=[(out.at(t*PACE),R)]
        else: y=max(0,t-o-2)*PACE; pts=[(back.at(y),R)]+([(back.at(y-TY),TR)] if y>TY else [])
        low=min(low,min(math.dist(q,p)-r for p,r in pts)); t+=.5
    return low
for on,o in OUTS.items():
    res=[]; use={}
    for ph in range(0,int(LOOP),3):
        for w in range(0,61):
            ok=[b for b in B if met(o,B[b],w,ph)>0]
            if ok: res.append(w); use[ok[0]]=use.get(ok[0],0)+1; break
        else: res.append(99)
    res.sort(); print(on,"waits",res,"within 0/8/15/30 s:",[round(sum(r<=k for r in res)/len(res),2) for k in(0,8,15,30)],use)
