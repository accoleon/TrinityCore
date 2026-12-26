from mix import *; import statistics as S
def cum(ev,lo,hi):
    c=C.Counter()
    for t,s,a,*_ in ev:
        if lo<=t<hi: c[s]+=a
    return c
for route,ps in (('blood',(J+'qt.sqlite','/tmp/rv/rm.sqlite',J+'rh.sqlite')),('log-23320902',(J+'qx.sqlite','/tmp/rv/rm.sqlite')),('log-24460440',(J+'qx.sqlite','/tmp/rv/rm.sqlite')),('log-24953478',(J+'qx.sqlite','/tmp/rv/rm.sqlite'))):
    r=refev(route); tr=min(t for t in range(20,60) if sum(cum(r,t,t+5).values())>1.2e7)
    print(route,'first 30 s from the stand: log', {k[:9]:round(v/1e6) for k,v in cum(r,tr,tr+30).items()})
    for p in ps:
        A=[]
        for P in ours(p,route):
            e=ourev(P,150); t0=min(t for t in range(20,80) if sum(cum(e,t,t+5).values())>1.2e7); c=cum(e,t0,t0+30); A.append((t0,c))
        ks=A[0][1].keys(); print('   ',p.split('/')[-1],'t0',[a for a,_ in A],{k[:9]:round(S.mean(c[k] for _,c in A)/1e6) for k in ks},'party',[round(sum(c.values())/1e6) for _,c in A])
