"""acct.py DB [M]: every creature that lost more than M million health beside what the damage rows of the players give it, and from when to when."""
import sqlite3,sys
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); thr=float(sys.argv[2]) if len(sys.argv)>2 else 1.5
dm={}
for i,u,t,a in d.execute('select instance_id,target,t,amount from damage_done'): dm.setdefault((i,u),[]).append((t,a or 0))
hp={}
for i,u,t,h in d.execute('select instance_id,unit,t,hp from creature_sample order by t'): hp.setdefault((i,u),[]).append((t,h))
n=dict((a,(b,c)) for a,b,c in d.execute('select id,name,entry from unit'))
for k,l in sorted(hp.items()):
    loss=sum(max(0,a[1]-b[1]) for a,b in zip(l,l[1:])); rows=sum(a for t,a in dm.get(k,[]) if l[0][0]<=t<=l[-1][0])
    if loss-rows>thr*1e6:
        ex=[(b[0],max(0,a[1]-b[1])-sum(x for t,x in dm.get(k,[]) if a[0]<t<=b[0])) for a,b in zip(l,l[1:])]
        c=0;f=z=0
        for t,x in ex:
            c+=x
            if c>.1*(loss-rows) and not f:f=t
            if c>.9*(loss-rows) and not z:z=t
        print(k[0],n[k[1]],k[1],f'loss {loss/1e6:.1f} rows {rows/1e6:.1f} extra from {f} to {z}, {(l[-1][0]-l[0][0])/1000:.0f} s')
