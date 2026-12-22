exec(open('arms_h.py').read().split("cs=[")[0].replace("A,B=1295,1398","A,B=1301.3,1397.6"))
import pickle
O=pickle.load(open('kd3.c.pkl','rb')); NM={281000:'Execute',12294:'MS',7384:'Overpower',1269383:'HS',1464:'Slam',845:'Cleave',167105:'CS',446035:'Bladestorm',107574:'Avatar',23920:'Reflect',1295132:'potion',52437:'SD'}
T=C.defaultdict(lambda:[0,0]); U=C.defaultdict(lambda:[0,0]); S=0; W=C.Counter()
for t,e in ((r.fs(e['timestamp']),e) for e in r.events('DamageDone','Friendlies',A,B)):
    if e.get('sourceID')==4 and e['type']=='damage': T[e['abilityGameID']][0]+=e['amount']+e.get('absorbed',0); T[e['abilityGameID']][1]+=1
for p,v in O.items():
    if p=='rd': continue
    L=v['b']-v['a']; S+=L; pr=C.defaultdict(list); d10=C.Counter()
    for t,m,f,ty,d,x,y in v['rows']:
        if m!='Tret': continue
        if ty=='cast_verified' and int(d['spell']) in NM: pr[NM[int(d['spell'])]].append(round(t-(d.get('read_ms') or 0)/1000))
        if f=='damage' and ty=='done' and d.get('amount') and d.get('target_entry') and 0<=t<=L: k=d.get('spell') or 1; U[k][0]+=d['amount']; U[k][1]+=1; d10[int(t//10)]+=d['amount']/1e7
    print(p,round(L),{k:len([1 for x in q if 0<=x<=L]) for k,q in pr.items() if k!='SD'},'Avatar',pr['Avatar'],'CS',pr['CS'],'Blade',pr['Bladestorm'],'d10',[round(d10[i],2) for i in range(11)])
cs=[(r.fs(e['timestamp'])-A,e['abilityGameID']) for e in r.events('Casts','Friendlies',A-20,B) if e.get('sourceID')==4 and e['type']=='cast']
print('ref Avatar',[round(t) for t,s in cs if s==107574],'CS',[round(t) for t,s in cs if s==167105],'Blade',[round(t) for t,s in cs if s==446035])
RL=B-A; rt=C.Counter()
for t,e in ((r.fs(e['timestamp']),e) for e in r.events('DamageDone','Friendlies',A,B)):
    if e.get('sourceID')==4 and e['type']=='damage': rt[int((t-A)//10)]+=(e['amount']+e.get('absorbed',0))/1e7
print('ref d10',[round(rt[i],2) for i in range(10)])
for k in sorted(set(T)|set(U),key=lambda k:-(T[k][0]/RL-U[k][0]/S))[:9]+[7384,1310209]: print(k,f"ref {T[k][0]/RL/1e3:.1f} ours {U[k][0]/S/1e3:.1f} hits/min {60*T[k][1]/RL:.1f} {60*U[k][1]/S:.1f} size {T[k][0]/max(1,T[k][1])/1e3:.0f} {U[k][0]/max(1,U[k][1])/1e3:.0f}")
