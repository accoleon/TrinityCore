"""Rows and bytes per key of an archive: each table's bytes shared out by its rows, the rows of a key by its members and span."""
import sqlite3,sys,json
con=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
size=dict(con.execute("select m.tbl_name,sum(s.pgsize) from dbstat s join sqlite_master m on m.name=s.name group by 1"))
print('file',sum(size.values()))
typed='event_row' in size
if typed: keys=[(i,a,b or 1<<60,l,r) for i,a,b,l,r in con.execute("select instance_id,started_ms,ended_ms,level,result from keystone_run")]
else:
    seen={}
    for t,p in con.execute("select t,payload from event where subsystem='Group' and feature='run' and type='keystone' order by t"):
        d=json.loads(p)
        if d.get('result')=='running': seen.setdefault(d['instance_id'],(d['instance_id'],t-(d.get('elapsed_ms') or 0),1<<60,d['level'],''))
    keys=[]
    for k in seen.values():
        e=con.execute("select min(t) from event where subsystem='Group' and feature='run' and type in ('keystone_complete','end') and json_extract(payload,'$.instance_id')=?",(k[0],)).fetchone()[0]
        keys.append((k[0],k[1],e or k[1]+2000000,k[3],''))
T=['event_row','damage_done','heal_done','damage_taken','damage_white','damage_pet_white','heal_projection','member_sample','creature_sample'] if typed else ['event']
total={t:con.execute(f'select count(*) from {t}').fetchone()[0] for t in T}
for t in T: print(f'{t:18}{total[t]:9} rows {size[t]/1e6:8.1f} MB {size[t]/max(1,total[t]):6.0f} B/row with its indexes')
for i,a,b,l,r in keys:
    if b>1<<59: b=a+2000000
    g=[x for x, in con.execute("select distinct guid from event_row where feature='run' and type='enter' and subsystem='Group' and json_extract(payload,'$.instance_id')=? and guid is not null".replace('event_row',T[0]),(i,))]
    gl=','.join(map(str,g)); n={}
    for t in T:
        w=f'guid in ({gl})' if t!='creature_sample' else f'instance_id={i}'
        n[t]=con.execute(f'select count(*) from {t} where {w} and t between {a} and {b}').fetchone()[0]
    s=sum(n[t]*size[t]/max(1,total[t]) for t in T)
    print(f'+{l} inst {i} {(b-a)/1000:.0f} s {r}: {sum(n.values())} rows {s/1e6:.1f} MB = {1000*s/(b-a)/1000:.1f} KB/s; '+(' '.join(f'{t}={v}' for t,v in n.items()) if typed else ''))
