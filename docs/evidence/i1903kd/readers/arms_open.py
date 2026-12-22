exec(open('arms_h.py').read().split("cs=[")[0].replace("A,B=1295,1398","A,B=1301.3,1397.6"))
import pickle
W=20; F=[(f,p) for f,ps in(('kd3',('rb','rc','ra')),('kd4',('sa','sc')),('kd5',('ta','td'))) for p in ps]
T=C.defaultdict(lambda:[0,0]); TT=C.Counter()
for t,e in ((r.fs(e['timestamp']),e) for e in r.events('DamageDone','Friendlies',A,A+W)):
    if e.get('sourceID')==4 and e['type']=='damage': T[e['abilityGameID']][0]+=e['amount']+e.get('absorbed',0); T[e['abilityGameID']][1]+=1; TT[e['targetID']]+=e['amount']/1e6
cs=[(round(r.fs(e['timestamp'])-A,1),e['abilityGameID']) for e in r.events('Casts','Friendlies',A-6,A+W) if e.get('sourceID')==4 and e['type']=='cast']
print('ref casts',cs); print('ref targets',dict(TT))
U=C.defaultdict(lambda:[0,0])
for f,p in F:
    v=pickle.load(open(f+'.c.pkl','rb'))[p]; tot=0; q=[]
    for t,m,ft,ty,d,x,y in v['rows']:
        if m!='Tret': continue
        if ty=='cast_verified' and -6<=t<=W: q.append((round(t-(d.get('read_ms') or 0)/1000,1),int(d['spell'])))
        if ft=='damage' and ty=='done' and d.get('amount') and 0<=t<=W: k=d.get('spell') or 1; U[k][0]+=d['amount']; U[k][1]+=1; tot+=d['amount']
    print(p,round(tot/1e6,2),'M',q[:22])
print('ref',round(sum(x[0] for x in T.values())/1e6,2),'M')
for k in sorted(set(T)|set(U),key=lambda k:-(T[k][0]-U[k][0]/len(F)))[:14]: print(k,f"ref {T[k][0]/1e6:.2f} M {T[k][1]} hits; ours {U[k][0]/len(F)/1e6:.2f} M {U[k][1]/len(F):.1f} hits")
