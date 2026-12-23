"""gripreplay2.py: death of the carried Beasttamers when pulled beside Nalorakk at the first free seconds: until the pull their recorded loss of health, after it the loss a creature in the cleave had in the same second of the same key (the Loyal Saberfangs while they live, after them the Beasttamers' own seconds within 12 yd of him)"""
from lib import *; import math, statistics as st
tot=[]
for s,k in (('qr','aa'),('qr','ac'),('qr','ad'),('qf','aa'),('qf','ab')):
    P=load(s,k); a=[x for x in P['enc'] if x[0]=='Nalorakk'][0][1]
    bo=[];bp=C.defaultdict(list);am=C.defaultdict(C.Counter);kill={};shots=[];sf=C.defaultdict(C.Counter);sk={}
    for e in P['ev']:
        d=e[4];t=e[0]-a
        if not -40<t<130: continue
        if d.get('caster_x') and d.get('caster_entry')==246404: bo.append((t,d['caster_x'],d['caster_y'],(d.get('cast_ms') or 0)/1000))
        if d.get('caster_x') and d.get('caster_entry')==245145: bp[str(d['caster_guid'])].append((t,d['caster_x'],d['caster_y']))
        if e[2]=='damage' and e[3]=='done' and d.get('target_entry') in(245145,245190):
            g=str(int(d['target_guid'].split('-')[-1],16)); (am if d['target_entry']==245145 else sf)[g][math.floor(t)]+=d['amount']
            if d.get('killed'): (kill if d['target_entry']==245145 else sk)[g]=t
        if e[2]=='damage' and e[3]=='taken' and d.get('source_entry')==245145 and t>0: shots.append((t,d.get('health_removed',0)/max(1,d.get('max_hp',1))))
    isfar=lambda g,t: math.dist(min(bp[g],key=lambda q:abs(q[0]-t))[1:3],min(bo,key=lambda q:abs(q[0]-t))[1:3])>12
    own=st.mean([am[g][t] for g in bp for t in range(30,int(kill[g])) if not isfar(g,t)] or [0.25e6])
    def rate(t):
        v=[sf[g][u] for g in sf for u in range(t-1,t+2) if u<sk.get(g,0)-1]
        return st.mean(v) if v else own
    free=[t/2 for t in range(12,60) if all(not(q[0]-.3<=t/2<=q[0]+q[3]+.3) for q in bo)]
    T0=free[0]; T1=next(x for x in free if x>=T0+1)
    new=[]
    for j,g in enumerate(sorted(bp,key=lambda g:-kill[g])):
        T=T0 if j==0 else T1; left=sum(am[g].values()); left-=sum(v for t,v in am[g].items() if t<T) ; t=int(T)
        while left>0: left-= max(rate(t),am[g][t] if t<kill[g] else 0) if isfar(g,t) or t>=kill[g] else am[g][t]; t+=1
        new.append((g,kill[g],t))
    h=sum(x for t,x in shots); nh=h*sum(min(n,o) for g,o,n in new)/sum(o for g,o,n in new)
    tot.append((max(o for g,o,n in new),max(n for g,o,n in new),h,nh)); print(s,k,'pulled at',T0,T1,[f'{g}: {o:.0f} -> {n}' for g,o,n in new],'shots %.1f -> %.1f healths'%(h,nh),'share of the cleave loss after the Saberfangs %.2f M/s'%(own/1e6))
print('last Beasttamer dead, mean %.0f -> %.0f s; shots %.1f -> %.1f healths a fight; log +21: 66 s, 3.1; log +24: 112 s, 6.2'%tuple(st.mean(x[i] for x in tot) for i in range(4)))
