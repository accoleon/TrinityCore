import pickle,sys
from collections import Counter,defaultdict
D='/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p'
c=Counter();ex=[]
for k in ('aa','ab','ac','ad','ba','bb','bc','bd'):
    P=pickle.load(open(f'{D}/{k}.pkl','rb'));o=defaultdict(list)
    for e in P['ev']:
        p=e[4]
        if e[2]=='controller' and e[3]=='order' and p.get('kind') in('defensive','group_cooldown','external'): o[p['order_id'],p['kind']].append((e[0],p))
    for (i,kd),r in o.items():
        l=r[-1][1];c[kd,l['spell_name'],l['state'],l.get('reason')]+=1
        if l['state']=='refused' and l.get('reason')=='cooldown': ex.append((k,round(r[-1][0],1),l['spell_name'],r[0][1].get('fire_in_ms'),l.get('fire_in_ms'),round(r[-1][0]-r[0][0],2),l.get('driver_spell')))
for a,n in sorted(c.items(),key=lambda x:-x[1]):
    if a[2] in('refused','missed'): print(n,a)
for x in ex[:25]: print(x)
