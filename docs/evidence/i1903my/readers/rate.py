import pickle,sqlite3,json,collections as C,bisect
q=sqlite3.connect('file:db.sqlite?mode=ro',uri=True)
G=C.Counter();A=C.Counter();gt=at=0;since=[];mv=C.Counter();ends=C.Counter()
print(q.execute("select name,guid from bot where name like 'Tethou%'").fetchall()[:3])
for s in('aa','ac','ab','bb'):
    P=pickle.load(open(f'p/{s}.pkl','rb')); g=[k for k,v in P['mem'].items() if v=='Subtlety'][0]
    E=[e for e in P['ev'] if e[1]==g]
    cs=[(e[0]-e[4].get('read_ms',0)/1000,e[4]['spell'],e[4]['power_before']) for e in E if e[2:4]==('rotation','cast_verified')]
    w=[e[0] for e in E if e[2:4]==('damage','white')]
    for en in P['enc']:
        if not en[2] or not any(q_ in en[0] for q_ in('Hoard','Sentinel','Nalor')): continue
        gp=[]
        for (a,x,_),(b,y,p) in zip(cs,cs[1:]):
            if en[1]<=a<=en[2] and 3.5<b-a<25 and p>=80 and sum(a+1<t<b for t in w)/(b-a-1)>1: gp.append((a+1,b-.05)); ends[y]+=1
        gt+=sum(b-a for a,b in gp); at+=en[2]-en[1]-sum(b-a for a,b in gp)
        for e in E:
            if en[1]<=e[0]<=en[2]:
                d=e[4]; k=(e[2],e[3],str(d.get('what') or d.get('kind') or d.get('state') or d.get('why') or '')[:24])
                (G if any(a<e[0]<b for a,b in gp) else A)[k]+=1
        for t,x,p in cs:
            if x==53 and en[1]<=t<=en[2]:
                L=[u for u,z,_ in cs if z==185313 and u<t]; since.append(round(t-L[-1]) if L else 999)
print('gap s',round(gt),'other s',round(at),'ends',ends.most_common(12))
print('Backstab: s since Dance',sorted(C.Counter(min(x,40) for x in since).items()))
r=[]
for k in set(G)|set(A):
    x,y=G[k]/gt*100,A[k]/at*100
    if G[k]+A[k]>=25: r.append((x/(y+.05),round(x,1),round(y,1),k))
r.sort(key=lambda z:-z[0])
print('more in gaps');[print(' ',round(z[0],2),*z[1:]) for z in r[:22]]
print('fewer');[print(' ',round(z[0],2),*z[1:]) for z in r[-28:]]
