import sqlite3,json,sys,pickle
D="/home/accoleon/wowmidnight-runtime/evidence/i1903ea/party-run-1.sqlite"
c=sqlite3.connect(f"file:{D}?mode=ro",uri=True); names=dict(c.execute("select guid,name from bot"))
P=pickle.load(open("/tmp/gi/run1.pkl","rb"))
R12=[11000594,11000603,11000600,11000601]
def rows(s,a,b,where):
    p=P[s]; m=",".join(str(g) for g in p["members"])
    for t,g,sb,f,ty,x,y,js in c.execute(f"select t,guid,subsystem,feature,type,x,y,payload from event where run_id=50 and guid in ({m}) and t between ? and ? and ({where}) order by t,id",(p["t0"]+a*1000,p["t0"]+b*1000)):
        yield (t-p["t0"])/1000,names[g][:4],sb,f,ty,x,y,js
if __name__=="__main__":
    s,a,b=sys.argv[1],float(sys.argv[2]),float(sys.argv[3])
    w=sys.argv[4] if len(sys.argv)>4 else "(subsystem='Group' and feature in ('gate','boon','pull','recovery','wipe','lead','stuck') and type not in ('stand_pack','sight','hold_spot','route_skip','open_refused','stand','melee_gate','approach','patrol_stand','route','capacity','engaged','chain')) or (feature='death' and type in ('died','revived')) or (feature='interact')"
    for r in rows(s,a,b,w): print(f"{r[0]:7.1f} {r[1]} {r[3]}.{r[4]} ({r[5] and round(r[5])},{r[6] and round(r[6])}) {r[7][:int(sys.argv[5]) if len(sys.argv)>5 else 330]}")
