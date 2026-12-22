"""bellow.py WORKDIR : the way back to The Hoardmonger after Ravenous Bellow's knockback (1235125): seconds from the landing to the first strike, yards, and what the
movement-ability asks answered in between."""
import collections as C,json,math,statistics as S,sys
from table import O,idle
A=C.defaultdict(list);W=C.defaultdict(C.Counter)
for x in O:
    if x['boss']!='The Hoardmonger' or x['spec'] not in('Arms','Feral','Outlaw','Subtlety','Blood','Brewmaster'): continue
    ev=x['ev']; g=idle(x['casts'],x['alive'])
    for i,(t,k,p,px,py) in enumerate(ev):
        if k!='knockback.started' or '1235125' not in p: continue
        w=[e for e in ev[i:i+2500] if e[0]<=t+8]; got=None; asks=set()
        for e in w:
            if e[1]=='encounter.walk':
                d=json.loads(e[2]); asks.add(('walk',d.get('why'),d.get('used'),d.get('unused_why') or d.get('no_ask','')[:60])); 
            if e[1]=='encounter.move_ability': d=json.loads(e[2]); asks.add((d['name'],d['why'],d.get('result')))
            if e[1]=='rotation.cast' and '"gate":"meets' in e[2]: d=json.loads(e[2]); asks.add(('gate',d['spell'],d['gate']))
        i6=sum(max(0,min(b,t+7)-max(a,t)) for a,b in g); A[x['spec']].append(i6)
        for a in asks: W[x['spec']][a]+=1
for s,v in A.items():
    print(s,len(v),'knockbacks, idle s in the 7 s after: median',round(S.median(v),1),'mean',round(S.mean(v),1)); 
    for a,n in W[s].most_common(9): print('     ',n,a)
