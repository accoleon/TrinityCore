from mc4 import *
from concurrent.futures import ProcessPoolExecutor
def job(a):
    n,p,kw=a; 
    f=dict(fort=lambda t,q,l:q<kw['f'],ci=lambda t,q,l:q<kw['ci'] or l>=kw.get('cil',9),bob=lambda t,q,l:q<kw['bob'],pb=lambda t,q,l,c:(c>=2 and l>=kw['l2'] and q<kw.get('q2',1.1)) or (q<=kw['q1'] and l>=kw['l1']) or l>=kw['big'] or q<=.35)
    return n,p,round(run(p,n=80,**f),3)
if __name__=='__main__':
    b=dict(f=.4,ci=.65,bob=.55,l2=1.,q1=.5,l1=1.,big=9)
    V={'base':{}}
    for k,vs in dict(f=(.3,.35,.5,.6),ci=(.5,.6,.75,.85),bob=(.4,.5,.65,.8),l2=(.6,.8,1.3,1.6,2.,9),q1=(.4,.6,.7,.8),l1=(.5,.75,1.3,1.6),big=(2.,2.5,3.),q2=(.6,.7,.8,.9),cil=(1.5,2.,2.5)).items():
        for v in vs: V[f'{k}={v}']={k:v}
    J=[(n,p,{**b,**v}) for n,v in V.items() for p in(110e3,140e3)]
    import multiprocessing as mp
    with mp.get_context('fork').Pool(16) as P: R=P.map(job,J)
    D={}
    for n,p,r in R: D.setdefault(n,[]).append(r)
    for n,r in D.items(): print(f'{n:10}',r)
    base=dict(fort=F70,ci=CIo,bob=BOo,pb=PBo); print('now',[round(run(p,**base),3) for p in(110e3,140e3)],'old eod',[round(run(p,eod='old',**base),3) for p in(110e3,140e3)])
