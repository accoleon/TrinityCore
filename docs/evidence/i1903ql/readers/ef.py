from w import *
import math
R=json.load(open('ref.json'));H=C.Counter()
for x in R['done']:
    if x[2]==245567:H[x[3],x[1]]+=x[5]
print('ref effigy damage',{str(k):round(v/1e6,2) for k,v in H.items()})
print('ref hunger casts',[ (round(x[0]),x[3]) for x in R['enemy'] if x[2]==1238801][:12],'max stacks n/a')
for s in('no','qf'):
  for P in mj.load(s+'/p',['aa','ba','bb','bc','bd']):
    F={};K={};D=C.defaultdict(C.Counter);cs=C.Counter();pos={}
    for t,g,f,y,d,x,z in P['ev']:
        if t>700:break
        if f=='pull' and y=='add' and d.get('entry')==245567: pass
        if f=='damage' and y=='done' and d.get('target_entry')==245567:
            u=d['target_guid'];F.setdefault(u,t);D[u][P['mem'].get(g,'?')[:4]]+=d['amount']/1e6
            if d.get('killed'):K[u]=t
        if y=='enemy_cast' and d.get('spell')==1238801: cs[d.get('caster_guid')]+=1
    lo=lambda u:int(u.split('-')[-1],16)
    fc={}
    for e in P['ev']:
        if e[3]=='enemy_cast' and e[4].get('spell')==1238801: fc.setdefault(e[4].get('caster_guid'),[]).append(round(e[0]))
    print(s,P['s'],[(lo(u),'hit',round(F[u]),'dead',round(K[u]) if u in K else None,{k:round(v,1) for k,v in D[u].items()},'casts',fc.get(lo(u),[])[:9]) for u in F][:6],'never hit',[(k,v[:8]) for k,v in fc.items() if k not in {lo(u) for u in F}][:3])
