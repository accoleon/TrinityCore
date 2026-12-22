import sqlite3,json
c=sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/i1903jv/logs/worldserver/bots-events.sqlite?mode=ro',uri=True)
for i,run,a,b in c.execute("select id,run_id,opened_ms,ended_ms from encounter where name='The Hoardmonger' and id>=33 order by opened_ms").fetchall():
    nm={g:x for g,x in c.execute('select guid,name from encounter_player where encounter=?',(i,))}; s=next(iter(nm.values()))[-2:]
    if s not in('dc','de','dh','di','df'): continue
    K=next(g for g,n in nm.items() if n.startswith('Kuko')); print('==',s)
    for t,f,ty,p in c.execute("select t,feature,type,payload from event indexed by event_guid_t where run_id=? and guid=? and t between ? and ? and payload like '%108271%' order by t",(run,K,a-2000,b)):
        print(f'{(t-a)/1000:6.1f}',f,ty,p[:230])
