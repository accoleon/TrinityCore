import json,sys
from ab import ours
for path in 'rm,rs,rv,rl'.split(','):
    for d,rn,k,i,st,lv,rt,mem in ours(f'/tmp/i1903sd-work/db/{path}.sqlite'):
        o=[]
        for lo,b,e in d.execute("select u.guid,c.begin_ms,c.end_ms from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.name='Spirit of Hunger' order by c.begin_ms",(rn,i)):
            o.append(f"..{lo[-2:]} {(b-st)/1000:.0f}-{((e or b)-st)/1000:.0f}")
        dd=[round((t-st)/1000) for t, in d.execute("select t from event_row where run_id=? and instance_id=? and feature='death' and type='died' and t<?",(rn,i,st+470000))]
        bo=d.execute("select min(c.begin_ms),max(c.end_ms) from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.name='The Hoardmonger'",(rn,i)).fetchone()
        print(path,k,lv,rt[-8:],'Spirits',o[:6],'boss',[round((x-st)/1000) if x else None for x in bo],'dead',dd[:12])
