import sqlite3,statistics as S
c=sqlite3.connect('l.db'); names=dict(c.execute('select id,name from ab'))
o=sqlite3.connect('file:/home/accoleon/wowmidnight-runtime/cache/telemetry-zst/951262ccf81add31/bots-events.sqlite?mode=ro',uri=True)
L={}
for a,t,h,r in c.execute("select h.ability,h.taken/1000.0,h.maxhp/1000.0,p.role from hit h join pl2 p on p.log=h.log and p.who=h.who where h.log='22980036' and h.taken>0 and h.ability>1"):
    L.setdefault((a,r=='tank'),[]).append((t,h))
O={}
km={}
print([x[1] for x in o.execute('pragma table_info(damage_taken)')]); print([x[1] for x in o.execute('pragma table_info(keystone_member)')])
tank={r[0] for r in o.execute("select distinct guid from keystone_member where role='tank'")} if any(x[1]=='guid' for x in o.execute('pragma table_info(keystone_member)')) else set()
col=[x[1] for x in o.execute('pragma table_info(damage_taken)')]
g='guid' if 'guid' in col else 'bot'
for a,t,h,w in o.execute(f"select spell,(health_removed+absorbed)/1000.0,max_hp/1000.0,{g} from damage_taken where spell>1000000 and health_removed+absorbed>0"):
    O.setdefault((a,w in tank),[]).append((t,h))
for k in sorted(set(L)&set(O)):
    l,m=L[k],O[k]
    if len(l)<4: continue
    q=lambda v,p:sorted(v)[int(p*(len(v)-1))]
    f=lambda v:'%5.0f/%5.0f/%5.0f hp %5.0f'%(q([x[0] for x in v],.1),q([x[0] for x in v],.5),q([x[0] for x in v],.9),S.median(x[1] for x in v))
    print(k[0],(names.get(k[0]) or '')[:22].ljust(22),'tank ' if k[1] else 'other','log',f(l),'| ours',f(m),'| %.2f'%(S.median(x[0] for x in m)/S.median(x[0] for x in l)))
