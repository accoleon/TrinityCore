"""bear.py: replay with all corrections: Bear Form of the Feral after a volley's first throw when it has neither Barkskin nor Bear Form (a throw takes 1/1.35)"""
import pot3,hsim as X,simbase as B,pickle,collections,statistics as st
from lib import *
from concurrent.futures import ProcessPoolExecutor
def stand():
    out=[]
    for db in('r10.sqlite','r11.sqlite'):
        for c,R,i,a,b,res,nm,k0 in pulls(db):
            T0=[g for g,x in nm.items() if x[0].startswith('Tufl')][0]; iv=[]
            for t,g,ty,d in ev(c,R,nm,a-10000,b,"feature='metrics' and type='aura'"):
                if g==T0 and d['spell'] in(22812,61336,5487) and d['what']=='apply': iv.append(((t-a)/1000,(t-a)/1000+(8 if d['spell']!=5487 else 2.5)))
            out.append(iv)
    return out
def job(a):
    bear,rows_,bud,mode,rec,ST=a; G=pickle.load(open('hoard.pkl','rb')); n=0
    if bear:
        for g,iv in zip(G,ST):
            last=-99; r=[]
            for t,x,s in g['lossid']['Tufl']:
                if s==1234734:
                    if t-last<6 and not any(p<=t<=q for p,q in iv): x/=1.35; n+=1
                    last=t if t-last>6 else last
                r.append((t,x,s))
            g['lossid']['Tufl']=r; g['loss']['Tufl']=[(q[0],q[1]) for q in r]
    pot3.Q.MODE=mode; pot3.Q.WHO=('Kuko','Tufl','Tret','Saed'); pot3.Q.BUD=bud; rows=B.Rows(rows_); out=[]
    for gi,g in enumerate(G):
        for m in pot3.Q.WHO: g['other'][m]=[x for x in g['other'][m] if not(x[1]>380e3 and any(q==m and abs(x[0]-p)<.6 for q,p in rec[gi]))]
        for sd in range(40):
            s=pot3.Q(g,rows,seed=sd,factor=1.,opt={'amp':X.AMP}); s.run(); d=min(s.dead.items(),key=lambda x:x[1]) if s.dead else None; out.append((gi,sd,d,min(h for t,m,h in s.hist)))
    return n,out
def main():
    rec=pot3.recorded(); ST=stand(); N=[(0,'base.dsl','old','now'),(0,'v_hw60.dsl','boss','die'),(1,'v_hw60.dsl','boss','die'),(1,'base.dsl','old','now')]
    with ProcessPoolExecutor(4) as ex: R=list(ex.map(job,[n+(rec,ST) for n in N]))
    b=R[0][1]
    for n,(k,o) in zip(N,R):
        de=[x for x in o if x[2]]; w=sum(1 for x,y in zip(b,o) if x[2] and not y[2]); l=sum(1 for x,y in zip(b,o) if y[2] and not x[2])
        print(n,'throws in Bear',k,f"dies {len(de)}/{len(o)} saved {w} lost {l} |",dict(collections.Counter(x[2][0] for x in de)),'| by cycle',[sum(1 for x in de if 40*k<=x[2][1]+20<40*k+40) for k in range(8)])
if __name__=='__main__': main()
