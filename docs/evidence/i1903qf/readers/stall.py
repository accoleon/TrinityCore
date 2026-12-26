"""stall.py DB: gaps of 250 ms and more in which no key writes any row while the keys run (a stalled world), by second of the wave"""
import sqlite3,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); R=c.execute('select max(run_id) from keystone_run').fetchone()[0]
a=c.execute('select min(started_ms) from keystone_run where run_id=?',(R,)).fetchone()[0]
p=None; G=[]
for (t,) in c.execute('select distinct t from event_row where run_id=? and t>=? order by t',(R,a)):
    if p and t-p>=250: G.append((t-p,round((p-a)/1e3)))
    p=t
end=p
print(sys.argv[1],'gaps',len(G),'over 1 s',sum(g>=1000 for g,_ in G),'in the first 330 s',sum(s<330 for _,s in G),'longest',sorted(G)[-5:],'wave',round((end-a)/1e3))
