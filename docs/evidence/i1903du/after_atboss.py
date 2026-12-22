import sqlite3,sys,json
db,run=sys.argv[1],int(sys.argv[2])
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); nm=dict(c.execute("select guid,name from bot"))
first={}
for i,o in c.execute("select id,opened_ms from encounter where run_id=? and encounter_id=3207 order by opened_ms",(run,)):
    for (g,) in c.execute("select guid from encounter_player where encounter=?",(i,)):
        first.setdefault(nm[g][-2:] if db!='dm.db' else nm[g][-1:],o); break
for t,g in c.execute("select t,guid from event where run_id=? and feature='stage' and type='atboss' order by t",(run,)).fetchall():
    p=nm[g][-2:] if db!='dm.db' else nm[g][-1:]; end=first.get(p,t+600000)
    gs=[k for k,v in nm.items() if v.endswith(p)]
    q=",".join(map(str,gs)); out=[]
    ents={}
    for tt,pl in c.execute(f"select t,payload from event where run_id=? and t between ? and ? and type in('taken','area_hit','engaged') and guid in ({q})",(run,t+200,end)):
        d=json.loads(pl); e=d.get('source_entry') or d.get('entry')
        if e: 
            a=ents.setdefault((e,d.get('source') or d.get('name')),[0,tt,tt]); a[0]+=1;a[2]=tt
    print(p,"boss",round((end-t)/1000) if p in first else None, {f"{k[0]} {k[1]}":(v[0],round((v[1]-t)/1000),round((v[2]-t)/1000)) for k,v in sorted(ents.items(),key=lambda x:x[1][1])})
    for tt,ty,pl in c.execute(f"select t,feature||'.'||type,payload from event where run_id=? and t between ? and ? and guid=? and (type in ('died','use','held_gave_up','wait') or payload like '%gave_up%' or feature='boon' or (feature='gate')) order by t",(run,t,end,g)):
        d=json.loads(pl); out.append(f"{(tt-t)/1000:.0f}s {ty} {d.get('result','')} {d.get('reason','')} {d.get('why','')}")
    print("    ","; ".join(out[:14]))
