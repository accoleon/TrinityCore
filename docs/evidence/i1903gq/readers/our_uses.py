"""ours, whole keystone from the telemetry: per use capacity taken; per heavy window without barrier: was the vessel on cooldown, ready, or up on others."""
from a5 import *
import bisect
tot=[]; W=[]; per=[]
for n in P24+P20:
    r=ours(n); ev=r.d['ev']; u=[e[0] for e in ev if e[2]=='trinket/used' and e[5]['spell']==1291894 and e[5]['result']==0]; deaths=[e for e in ev if e[2]=='damage/taken' and e[5].get('killed') and e[1] in r.role]
    per.append(((r.hoard)/60,len(u)))
    H=[]; 
    for e in ev:
        if e[2]=='damage/taken' and e[1] in r.role:
            m=re.search(r'1307578:(\d+)',e[5].get('absorbs') or ''); H.append((e[0],e[1],e[5]['health_removed']+e[5]['absorbed'],int(m[1]) if m else 0))
    for i,t in enumerate(u):
        s=sum(h[3] for h in H if t<=h[0]<=t+23); near=[h for h in H if t<=h[0]<=t+20]; mem=len({h[1] for h in near if h[3]})
        nd=sum(1 for e in deaths if t-120<e[0]<=t)
        print(n,round(t),'absorbed',round(s/1e3),'members',mem,'| alive',len(alive(r,t)),'| 5 s before',round(sum(h[2] for h in H if t-5<=h[0]<t)/1e3),'20 s after',round(sum(h[2] for h in near)/1e3),'gap',round(t-u[i-1]) if i else '-', 'end' if t+20>r.hoard else '')
        if t+20<=r.hoard: tot.append((n[0],s))
    for x in our_rows(n):
        last=max((q for q in u if q<=x['t']+3),default=None); nxt=min((q for q in u if q>x['t']),default=None)
        W.append((n,x['spec'],round(x['t']),x['up'],round(x['since']),round(nxt-x['t']) if nxt else None,x['nm'],round(x['abs']/x['mx'],2)))
for c in 'ut':
    v=[s for a,s in tot if a==c]; print(c,'uses before the end',len(v),'mean',round(st.mean(v)/1e3),'median',round(st.median(v)/1e3),'per minute',sum(b for (a,b),n in zip(per,P24+P20) if n[0]==c)/sum(a for (a,b),n in zip(per,P24+P20) if n[0]==c))
for w in W:
    if w[0][0]=='u': print(w)
