"""how far Arms goes from the spot it cast Bladestorm, over its length; the references with positions, and ours (PKL)"""
import sys,pickle,math,statistics as st
from lib import *
S=pickle.load(open(sys.argv[1],'rb')); 
for x in('27596246','26582959','27681167','27700909','22980036'):
    r=ref(x); g=[a for a,i in r.players().items() if i['spec'].endswith('Arms')][0]; P=r.positions().get('%d.0'%g,[]); out=[]
    for e in r.events('Casts','Friendlies',check=False):
        if e['type']=='cast' and e.get('sourceID')==g and e['abilityGameID'] in(446035,227847):
            t=r.fs(e['timestamp']); w=[p for p in P if t-.3<=p[0]<=t+4.6]
            if len(w)>5: out.append(max(math.hypot(p[1]-w[0][1],p[2]-w[0][2]) for p in w))
    if out: out.sort(); print(x,len(out),'p50 %.1f p75 %.1f p90 %.1f max %.1f'%(st.median(out),out[len(out)*3//4],out[len(out)*9//10],out[-1]))
out=[]
for k,s in S.items():
    if k=='ref': continue
    g=[a for a,v in s['who'].items() if v=='Arms'][0]
    for t,p,sp,tg,d in s['C']:
        if p==g and sp in(446035,227847):
            w=[(x,y) for u,q,f,dd,x,y in s['X'] if q==g and x and t-.3<=u<=t+4.6]
            if len(w)>3: out.append(max(math.hypot(a-w[0][0],b-w[0][1]) for a,b in w))
out.sort(); print('ours',[round(x,1) for x in out])
