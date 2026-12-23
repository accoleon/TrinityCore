# q4b.py: Holy in the 20 s before each bellow (no death in it): Holy Shock and Cleanse uses, mana at the bellow, yards walked (logs: positions of its casts and heals).
import pickle,statistics as st,collections,math
from norm import bell
from plan import role
X=pickle.load(open('norm.pkl','rb')); O=pickle.load(open('ref24.pkl','rb')); R=collections.defaultdict(list)
for q in X:
    s=q['src']; B=bell(q)
    if s=='log':
        o=next(o for o in O if f"{o['code'][:4]}+{o['lv']}"==q['id'])
    for i,b in enumerate(B[1:],2):
        if any(b-20<t<b+1 for t,_ in q['death']): continue
        w=lambda t:b-20<t<=b
        if s=='log':
            R[s,'shock'].append(sum(c['m']=='Holy' and c['s']==20473 and w(c['t']) for c in q['cast'])); R[s,'cleanse'].append(sum(c['m']=='Holy' and c['s']==4987 and w(c['t']) for c in q['cast']))
            c=[c for c in q['cast'] if c['m']=='Holy' and w(c['t']) and c.get('x') is not None]
            m=[r['amount']/r['max']*100 for x in c for r in (x.get('res') or []) if r.get('type')==0 and r.get('max')]
            if m: R[s,'mana'].append((i,m[-1]))
            R[s,'yards'].append(sum(math.hypot(a['x']-z['x'],a['y']-z['y'])/100 for a,z in zip(c,c[1:])))
        else:
            ev=[(t,ty,d) for t,n,fe,ty,d in q['raw']['ev'] if fe=='rotation' and role(n)=='Holy' and w(t)]
            for nm,ids in(('shock',{20473}),('cleanse',{4987})):
                R[s,nm].append(max(sum(ty==k and d.get('spell') in ids for t,ty,d in ev) for k in('cast','dispel_cast','cast_verified','cast_unverified')))
            m=[d['power_before'] for t,ty,d in ev if d.get('power_before') and d['power_before']>1000]
            if m: R[s,'mana'].append((i,m[-1]))
            y=[d['distance'] for t,n,fe,ty,d in q['raw']['ev'] if (fe,ty)==('controller','order') and d.get('kind')=='soak' and d['state']=='landed' and role(d['bot'])=='Holy' and w(t)]
            R[s,'soakyards'].append(sum(y))
for k,v in R.items():
    if k[1]=='mana':
        g=collections.defaultdict(list); [g[i].append(m) for i,m in v]; print(k,{i:round(st.median(x),1) for i,x in sorted(g.items())})
    else: print(k,'n',len(v),'mean',round(st.mean(v),2),'median',round(st.median(v),2))
print(collections.Counter((ty) for q in X if q['src']=='ours' for t,n,fe,ty,d in q['raw']['ev'] if d.get('spell')==20473))
print(next(((ty,d) for q in X if q['src']=='ours' for t,n,fe,ty,d in q['raw']['ev'] if fe=='rotation' and ty=='cast_verified' and role(n)=='Holy'),None))
