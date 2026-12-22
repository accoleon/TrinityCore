"""pot3.py: every damage dealer's and the healer's potion as a decision of the replay"""
import pot,hsim as X,simbase as B,pickle,collections,sys,statistics as st
from lib import *
from concurrent.futures import ProcessPoolExecutor
def recorded():
    out=[]
    for db in('r10.sqlite','r11.sqlite'):
        for c,R,i,a,b,res,nm,k0 in pulls(db):
            out.append({(d['target'][:4],round((t-a)/1000,1)) for t,g,ty,d in ev(c,R,nm,a,b,"feature='heal' and type='done'") if d['spell']==1295247})
    return out
class Q(X.H):
    MODE='now'; WHO=('Kuko',)
    def tick(S,t):
        super().tick(t); D=S.__dict__.setdefault('drunk',{}); W=S.__dict__.setdefault('wait',{})
        for m in S.WHO:
            if m not in D and S.up(m):
                hp=S.hpp(m); l25=100*S.between(m,t,t+2.5)/S.max[m]; l10=100*S.between(m,t,t+1.0)/S.max[m]
                now=hp<25 or (m=='Kuko' and hp<=50 and l25>=hp)
                if (S.MODE=='die' and hp<=50 and l10>=hp) or (S.MODE=='now' and now): D[m]=t; W[m]=t+.2
            if m in W and t>=W[m] and S.up(m): S.hp[m]=min(S.max[m],S.hp[m]+5e5); del W[m]
def job(a):
    mode,who,bud,rec=a; G=pickle.load(open('hoard.pkl','rb')); Q.MODE=mode; Q.WHO=who; Q.BUD=bud; rows=B.Rows('base.dsl'); out=[]
    for gi,g in enumerate(G):
        for m in who: g['other'][m]=[x for x in g['other'][m] if not(x[1]>380e3 and any(q==m and abs(x[0]-p)<.6 for q,p in rec[gi]))]
        for sd in range(40):
            s=Q(g,rows,seed=sd,factor=1.,opt={'amp':X.AMP}); s.run(); d=min(s.dead.items(),key=lambda x:x[1]) if s.dead else None; out.append((gi,sd,d,min(h for t,m,h in s.hist),s.drunk))
    return out
def main():
    rec=recorded(); K=('Kuko',); A=('Kuko','Tufl','Tret','Saed'); N=[('now',A,'old',rec),('die',K,'old',rec),('die',A,'old',rec),('die',A,'boss',rec)]
    with ProcessPoolExecutor(4) as ex: R=list(ex.map(job,N))
    b=R[0]
    for n,o in zip(N,R):
        de=[x for x in o if x[2]]; w=sum(1 for x,y in zip(b,o) if x[2] and not y[2]); l=sum(1 for x,y in zip(b,o) if y[2] and not x[2])
        print(n[0],len(n[1]),n[2],f"dies {len(de)}/{len(o)} saved {w} lost {l} |",dict(collections.Counter(x[2][0] for x in de)),'| by cycle',[sum(1 for x in de if 40*k<=x[2][1]+20<40*k+40) for k in range(8)],'| drunk',{m:(sum(1 for x in o if m in x[4]),round(st.median([x[4][m] for x in o if m in x[4]] or [0]))) for m in n[1]})
if __name__=='__main__': main()
