"""lever.py: upper bounds in the replay of hsim.py: what each lever would save, same rows (base.dsl), 30 seeds a pull"""
import hsim as X,simbase as B,pickle,copy,sys,collections
from concurrent.futures import ProcessPoolExecutor
BEL=(1234681,1235125)
def mod(G,name):
    G=copy.deepcopy(G)
    for g in G:
        hits=sorted(t for t,_ in g['phit'])
        waves=[]
        for t in sorted(t for m in g['lossid'] for t,a,s in g['lossid'][m] if s==1234734):
            if not waves or t-waves[-1][-1]>8: waves.append([t])
            else: waves[-1].append(t)
        def bi(t): return next((i+1 for i,h in enumerate(hits) if h-.5<=t<=h+2),0)
        def vi(t): return next((i+1 for i,w in enumerate(waves) if w[0]-.2<=t<=w[-1]+.2),0)
        for m in g['lossid']:
            r=[]
            for t,a,s in g['lossid'][m]:
                k=1.
                if name=='healerbel36' and m=='Kuko' and s in BEL and bi(t) in(3,6): k=.6
                if name=='healerallbel' and m=='Kuko' and s in BEL: k=.8
                if name=='feralvol15' and m=='Tufl' and s==1234734 and vi(t) in(1,5): k=.8
                if name=='dealersvol' and g['role'][m]=='d' and s==1234734: k=.8
                if name=='nospores_healer' and m=='Kuko' and s==1234846: k=0
                if name=='nospores_dealers' and g['role'][m]=='d' and s==1234846: k=0
                if name=='nospores' and g['role'][m]!='t' and s==1234846: k=0
                if name=='all5' : k=.95
                if name=='all10' : k=.9
                if a*k>0: r.append((t,a*k,s))
            g['lossid'][m]=r; g['loss'][m]=[(x[0],x[1]) for x in r]
    return G
def job(name):
    G=mod(pickle.load(open('hoard.pkl','rb')),name); rows=B.Rows('base.dsl'); out=[]; amp=X.AMP*(1.1 if name=='heal10' else 1)
    if name=='mana': X.GAIN=9000.
    X.H.BUD='old'
    for gi,g in enumerate(G):
        for sd in range(30):
            s=X.H(g,rows,seed=sd,factor=1.,opt={'amp':amp}); s.run(); d=min(s.dead.items(),key=lambda x:x[1]) if s.dead else None
            out.append((gi,sd,d,min(h for t,m,h in s.hist)))
    return name,out
def main():
    N=['base','mana','heal10','healerbel36','healerallbel','feralvol15','dealersvol','nospores_healer','nospores_dealers','nospores','all5','all10']
    with ProcessPoolExecutor(5) as ex: R=dict(ex.map(job,N))
    b=R['base']
    for n in N:
        o=R[n]; de=[x for x in o if x[2]]
        w=sum(1 for x,y in zip(b,o) if x[2] and not y[2]); l=sum(1 for x,y in zip(b,o) if y[2] and not x[2])
        print(f"{n:17} dies {len(de)}/{len(o)} saved {w} lost {l} | first death by", dict(collections.Counter(x[2][0] for x in de)))
    print('base first death time/20s',sorted(collections.Counter((int(x[2][1]//20)*20,x[2][0]) for x in b if x[2]).items()))
if __name__=='__main__': main()
