"""astral.py: replay: Astral Shift moved to other bellows, the healer topping itself up before one, Spores moved to the tank"""
import hsim as X,simbase as B,pickle,copy,sys,collections,statistics as st
from concurrent.futures import ProcessPoolExecutor
BEL=(1234681,1235125)
from mkastral import AST
def mod(G,name):
    G=copy.deepcopy(G)
    for gi,g in enumerate(G):
        hits=sorted(t for t,_ in g['phit']); on=[(t,t+12) for t in AST[gi]]
        want={'a36':(3,6),'a25':(2,5),'a147':(1,4,7),'a15':(1,5)}.get(name.split('+')[0])
        if want:
            new=[(hits[k-1]-1.5,hits[k-1]+10.5) for k in want if k<=len(hits)]
            r=[]
            for t,a,s in g['lossid']['Kuko']:
                if any(x<=t<y for x,y in on): a/=.6
                if any(x<=t<y for x,y in new): a*=.6
                r.append((t,a,s))
            g['lossid']['Kuko']=r
        if 'tank' in name:
            who=[m for m in g['role'] if g['role'][m]!='t' and (g['role'][m]=='d' or 'tankall' in name)]
            mv=[]
            for m in who:
                keep=[]
                for t,a,s in g['lossid'][m]:
                    if s==1234846: mv.append((t,a/g['max'][m]*1.041e6*.95,s))
                    else: keep.append((t,a,s))
                g['lossid'][m]=keep
            g['lossid']['Viad']=sorted(g['lossid']['Viad']+mv)
        for m in g['loss']: g['loss'][m]=[(x[0],x[1]) for x in g['lossid'][m]]
    return G
def job(a):
    name,rows_=a; G=mod(pickle.load(open('hoard.pkl','rb')),name); rows=B.Rows(rows_); out=[]
    for gi,g in enumerate(G):
        for sd in range(30):
            s=X.H(g,rows,seed=sd,factor=1.,opt={'amp':X.AMP}); s.run(); d=min(s.dead.items(),key=lambda x:x[1]) if s.dead else None
            out.append((gi,sd,d,min(h for t,m,h in s.hist)))
    return out
def main():
    N=[(n,'base.dsl') for n in('base','a147','a36','a25','a15','tank','tankall','a36+tank')]+[(n,v) for v in('v_self1.dsl','v_self2.dsl') for n in('base','a36')]
    with ProcessPoolExecutor(5) as ex: R=list(ex.map(job,N))
    b=R[0]
    for n,o in zip(N,R):
        de=[x for x in o if x[2]]; w=sum(1 for x,y in zip(b,o) if x[2] and not y[2]); l=sum(1 for x,y in zip(b,o) if y[2] and not x[2])
        print(f"{n[0]:10}{n[1]:13} dies {len(de)}/{len(o)} saved {w} lost {l} |",dict(collections.Counter(x[2][0] for x in de)),'| by 40 s cycle',[sum(1 for x in de if 40*k<=x[2][1]+20<40*k+40) for k in range(8)])
if __name__=='__main__': main()
