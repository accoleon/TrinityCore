import sqlite3,sys,statistics,json,subprocess
W=sys.argv[1]; c=sqlite3.connect('file:'+W+'?mode=ro',uri=True)
G=['Party-0-%012X'%i for i in (6,7,8,9,10)]
pp={}
for g in G:
    E=c.execute("select min(t) from event where feature='run' and type='enter' and json_extract(payload,'$.group')=?",(g,)).fetchone()[0]
    K=c.execute("select min(t) from event where feature='pull' and type='kill' and json_extract(payload,'$.name')='Baron Ashbury' and json_extract(payload,'$.group')=?",(g,)).fetchone()[0] or 10**15
    packs=[r[0] for r in c.execute("select json_extract(payload,'$.pack') from event where feature='pull' and type='pull' and json_extract(payload,'$.result')='pulling' and json_extract(payload,'$.group')=? and t>=? and t<? order by t",(g,E,K))]
    out=subprocess.run(['bash','/home/accoleon/wowmidnight/stacks/evidence-archive-2026-11-21/docs/evidence/i1160-baseline/per-pull.sh',W,g],capture_output=True,text=True).stdout.strip()
    v=[int(x) for x in out.split(',') if x!='']
    pp[g]=v
    print(g,'ashbury_kill' if K<10**15 else 'NO_ASHBURY_KILL','packs before',packs,'max',max(packs) if packs else None,'| per-pull n',len(v),'max',max(v))
for name,gs in (('4 parties that killed Ashbury',G[:4]),('all 5 (party 0A whole run)',G)):
    a=sorted(x for g in gs for x in pp[g]); print(name,'n',len(a),'median',statistics.median(a),'worst',a[-1])
# unreachable per party, walk_reject near positions, stair
for g in G:
    mem=[r[0] for r in c.execute("select distinct guid from event where feature='run' and type='enter' and json_extract(payload,'$.group')=? and guid is not null",(g,))]
    q=','.join(map(str,mem))
    # unreachable events carry the creature, guid = the bot? count rows whose bot guid in members
    un=c.execute(f"select count(*) from event where feature='target' and type='unreachable' and guid in ({q})").fetchone()[0]
    r1=c.execute(f"select count(*) from event where feature='steer' and type='walk_reject' and guid in ({q}) and abs(json_extract(payload,'$.at_x')+233.6)<3 and abs(json_extract(payload,'$.at_y')-2218.6)<3").fetchone()[0]
    r2=c.execute(f"select count(*) from event where feature='steer' and type='walk_reject' and guid in ({q}) and abs(json_extract(payload,'$.at_x')+176.3)<3 and abs(json_extract(payload,'$.at_y')-2179.1)<3").fetchone()[0]
    st=c.execute(f"select count(distinct guid) from event where guid in ({q}) and map=33 and abs(x+134.4)<4 and abs(y-2182.8)<4 and abs(z-113.1)<4").fetchone()[0]
    wr=c.execute(f"select count(*) from event where feature='steer' and type='walk_reject' and guid in ({q})").fetchone()[0]
    print(g,'unreachable rows',un,'walk_reject total',wr,'at(-233.6,2218.6)',r1,'at(-176.3,2179.1)',r2,'bots seen within 4yd of stair landing',st)
print('unreachable total',c.execute("select count(*) from event where feature='target' and type='unreachable'").fetchone()[0],'walk_reject total',c.execute("select count(*) from event where feature='steer' and type='walk_reject'").fetchone()[0])
print('door cut total',c.execute("select count(*) from event where feature='door' and type='cut'").fetchone()[0],'door around total',c.execute("select count(*) from event where feature='door' and type='around'").fetchone()[0],'around by spawn',c.execute("select group_concat(s||':'||n) from (select json_extract(payload,'$.door_spawn') s,count(*) n from event where feature='door' and type='around' group by 1)").fetchone()[0])
print('formation rows',c.execute("select count(*) from event where feature like '%ormation%' or type like '%ormation%' or payload like '%formation_skip%'").fetchone()[0])
print('finder dropped/gave_up rows',c.execute("select count(*) from event where feature='finder' and json_extract(payload,'$.result') in ('dropped','gave_up','missed')").fetchone()[0])
print('stranded wedge rows',c.execute("select count(*) from event where feature='wedge' and json_extract(payload,'$.classification')='stranded_member'").fetchone()[0])
