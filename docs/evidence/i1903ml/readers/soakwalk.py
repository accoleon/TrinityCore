"""soakwalk.py WORKDIR : the walks of the soak lane per boss, role and circle spell: number, yards walked, idle seconds within them, yards to the boss at start and end."""
import collections as C,json,math,statistics as S,sys
from table import O,idle
A=C.defaultdict(list);kinds=C.Counter()
for x in O:
    if x['boss'][:3] not in('The','Sen'): continue
    g=idle(x['casts'],x['alive']); cur=None; last=None; sp=None
    for t,k,p,px,py in x['ev']:
        if px is not None:
            if cur: cur['y']+=math.hypot(px-cur['l'][0],py-cur['l'][1]); cur['l']=(px,py)
            last=(px,py)
        if 'soak' in k: kinds[x['boss'][:3],k,json.loads(p).get('what') or json.loads(p).get('state')]+=1
        if k in('owner.claim','owner.release','encounter.soak','controller.order'):
            d=json.loads(p)
            if k=='controller.order' and d.get('kind')=='soak': sp=d.get('spell') or d.get('driver_spell')
            elif k=='owner.claim' and d.get('caller')=='UpdateEncounterSoak' and last: cur=dict(t=t,y=0,l=last,s=last,sp=sp)
            elif k=='owner.release' and cur:
                cur['sp']=sp or cur['sp']; i=sum(max(0,min(b,t)-max(a,cur['t'])) for a,b in g); A[x['boss'][:3],x['spec'],cur['sp']].append((t-cur['t'],cur['y'],i,x['alive'][0][1])); cur=None
print(kinds.most_common(12))
for k,v in sorted(A.items(),key=str): print(k,'n',len(v),'s',round(S.median(a[0] for a in v),1),'yd median',round(S.median(a[1] for a in v),1),'yd sum',round(sum(a[1] for a in v)),'idle sum',round(sum(a[2] for a in v)))
