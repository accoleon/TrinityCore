# ours: creature speed while moving in the gather by slowed (Special Delivery within 15 s) or not; and seconds slowed
import sys,sqlite3,statistics as S,math,collections as C
from sim import load
for db in sys.argv[1:]:
    d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); A,B=[],[]
    for k in load(db,{'log-24460440'}):
        for u,(n,b,e,v) in k[5].items():
            h=[t for t, in d.execute(f'select t from damage_done where instance_id={k[1]} and spell=196733 and target=? and t between ? and ?',(u,k[2]-45000,k[2]+20000))]
            V=d.execute(f'select t,x/100.0,y/100.0 from creature_sample where instance_id={k[1]} and unit=? and t between ? and ? order by t',(u,max(b,k[2]-30000),k[2]+8000)).fetchall()
            for a,c in zip(V,V[1:]):
                dt=(c[0]-a[0])/1000
                if .5<dt<2:
                    s=math.dist(a[1:],c[1:])/dt
                    if s>2: (A if any(0<=a[0]-t<14500 for t in h) else B).append(s)
    print(db[-14:],'slowed',len(A),[round(x,1) for x in S.quantiles(A,n=4)],'free',len(B),[round(x,1) for x in S.quantiles(B,n=4)])
