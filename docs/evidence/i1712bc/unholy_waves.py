import sqlite3,collections,sys
srcs=[('b','/home/accoleon/wowmidnight/stacks/evidence-archive-2026-12-15/docs/evidence/i1712bc/before-bots-events.sqlite',(1,2,3)),
      ('a1','/home/accoleon/wowmidnight/stacks/evidence-archive-2026-12-15/docs/evidence/i1712bc/after1-bots-events.sqlite',(4,5,6)),
      ('a2','/home/accoleon/wowmidnight/stacks/evidence-archive-2026-12-15/docs/evidence/i1712bc/after2-bots-events.sqlite',(7,8,9)),
      ('a3','/home/accoleon/wowmidnight/stacks/active/i1712bc/logs/worldserver/bots-events.sqlite',(10,11,12))]
G={}
for tag,db,encs in srcs:
    c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
    for e in encs:
        d=c.execute('select (ended_ms-opened_ms)/1000.0 from encounter where id=?',(e,)).fetchone()[0]
        g=collections.Counter(); h=collections.Counter()
        for se,sp,am,hi in c.execute("select s.source_entry,s.spell,s.amount,s.hits from encounter_spell s join encounter_player p on p.encounter=s.encounter and p.guid=s.guid where s.encounter=? and p.spec=252 and s.kind='damage'",(e,)):
            g[(se,sp)]+=am/d/1000; h[(se,sp)]+=hi
        G[(tag,e)]=(g,h,d)
for k,(g,h,d) in G.items(): print(k, f"{d:.1f}s", f"{sum(g.values()):.1f} k/s")
keys=sorted(set().union(*[set(v[0]) for v in G.values()]), key=lambda k:-sum(v[0][k] for v in G.values()))
for k in keys[:45]:
    row=[]
    for tag in ('b','a1','a2','a3'):
        vs=[v[0][k] for (t,e),v in G.items() if t==tag]; hs=[v[1][k] for (t,e),v in G.items() if t==tag]
        row.append(f"{sum(vs)/3:5.1f} ({sum(hs)/3:5.0f})")
    print(f"{k[0]:>6}:{k[1]:<8} "+'  '.join(row))
