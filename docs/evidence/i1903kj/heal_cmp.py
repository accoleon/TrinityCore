import sqlite3,json,sys,collections,statistics as st
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); L=sys.argv[2]; seen=set()
T=collections.defaultdict(lambda:[0,0,0,0]); tk=[];pl=0
KEY=None
for i,run,a,b in c.execute("select id,run_id,opened_ms,ended_ms from encounter where name='The Hoardmonger' and ended_ms is not null order by opened_ms").fetchall():
    nm={g:n for g,n in c.execute("select guid,name from encounter_player where encounter=?",(i,))}; s=next(iter(nm.values()))[-2:]
    if s[0]!=L or s in seen or s[1]>'l': continue
    seen.add(s); K=next(g for g,n in nm.items() if n.startswith('Kuko')); b=min(b,a+234000); pl+=(b-a)/60000
    for p, in c.execute("select payload from event indexed by event_guid_t where run_id=? and guid=? and t between ? and ? and feature='heal' and type='done'",(run,K,a,b)):
        d=json.loads(p); r=T[d['spell']]; e=d.get('effective',d.get('gain',0)); o=d.get('overheal',0); r[0]+=1; r[1]+=e; r[2]+=o; r[3]+=bool(d.get('crit'))
print('ours minutes',pl)
tot=0
for k,r in sorted(T.items(),key=lambda x:-x[1][1]):
    tot+=r[1]; print(k,'n/min %.1f eff/min %.0fk hit %.0fk over %.0f%% crit %.0f%%'%(r[0]/pl,r[1]/pl/1e3,(r[1]+r[2])/r[0]/1e3,100*r[2]/max(1,r[1]+r[2]),100*r[3]/r[0]))
print('eff per min %.0fk'%(tot/pl/1e3))
