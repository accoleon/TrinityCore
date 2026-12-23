"""off.py: Arms against the recorded creature places (`Group.pull.stand_pack`, one row in half a second) in waves of 8 or more. Reach: a creature's centre within 10 yd of Arms (Cleave's 8 yd and a hit box). Best: the most creatures within 10 yd of one creature.
Loss: 1 - reached/best. Tables: loss by the distance to the tank and by the tank's walk; the seconds over 12 yd from a standing tank by loss; the lossy seconds by the owner of the walk and by what the victim does."""
import sys,bisect,math,collections as C,pickle,json,ev,lib
from far3 import S,at
def packs(k):
    out=[]
    for t,s,n,by,x,y,z,p in ev.rows(k,"feature='pull' and type='stand_pack'"):
        U=[u.split(':') for u in (p.get('units') or '').split(';') if u]
        out.append((t,[(int(u[0]),float(u[1]),float(u[2])) for u in U],p))
    return out
def owners(k):
    cl=[]; cur=None
    for t,s,nm,by,X,Y,z,p in ev.rows(k,"feature='owner' and type in('claim','release')"):
        if s!='Arms': continue
        if nm.endswith('claim'):
            if cur and cur[1]>t: cur[1]=t
            cur=[t,1e9,p.get('owner'),p.get('caller')]; cl.append(cur)
        elif cur and cur[1]>t and cur[2]==p.get('owner'): cur[1]=t
    return cl
if __name__=='__main__':
    sec={}
    for g in ('rga','rgb'):
        B=C.defaultdict(lambda:[0,0.]); own=C.Counter(); inst=C.Counter(); n=0; rec=[]
        for k in sorted(S):
            if k[:3]!=g: continue
            x=S[k]; pa,pb=sorted(x.s['pos']['Arms']),sorted(x.s['pos']['Blood']); P=packs(k); T=[p[0] for p in P]; O=owners(k); dead=[(a,b) for s,a,b in x.s['dead'] if s in('Arms','Blood')]
            for t in x.trash:
                if len(x.alive[t])<8 or any(a<=t<=b for a,b in dead): continue
                j=bisect.bisect_left(T,t+.5); j=min((i for i in (j-1,j) if 0<=i<len(T)),key=lambda i:abs(T[i]-t-.5),default=None)
                if j is None or abs(T[j]-t-.5)>1: continue
                U=P[j][1]; tt=T[j]
                if len(U)<6: continue
                a,b,b0,b1=at(pa,tt),at(pb,tt),at(pb,tt-1.5),at(pb,tt+1.5)
                if not(a and b and b0 and b1): continue
                best=max(sum(math.dist(u[1:],v[1:])<=10 for v in U) for u in U); r=sum(math.dist(a,u[1:])<=10 for u in U); loss=max(0,1-r/best)
                w='walk' if math.dist(b0,b1)>12 else 'stand'; d=math.dist(a,b); q='0-12' if d<12 else '12-25' if d<25 else '25+'
                c=B[w,q]; c[0]+=1; c[1]+=loss; n+=1
                o=next((c for c in reversed(O) if c[0]<=tt and c[1]>=tt),None); o=f'{o[2]}:{o[3]}' if o else 'none'
                a0,a1=at(pa,tt-.5),at(pa,tt+.5); m='moves' if a0 and a1 and math.dist(a0,a1)>2 else 'stands'
                rec.append((k,tt,w,q,round(loss,2),o,m,round(d),r,best,len(U)))
        sec[g]=rec; tot=sum(c[1] for c in B.values())
        print(g,'seconds',n,'lost',round(tot,1),{a:(c[0],'lost',round(c[1],1),'mean',round(c[1]/c[0],2)) for a,c in sorted(B.items())})
        for w in('stand','walk'):
            print('  ',w,'lost seconds by owner',[(o,round(v,1)) for o,v in C.Counter({o:sum(r[4] for r in rec if r[2]==w and f'{r[5]}|{r[6]}'==o) for o in {f'{r[5]}|{r[6]}' for r in rec}}).most_common(12)])
        far=[r for r in rec if r[2]=='stand' and r[3]=='12-25']; print('   standing, 12-25 yd:',len(far),'in the pack (loss under 0.25)',sum(r[4]<.25 for r in far),'out',sum(r[4]>=.25 for r in far))
    pickle.dump(sec,open('off.pkl','wb'))
