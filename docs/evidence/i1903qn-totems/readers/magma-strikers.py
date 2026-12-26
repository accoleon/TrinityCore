# each logged Magma Totem: which abilities, how many members >10% of it, the seconds; the same for our wave
import pickle,sys,collections as C,statistics as S,os
os.chdir('/tmp/qe'); sys.path.insert(0,'/tmp/qe')
def q(v):
    v=sorted(v);n=len(v); return '-' if not n else '%.3g/%.3g/%.3g n%d'%(v[int(.1*(n-1))],S.median(v),v[int(.9*(n-1))],n)
A=C.Counter();F=C.Counter();n=0;ND=C.Counter();L=[];LS=C.Counter();raw=[]
for x in ('24460440','23351536','23320902','24953478','26582959','26019547','27677950'):
    d=pickle.load(open(f'log-{x}.pkl','rb')); act=d['act'];T=d['T'];z=d['zero'];ab=d['ab'];pl=d['pl']; ids={i for i,a in act.items() if a.get('gameID')==248666}
    own=lambda s:(act.get(s) or {}).get('petOwner') or s
    nm=lambda i:(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(i))
    H=C.defaultdict(list)
    for e in T['DamageDone','Friendlies']:
        if e.get('targetID') in ids and e.get('amount',0)+e.get('absorbed',0)>0: H[e['targetID'],e.get('targetInstance',0)].append((e['timestamp'],own(e['sourceID']),nm(e['abilityGameID']),e.get('amount',0)))
    for e in T['DamageTaken','Friendlies']:
        if e.get('abilityGameID')==1246825 and e.get('maxHitPoints'): raw.append(100*(e.get('unmitigatedAmount') or 0)/e['maxHitPoints'])
    for h in H.values():
        n+=1; by=C.Counter()
        for t,s,a,m in h: by[s]+=m; A[a]+=m
        F[h[0][2]]+=1; LS[h[-1][2]]+=1; ND[sum(v>.1*sum(by.values()) for v in by.values())]+=1; L.append((h[-1][0]-h[0][0])/1000)
tot=sum(A.values())
print('totems',n,'members >10%',dict(ND),'first to last hit s',q(L),'raw % of max a strike',q(raw)); print('damage share',[(k,'%.1f%%'%(100*v/tot)) for k,v in A.most_common(25)]); print('first',F.most_common(12)); print('last',LS.most_common(12))
import sqlite3
d=sqlite3.connect('file:/tmp/qe/arch/qe.sqlite?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
H=C.defaultdict(list)
for t,g,s,u,i,a in d.execute('select t,guid,spell,target,instance_id,amount from damage_done where amount>0 and target in (select id from unit where entry=248666) order by t'): H[i,u].append((t,g,s,a))
A=C.Counter();F=C.Counter();ND=C.Counter();LS=C.Counter()
for h in H.values():
    by=C.Counter()
    for t,g,s,a in h: by[g]+=a; A[s]+=a
    F[h[0][2]]+=1; LS[h[-1][2]]+=1; ND[sum(v>.1*sum(by.values()) for v in by.values())]+=1
tot=sum(A.values()); print('OURS',len(H),dict(ND)); print([(k,'%.1f%%'%(100*v/tot)) for k,v in A.most_common(22)]); print('first',F.most_common(12)); print('last',LS.most_common(12))
