# stalls.py DB RUN [MIN_MS]: gaps in the whole server's event stream (no bot wrote anything), and the marks of Nalorakk that ran inside one
import sys,sqlite3
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); mn=int(sys.argv[3]) if len(sys.argv)>3 else 1000
T=[t for t, in c.execute("select distinct t from event where run_id=? order by t",(run,))]
E=c.execute("select id,opened_ms,ended_ms from encounter where run_id=? and name='Nalorakk'",(run,)).fetchall()
G=[(a,b) for a,b in zip(T,T[1:]) if b-a>=mn and any(o<=a<=e for _,o,e in E)]
print("run",run,"gaps of",mn,"ms or more during a pull:",len(G),"longest",sorted((b-a for a,b in G),reverse=True)[:8])
D=c.execute("select d.t_ms,d.spell from encounter_death d join encounter e on e.id=d.encounter where e.run_id=? and e.name='Nalorakk'",(run,)).fetchall()
print("deaths",len(D),"within 1 s after such a gap",sum(any(b-100<=t<=b+1000 for a,b in G) for t,_ in D))
