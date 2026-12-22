"""second.py DB RUN LETTER: per party, the gathers (begin, stand, creatures), the second after the first begin at which each gather's drawn pack is dead or the party is down, the deaths, the party's damage 0..+20 and 0..+60 of the first stand."""
import sqlite3,json,sys,math,collections as C,statistics as st
db,run,L=sys.argv[1],int(sys.argv[2]),sys.argv[3]
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); N=dict(c.execute("select guid,name from bot"))
A=C.defaultdict(list)
for s in "abcdef":
    sf=L+s; mem=[g for g,n in N.items() if n.endswith(sf)]; q=",".join(map(str,mem)); v=[g for g in mem if N[g].startswith("Viadok")]
    if not v: continue
    v=v[0]
    ch=[(t,json.loads(p)) for t,p in c.execute("select t,payload from event where run_id=? and guid=? and feature='pull' and type='chain' order by t",(run,v))]
    B=next(t for t,d in ch if d["result"]=="begin"); end=c.execute(f"select max(t) from event where run_id=? and guid in({q})",(run,)).fetchone()[0]
    st_=[t for t,d in ch if d["result"]=="stand"]; bg=[(t,d.get("living")) for t,d in ch if d["result"]=="begin"]
    dd=C.OrderedDict()
    for t,g in c.execute(f"select t,guid from event where run_id=? and guid in({q}) and feature='death' and type='died' order by t",(run,)):
        if not any(g==k[1] and t-k[0]<3000 for k in dd): dd[(t,g)]=1
    dead=[(round((t-st_[0])/1000),N[g][:7]) for t,g in dd]
    dmg=[(t,json.loads(p)) for t,p in c.execute(f"select t,payload from event where run_id=? and guid in({q}) and feature='damage' and type='done' and t between ? and ?",(run,st_[0]-30000,st_[0]+60000))]
    f=lambda a,b:sum(d["amount"] for t,d in dmg if a<=(t-st_[0])/1000<b)/1e6
    A["20"].append(f(0,20));A["60"].append(f(0,60))
    print(sf,"window +%.0f s from the stand"%((end-st_[0])/1000),"gathers",[(round((t-B)/1000),n) for t,n in bg],"stands",[round((t-B)/1000) for t in st_],"deaths",dead,"dmg to +20 %.0fM to +60 %.0fM"%(A["20"][-1],A["60"][-1]))
print("median to +20 %.0fM, to +60 %.0fM"%(st.median(A["20"]),st.median(A["60"])))
