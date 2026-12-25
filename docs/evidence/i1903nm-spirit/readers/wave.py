# per key of the newest run: window over the own log, each Spirit of Hunger 245855 that fought the party in it (spawn, second), deaths with the
# killing spell, members hit by the boss's slams, healer casts a walk beside the cone cancelled, offerings. usage: wave.py DB
import sqlite3,sys,json,statistics as S,collections as C
from res import run,LOG
f=sys.argv[1]; d=sqlite3.connect(f"file:{f}?mode=ro",uri=True); r=d.execute("select max(run_id) from keystone_run").fetchone()[0]
by=C.defaultdict(list); clean=0; n=0
for x in run(f):
    i=x['inst']; st,k=d.execute("select started_ms,id from keystone_run where run_id=? and instance_id=?",(r,i)).fetchone()
    if x['first'] is None: print(x['route'],i,'clock',x['clock'],'no gather yet'); continue
    a=st+x['first']*1000-1000; now=d.execute("select max(t) from event_row where run_id=?",(r,)).fetchone()[0]; b=st+x['end']*1000+500 if x['end'] else now
    sp=[(json.loads(p)['spawn_id'],round((t-st)/1000)) for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='engaged' and payload like '%\"entry\":245855%' and t<=? order by t",(r,i,b))]
    fights=d.execute("select u.guid,(c.begin_ms-?)/1000,(c.end_ms-?)/1000 from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=245855 and begin_ms<=? and coalesce(end_ms,9e15)>=? and coalesce(end_ms,9e15)-begin_ms>1500",(st,st,r,i,b,a)).fetchall()
    de=[(n2,round((t-st)/1000),s,e) for n2,t,s,e in d.execute("select b.name,t.t,t.spell,u.entry from damage_taken t join bot b on b.guid=t.guid left join unit u on u.id=t.source where run_id=? and instance_id=? and killed=1 and t between ? and ? order by t",(r,i,a,b))]
    sl=d.execute("select count(*) from damage_taken t join unit u on u.id=t.source where run_id=? and instance_id=? and spell in(1235129,1234021) and t between ? and ? and t.guid not in(select guid from keystone_member where keystone_run=? and role='tank')",(r,i,a,b,k)).fetchone()[0]
    ca=d.execute("select count(*) from event_row where run_id=? and instance_id=? and feature='encounter' and type='move_interrupt' and t between ? and ? and guid in(select guid from keystone_member where keystone_run=? and role='healer')",(r,i,a,b,k)).fetchone()[0]
    cut=d.execute("select count(*) from event_row where run_id=? and instance_id=? and feature='pull' and type='carry' and payload like '%stand_cut%'",(r,i)).fetchone()[0]
    seen=set(); de=[z for z in de if not (z[0] in seen or seen.add(z[0]))]
    kill=x['end'] and d.execute("select count(*) from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=241812 and end_hp=0",(r,i)).fetchone()[0]
    w=x['window']; L=LOG[x['route']][0]
    print(x['route'],i,'clock',x['clock'],'first',x['first'],'pull',x['pull'],'end',x['end'],'window',w,(f"({w/L:.2f})" if kill else 'NO KILL') if w else '','others',x['others'],'| Spirit',fights or '-',sp,'| deaths',de,'| slam hits',sl,'| heals cancelled',ca,'| stand_cut',cut)
    if w and kill: by[x['route']].append((w/L,len(de),len(fights))); n+=1; clean+=not de
print()
for k,v in by.items(): print(k,'keys',len(v),'window over log median %.2f worst %.2f'%(S.median(a[0] for a in v),max(a[0] for a in v)),'deaths',sum(a[1] for a in v),'keys with a Spirit',sum(a[2]>0 for a in v))
print('keys done',n,'without a death',clean)
