"""ex.py: every row of run_id 3 on map 2825 but the damage and heal rows, per party, in seconds of the key's start (the base of i1903-tempo/work/j)."""
import sqlite3,json,pickle,collections as C
DB="/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite"; J="/home/accoleon/wowmidnight-runtime/evidence/i1903-tempo/work/j/"
c=sqlite3.connect(f"file:{DB}?mode=ro",uri=True); P="aa ab ac ad ba bb bc bd".split()
names={g:n for g,n in c.execute("select guid,name from bot")}; cls={6:"Blood",2:"Holy",1:"Arms",7:"Elemental",4:"Subtlety"}
sp={g:cls.get(k) for g,k in c.execute("select guid,class from bot")}
for i,p in enumerate(P):
    lo=95+5*i; d=json.load(open(J+p+".json")); D=C.defaultdict(list)
    for t,g,pl in c.execute("select t,guid,payload from event where run_id=3 and map=2825 and subsystem='Combat' and feature='damage' and type='done' and guid between ? and ? order by t limit 60000",(lo,lo+4)):
        a=json.loads(pl)
        if (a.get("target_entry") or 0)>200000: D[(sp[g],a["spell"],a["amount"],a["target_guid"])].append(t)
    off=C.Counter()
    for r in d["done"][:4000]:
        v=D.get((r[1],r[2],r[5],r[4]))
        if v and len(v)==1: off[round(v[0]/1000-r[0],1)]+=1
    o=off.most_common(1)[0][0]; ev=[]
    for t,g,s,f,ty,x,y,pl in c.execute("select t,guid,subsystem,feature,type,x,y,payload from event where run_id=3 and map=2825 and guid between ? and ? and not (subsystem='Combat' and feature='damage' and type='done') and not (subsystem='Combat' and feature='heal' and type in('done','projection')) order by t",(lo,lo+4)):
        ev.append((round(t/1000-o,3),sp[g],f+"."+ty,x,y,json.loads(pl)))
    pickle.dump(dict(off=o,ev=ev),open(f"work/{p}.pkl","wb")); print(p,o,len(ev),off.most_common(3))
