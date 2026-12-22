import sqlite3,sys,json
db=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2])
names={g:n for g,n in db.execute("select guid,name from bot")}
n=0;insoak=0
hits=db.execute("select distinct guid,t from event where run_id=? and type like '%taken%' and payload like '%1235635%'",(run,)).fetchall()
if not hits: print(db.execute("select type,feature,count(*) from event where run_id=? and payload like '%1235635%' group by 1,2",(run,)).fetchall())
for g,t in hits:
    ev=db.execute("select t,type,payload,x,y from event where run_id=? and guid=? and t between ? and ? order by t,id",(run,g,t-9000,t+400)).fetchall()
    x,y=[(e[3],e[4]) for e in ev if e[0]<=t][-1]
    soak=[(round((e[0]-t)/1000,2),json.loads(e[2])) for e in ev if e[1]=='order' and '"kind":"soak"' in e[2]]
    warn=[(round((e[0]-t)/1000,2),json.loads(e[2]).get('hazard_yd')) for e in ev if e[1]=='hazard' and '1235635' in e[2]]
    dead=any(e[1]=='died' for e in ev)
    n+=1; insoak+=bool(soak)
    print(names[g],round(x,1),round(y,1),'DEAD' if dead else '','soak',[(a,s['spell'],s['state'],s['land_in_ms'],s.get('distance') and round(s['distance'],1)) for a,s in soak][-4:],'warn',warn[:1],warn[-1:])
print('hits',n,'soak order in the last 9 s',insoak)
