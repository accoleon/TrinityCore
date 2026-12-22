# how each party came to its first pull: seconds from the key's start to it, and the major defensives and raid cooldowns still recovering then
import json,sqlite3,sys
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=sys.argv[2]; seen=set()
CD={118038:(120,'DbtS'),108271:(90,'AShift'),115203:(120,'FortB'),22812:(35,'Bark'),61336:(180,'SurvI'),31224:(120,'Cloak'),5277:(120,'Evas'),97462:(180,'Rally'),98008:(180,'SLT'),108280:(180,'HTT')}
tot=0;n=0
for e,a,res in c.execute("select id,opened_ms,result from encounter where run_id=? and encounter_id=3207 order by opened_ms",(run,)).fetchall():
    m=dict(c.execute("select guid,name from encounter_player where encounter=?",(e,)))
    if not m or frozenset(m) in seen: continue
    seen.add(frozenset(m)); q=','.join(map(str,m))
    k=c.execute(f"select max(t) from event where run_id=? and guid in({q}) and t<? and type='keystone' and payload like '%\"result\":\"running\"%'",(run,a)).fetchone()[0]
    L={}
    for t,p in c.execute(f"select t,payload from event where run_id=? and guid in({q}) and t between ? and ? and ((feature='rotation' and type in('cast_verified','cast_unverified')) or (feature='cooldown' and type='cast') or (feature='timeline' and type='defensive'))",(run,a-180000,a-1000)):
        s=json.loads(p).get('spell')
        if s in CD and (a-t)/1e3<CD[s][0]: L[CD[s][1]]=round(CD[s][0]-(a-t)/1e3)
    pulls=c.execute(f"select count(*) from event where run_id=? and guid in({q}) and t between ? and ? and type='engaged' and feature='pull'",(run,k or 0,a-1000)).fetchone()[0]
    tot+=len(L);n+=1
    print(next(iter(m.values()))[-2:],res,'key to pull',round((a-(k or a))/1e3),'s, engaged',pulls,'| still recovering, s:',L)
print('mean recovering',round(tot/n,1))
