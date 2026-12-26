#!/usr/bin/env python3
"""changes.py FILE.sqlite...: did each changed rule show: who damages the Volatile Totems by role, the casts members make while their victim is one, orders
refused, and Aura Mastery, Feint and Astral Shift in the fights with Loa Speaker Nanea."""
import sqlite3,sys,collections as C
for f in sys.argv[1:]:
    d=sqlite3.connect(f'file:{f}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace'); print('==',f.split('/')[-2],f.split('/')[-1])
    for grp in ("='log-24953478'","='blood'"," not in ('log-24953478','blood')"):
        I=[i for i,s in d.execute(f"select instance_id,started_ms from keystone_run where route{grp}")]
        if not I: continue
        ii=','.join(map(str,I)); R=C.Counter()
        for r,a in d.execute(f"select m.role,sum(q.amount) from damage_done q join unit u on u.id=q.target join keystone_run k on k.instance_id=q.instance_id join keystone_member m on m.keystone_run=k.id and m.guid=q.guid where u.entry=272074 and q.instance_id in ({ii}) group by 1"): R[r]+=a or 0
        t=sum(R.values()) or 1; print(' route',grp,{k:f'{100*v/t:.0f}%' for k,v in R.items()})
        print('   orders on a totem refused:',C.Counter(x for x, in d.execute(f"select json_extract(payload,'$.reason') from event_row where feature='controller' and type='order' and instance_id in ({ii}) and payload like '%272074%' and json_extract(payload,'$.state')='refused'")))
        n=C.Counter(); W=[(i,b,e) for i,b,e in d.execute(f"select c.instance_id,begin_ms,end_ms from creature_combat c join unit u on u.id=c.unit where entry=244889 and end_ms is not null and c.instance_id in ({ii})")]
        for i,b,e in W:
            for sp,c in d.execute("select json_extract(payload,'$.spell'),count(*) from event_row where feature='rotation' and type='cast' and instance_id=? and t between ? and ? and json_extract(payload,'$.spell') in (8004,187874,845,202168,185311,31821,1966,108271,31224) group by 1",(i,b,e)): n[sp]+=c
        nm={8004:'Healing Surge',187874:'Crash Lightning',845:'Cleave',202168:'Impending Victory',185311:'Crimson Vial',31821:'Aura Mastery',1966:'Feint',108271:'Astral Shift',31224:'Cloak of Shadows'}
        print('   casts in',len(W),'fights:',{nm[k]:v for k,v in n.items()})
