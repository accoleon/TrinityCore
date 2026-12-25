"""Logs: how far each role has gone from the tank's place at the landing, by second; the seconds until a strike; ticks."""
import pickle,math,statistics as S,collections as C
A='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/an/'
D=pickle.load(open(A+'tombcasts.pkl','rb'));L=pickle.load(open(A+'tombdmg.pkl','rb'));P=pickle.load(open('pulv.pkl','rb'))
def at(k,g,t,lim=1.2):
    c=[(abs(c[0]-t),c[5]/100,c[6]/100) for c in k['casts'] if c[1]==g and c[5] is not None and abs(c[0]-t)<=lim]
    return min(c)[1:] if c else None
gaps=[];mv=C.defaultdict(list);far=C.Counter();n=C.Counter();free=[];hit=[]
for r,k in D.items():
    if L.get(r,{}).get('level',0)<18 or r not in P: continue
    pc=[x[0] for x in P[r]['cast'] if x[2]==1240280 and x[1]=='cast']
    tank=next(g for g,p in k['pl'].items() if p[1]=='tank')
    for i,w in enumerate(k['land']):
        s=next((x for x in pc if 0<x-w<30),None); nx=k['land'][i+1]-w if i+1<len(k['land']) else 99
        if s and s-w<nx: gaps.append(round(s-w,1))
        if not s or s-w>10: continue
        t0=at(k,tank,w,2.5)
        if not t0: continue
        for g,p in k['pl'].items():
            tk=[t-w for t,q,a,b in k['tick'] if q==g and 0<t-w<20]; free.append(max(tk) if tk else 0)
            hit.append(any(h[1]==g and abs(h[0]-s)<.6 for h in P[r]['hit']))
            for d in range(0,16):
                a=at(k,g,w+d)
                if a: mv[p[1],d].append(math.dist(a,t0))
print('waves followed by a strike',len(gaps),sorted(gaps)[::6]); print('last tick s after landing deciles',[round(x,1) for x in S.quantiles(free,n=10)],'hit',sum(hit),'of',len(hit))
for ro in('tank','healer','dps'): print(ro,[ '%d:%.0f/%.0f%%'%(d,S.median(mv[ro,d]),100*sum(x>12 for x in mv[ro,d])/len(mv[ro,d])) for d in range(16) if mv[ro,d]])
