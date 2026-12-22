"""pot.py: the healer's potion as a decision of the replay (its recorded one removed): when it is drunk, 40 seeds a pull"""
import hsim as X,simbase as B,pickle,copy,sys,collections,statistics as st
from concurrent.futures import ProcessPoolExecutor
SEEDS=40
def drink(mode,s,hp,l25,l10,t):
    """mode: rec = never here (the recorded one stays); now = today's rows; late:T = until T s only when it would die within a second"""
    if mode=='now': return hp<25 or (hp<=50 and l25>=hp)
    if mode.startswith('late'):
        T=float(mode[4:])
        if t<T: return hp<=50 and l10>=hp
        return hp<25 or (hp<=50 and l25>=hp)
    if mode=='die': return hp<=50 and l10>=hp
    return False
class P(X.H):
    MODE='now'
    def tick(S,t):
        super().tick(t)
        if S.MODE!='rec' and S.up(S.h) and not getattr(S,'drunk',None):
            hp=S.hpp(S.h)
            # the row sees the hit's ticks: known loss of the next 2.5 s / 1 s
            l25=100*S.between(S.h,t,t+2.5)/S.max[S.h]; l10=100*S.between(S.h,t,t+1.0)/S.max[S.h]
            if drink(S.MODE,S,hp,l25,l10,t): S.drunk=t; S.at=t+.2
        if getattr(S,'at',None) and t>=S.at and S.up(S.h): S.hp[S.h]=min(S.max[S.h],S.hp[S.h]+5e5); S.at=None
def job(a):
    mode,rows_,bud,moved=a; G=pickle.load(open('hoard.pkl','rb')); P.MODE=mode; X.H.BUD=P.BUD=bud
    if moved:
        import astral; G=astral.mod(G,moved)
    rows=B.Rows(rows_); out=[]
    for gi,g in enumerate(G):
        if mode!='rec': g['other']['Kuko']=[x for x in g['other']['Kuko'] if not(450e3<x[1]<620e3 and any(abs(x[0]-p)<.6 for p in POT[gi]))]
        for sd in range(SEEDS):
            s=P(g,rows,seed=sd,factor=1.,opt={'amp':X.AMP}); s.run(); d=min(s.dead.items(),key=lambda x:x[1]) if s.dead else None
            out.append((gi,sd,d,min(h for t,m,h in s.hist),getattr(s,'drunk',None)))
    return out
POT=[[209.7],[],[49.2],[50.6],[90.5],[55.7],[61.0],[33.9],[89.8],[53.1],[89.2],[59.2],[],[77.3],[]]
def main():
    N=[('rec','base.dsl','old',''),('now','base.dsl','old',''),('die','base.dsl','old',''),('late100','base.dsl','old',''),('late180','base.dsl','old',''),('now','base.dsl','boss',''),('late180','base.dsl','boss',''),('die','base.dsl','boss',''),('die','base.dsl','boss','a36')]
    with ProcessPoolExecutor(5) as ex: R=list(ex.map(job,N))
    b=R[1]
    for n,o in zip(N,R):
        de=[x for x in o if x[2]]; w=sum(1 for x,y in zip(b,o) if x[2] and not y[2]); l=sum(1 for x,y in zip(b,o) if y[2] and not x[2])
        dr=[x[4] for x in o if x[4]]
        print(f"{' '.join(n):28} dies {len(de)}/{len(o)} saved {w} lost {l} |",dict(collections.Counter(x[2][0] for x in de)),'| by cycle',[sum(1 for x in de if 40*k<=x[2][1]+20<40*k+40) for k in range(8)],'| drunk',len(dr),'median',round(st.median(dr)) if dr else '-')
if __name__=='__main__': main()
