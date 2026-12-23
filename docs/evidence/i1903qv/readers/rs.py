import pickle,collections
D='/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p'
c=collections.Counter()
for k in('aa','ab','ac','ad','ba','bb','bc','bd'):
    P=pickle.load(open(f'{D}/{k}.pkl','rb'));o={};res=[(e[0],e[1],e[4]['spell'],e[4]['why']) for e in P['ev'] if e[2]=='cooldown' and e[3]=='reserve']
    for e in P['ev']:
        p=e[4]
        if e[2]=='controller' and e[3]=='order' and p.get('kind')=='group_cooldown': o.setdefault(p['order_id'],[]).append((e[0],p,e[1]))
    for i,r in o.items():
        l=r[-1];s=[x for x in r if x[1]['state']=='accepted']
        if not s: continue
        h=[x for x in res if x[1]==l[2] and x[2]==l[1]['spell'] and s[0][0]-10<=x[0]<=l[0]+.1]
        c[l[1]['spell_name'],l[1]['state'],l[1].get('reason'),'reserve' if h else '-', h[-1][3] if h else '']+=1
for a,b in sorted(c.items()): print(b,a)
