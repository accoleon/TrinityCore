import sqlite3,sys,collections as C
d=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
H=C.defaultdict(list)
for t,g,s,u,i,a in d.execute('select t,guid,spell,target,instance_id,amount from damage_done where amount>0 and target in (select id from unit where entry=248666) order by t'): H[i,u].append((t,g,s,a))
A=C.Counter();F=C.Counter();ND=C.Counter();LS=C.Counter()
for h in H.values():
    by=C.Counter()
    for t,g,s,a in h: by[g]+=a; A[s]+=a
    F[h[0][2]]+=1; LS[h[-1][2]]+=1; ND[sum(v>.1*sum(by.values()) for v in by.values())]+=1
tot=sum(A.values()); print('Magma Totems struck',len(H),'members over 10%',dict(ND)); print('share',[(k,'%.1f%%'%(100*v/tot)) for k,v in A.most_common(16)]); print('first',F.most_common(12)); print('last',LS.most_common(12))
print('strikes of 459497, 1286970, 433808 on Magma or Volatile Totems',d.execute('select spell,count(*) from damage_done where spell in (459497,1286970,433808,188443) and target in (select id from unit where entry in (248666,272074)) group by 1').fetchall())
