"""stalls.py ARCHIVE ROUND...: per round, to each party's end (its first gap of 15 s: the server's restart before the next round): gaps of 1000 ms and more in the member samples, and the deaths, those in or within 6 s after a gap apart."""
import sqlite3,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
for r in sys.argv[2:]:
    n=mx=near=dt=dp=pl=0;sec=[]
    for k,s in c.execute("select distinct k.id,k.started_ms from keystone_run k join keystone_member m on m.keystone_run=k.id where m.name like ?",(f'%{r}_',)).fetchall():
        gs=','.join(str(g) for g,in c.execute('select guid from keystone_member where keystone_run=?',(k,))); pl+=1
        h=[t for t,in c.execute(f"select distinct t from member_sample where guid in ({gs}) and t>? order by t",(s,))]
        end=next((a for a,b in zip(h,h[1:]) if b-a>15000),h[-1])
        G=[(a,b) for a,b in zip(h,h[1:]) if b-a>=1000 and b<=end]; n+=len(G); mx=max([mx]+[b-a for a,b in G]); sec+=[(a-s)//1000 for a,b in G]
        d=[t for t,in c.execute(f"select t from event_row where guid in ({gs}) and feature='death' and type='died' and t between ? and ?",(s,end))]; dt+=len(d); dp+=bool(d); near+=sum(any(a<=t<=b+6000 for a,b in G) for t in d)
    print(f"{r}: plays {pl}, gaps {n}, longest {mx} ms, at seconds {(min(sec),max(sec)) if sec else '-'} | deaths {dt} in {dp} plays, {near} in or within 6 s after a gap")
