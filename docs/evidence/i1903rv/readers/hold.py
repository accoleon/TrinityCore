"""hold.py: worth of the recorded uses of a major cooldown (damage of the 20 s after by creatures alive, .5 of the member's rate there) beside the best schedule on the same timeline (dynamic programme, cooldown = the least gap both sides show)"""
import collections as C
from gap import S,tot
from majors import CD,uses
import lib
rate=C.defaultdict(lambda:[0,0])
al={}
for k,s in S.items():
    T=tot(s); al[k]=[min(16,len([g for g in s.alive.get(i,()) if T[g]>1e6])) if s.fight[i] else 0 for i in range(s.n)]
    if s.s['lv']!=24: continue
    for i in range(s.n):
        n=al[k][i]
        if n:
            for q in lib.SPECS: r=rate[q,s.inboss[i],n]; r[0]+=1; r[1]+=s.dmg[q].get(i,0)
def r(q,b,n):
    if not n: return 0
    v=rate.get((q,b,n)) or rate.get((q,False,n)); return v[1]/v[0] if v and v[0] else 0
CDN={'Avatar':(20,55),'Ascendance':(18,120),'Blades':(16,90),'DRW':(16,90),'Wings':(20,90)}
if __name__=='__main__':
    for (q,x),nm in CD.items():
        D,cd=CDN[nm]; print('##',nm)
        for k in ['26968381','22980036']+sorted(k for k in S if k[:2]=='rg'):
            s=S[k]; v=[r(q,s.inboss[i],al[k][i]) for i in range(s.n)]; P=[0]
            for a in v: P.append(P[-1]+a)
            w=lambda t:P[min(s.n,t+D)]-P[t]
            u=uses(s,q,x); act=sum(w(int(t)) for t in u)
            B=[0]*(s.n+cd+2)
            for t in range(s.n-1,-1,-1): B[t]=max(B[t+1],w(t)+B[t+cd])
            # each cooldown as it is ready while a creature fights
            g=0;t=0;m=0
            while t<s.n:
                if al[k][t]: g+=w(t); t+=cd; m+=1
                else: t+=1
            print('  %-9s uses %2d worth %.0f M of best %.0f = %.2f; as ready %.0f (%d uses) | .5 of the difference to the best %.0f M'%(k,len(u),act/1e6,B[0]/1e6,act/B[0],g/1e6,m,(B[0]-act)/2e6))
