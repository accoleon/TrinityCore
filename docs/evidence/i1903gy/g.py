"""gathers(): one dict per first and second gather: decide row, draw start (tank's first creature hit or engaged), stand forming (last 'regroup' secure held/bound, else 5 fighting within 10yd), first death"""
import pickle,sys,math
import os
FILES=[('n1','n1.pkl')] if os.environ.get('NEW') else [('p50','p50.pkl'),('p5','p5.pkl'),('p6','p6.pkl'),('c1','c1.pkl'),('c2','c2.pkl'),('c3','c3.pkl')]
def parties():
    for r,f in FILES:
        P=pickle.load(open('/tmp/gy/'+f,'rb'))
        for s,p in sorted(P.items()): yield r,s,p
def gathers(n=2):
    for r,s,p in parties():
        R=p['rows']; tank=[g for g,v in p['members'].items() if v=='Brew'][0]
        dec=[(t,d) for t,g,k,x,y,d in R if k=='pull.capacity' and d.get('result')=='decide']
        # keep decisions followed by a chain draw; merge re-decisions within 25 s of each other
        out=[]
        for t,d in dec:
            if out and t-out[-1][0]<25: continue
            out.append((t,d))
        deaths=[(t,g) for t,g,k,x,y,d in R if k=='death.died']
        for i,(t,d) in enumerate(out[:n]):
            end=out[i+1][0] if i+1<len(out) else t+200
            yield dict(run=r,party=s,i=i+1,p=p,R=R,tank=tank,t0=t,dec=d,end=min(end,t+200),deaths=[x for x in deaths if t<x[0]<min(end,t+200)+30])
