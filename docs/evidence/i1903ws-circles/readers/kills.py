"""kills.py ARCHIVE ...: seconds from a boss's first fight to its death per key, and the members dead in it; with several archives the last is compared with the others (rank sum)."""
import sqlite3,sys,statistics as S,math
R={}
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True)
    for boss in ('The Hoardmonger','Sentinel of Winter'):
        T=[];D=0;w=0
        for r,i,b,e,by in c.execute("select c.run_id,c.instance_id,c.begin_ms,c.end_ms,c.end_by from creature_combat c join unit u on u.id=c.unit join keystone_run k on k.run_id=c.run_id and k.instance_id=c.instance_id where u.name=? and c.begin_ms>=k.started_ms order by c.begin_ms",(boss,)):
            if by!='killed': w+=1; continue
            T.append((e-b)/1000)
            D+=c.execute("select count(*) from event_row where run_id=? and feature='death' and type='died' and t between ? and ? and guid in (select m.guid from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and k.instance_id=?)",(r,b,e,r,i)).fetchone()[0]
        R[f,boss]=(T,D); print(f, boss,'kills',len(T),'median',round(S.median(T),1) if T else None,'range',(round(min(T)),round(max(T))) if T else None,'deaths',D,'other ends',w)
def mw(a,b):
    n,m=len(a),len(b); u=sum((x>y)+.5*(x==y) for x in a for y in b); z=(u-n*m/2)/math.sqrt(n*m*(n+m+1)/12); return math.erfc(abs(z)/math.sqrt(2))
def fisher(a,n,b,m):
    k=a+b; P=lambda x: math.comb(n,x)*math.comb(m,k-x)/math.comb(n+m,k); return sum(P(x) for x in range(max(0,k-m),min(k,n)+1) if P(x)<=P(a)*1.0000001)
last=sys.argv[-1]
for boss in ('The Hoardmonger','Sentinel of Winter'):
    a,d=R[last,boss]; b=[x for f in sys.argv[1:-1] for x in R[f,boss][0]]; e=sum(R[f,boss][1] for f in sys.argv[1:-1])
    if a and b: print(boss,'time against the older archives p =',round(mw(a,b),3),'| deaths',d,'in',len(a),'against',e,'in',len(b),'p =',round(fisher(min(d,len(a)),len(a),min(e,len(b)),len(b)),3))
