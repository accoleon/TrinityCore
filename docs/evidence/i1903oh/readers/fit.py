# largest serial recharge R (2 charges, +1 per barrel gain or refresh) with every Keg Smash backed by a charge, and the charges at each filler
from d import *; from sum import casts
def load(k):
    T=[g for g in k['M'] if k['M'][g][2]=='tank'][0]
    hits=[(t-k['s'])/1000 for (t,) in c.execute("select distinct t from damage_done where run_id=? and guid=? and spell=121253 and t between ? and ? order by t",(k['run'],T,k['s'],k['s']+126000))]
    ks=[a for a,s in casts(k,T,0,125) if s==121253]
    for h in hits:
        if not any(-0.2<h-a<1.2 for a in ks): ks.append(h-0.5)
    A=[((t-k['s'])/1000,s,w) for t,s,w in c.execute("select t,spell,what from member_aura where run_id=? and guid=? and spell in(228563,1265307) and t between ? and ? order by t",(k['run'],T,k['s']-5000,k['s']+126000))]
    bar=[a for a,s,w in A if s==1265307 and w in(0,1)]
    def up(t):
        st=None
        for a,s,w in A:
            if s==228563 and a<t-0.05: st=w
        return st in(0,1)
    fil=[a for a,s in casts(k,T,30,125) if s==100780 and not up(a)]
    return sorted(ks),bar,fil
def sim(ks,bar,fil,R):
    q=[];bad=0;at=[]
    for t,w in sorted([(a,'k') for a in ks]+[(a-0.001,'b') for a in bar]+[(a,'f') for a in fil]):
        q=[e for e in q if e>t]
        if w=='k':
            if len(q)>=2: bad+=1
            q.append((q[-1] if q else t)+R)
        elif w=='b': q=q[:-1]
        else: at.append(2-len(q))
    return bad,at
L=[(k['name'],)+load(k) for k in keys()]
if __name__=='__main__':
    for R in (4,5,6,6.5,7,7.5,8,9,10,12,15,20,30,60):
        r=[sim(a,b,f,R) for n,a,b,f in L]
        print(R,'casts without a charge',sum(x[0] for x in r),'of',sum(len(l[1]) for l in L),'fillers with a charge',sum(sum(1 for y in x[1] if y>0) for x in r),'of',sum(len(x[1]) for x in r))
    for n,a,b,f in L: print(n,'barrels',[round(x,1) for x in b])
