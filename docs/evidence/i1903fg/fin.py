"""Finishers of the +24 reference Feral (Rq8vjW6TXLaMwYPA#1 source 2) followed by Sudden Ambush 1244483 or Frantic Momentum 391876, by finisher."""
import sqlite3,collections
db=sqlite3.connect('/tmp/fg/ev.sqlite'); K="code='Rq8vjW6TXLaMwYPA' and fight=1"
F=db.execute(f"select t,abil from e where {K} and src=2 and type='cast' and abil in(22568,441591,1079,285381) and t<=166000 order by t").fetchall()
ap=[t for t, in db.execute(f"select t from e where {K} and tgt=2 and abil=391882 and type='removebuff'")]
for b in(1244483,391876):
    A=[t for t, in db.execute(f"select t from e where {K} and tgt=2 and abil=? and type in('applybuff','refreshbuff')",(b,))]
    C=collections.Counter()
    for i,(t,s) in enumerate(F):
        f='free' if s in(22568,441591) and any(abs(x-t)<150 for x in ap) else 'paid'
        C[s,f,'n']+=1; C[s,f,'h']+=any(-30<=a-t<=250 for a in A)
        C[s,f,'e']+=sum(-30<=a-t<=250 for a in A)
    print(b,len(A),len(F),{k[:2]:(C[k[:2]+('h',)],v,C[k[:2]+('e',)]) for k,v in C.items() if k[2]=='n'})
print(len(ap),F[:3]); print(db.execute(f"select min(t),max(t) from e where {K} and abil in(391876,1244483)").fetchall(), db.execute("select abil,type,count(*),min(t),max(t) from e where code='Rq8vjW6TXLaMwYPA' and abil in (391876,1244483,391882) group by 1,2").fetchall())
print('t finisher free targets_hit SuddenAmbush FranticMomentum')
hits=collections.defaultdict(set)
X={b:[t for t, in db.execute(f"select t from e where {K} and tgt=2 and abil=? and type in('applybuff','refreshbuff')",(b,))] for b in(1244483,391876)}
for t,s in F: print(t,s,'free' if s in(22568,441591) and any(abs(x-t)<150 for x in ap) else 'paid',*[[a-t for a in X[b] if -30<=a-t<=250] for b in X])
