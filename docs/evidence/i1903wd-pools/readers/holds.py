"""holds.py ARCHIVE: per key the rows of the carried pack's opening, each pool use, The Hoardmonger's knockbacks"""
import sqlite3,sys,json
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True)
run=c.execute('select max(run_id) from keystone_run').fetchone()[0]
for kid,inst,st in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by instance_id',(run,)).fetchall():
    m=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(kid,)).fetchall()); q=','.join(map(str,m))
    out=[]
    for t,g,ty,p in c.execute(f"select t,guid,type,payload from event_row where run_id=? and guid in ({q}) and ((feature='pull' and type='carry') or (feature='gate' and type in('use_end','broken_off'))) order by t",(run,)):
        p=json.loads(p); s=round((t-st)/1000,1)
        if ty=='carry' and p.get('result') in('peace_holds','peace_over','opening_left','boss_opening','boss_ready','boss_done','gather'): out.append(f"{s} {p['result']}"+(f"(left {p['left_ms']} draw {p['draw_ms']} held {p['held_ms']})" if 'left_ms' in p else ''))
        elif ty=='use_end' and p.get('use_entry') in(245638,245698): out.append(f"{s} pool {p['spawn']} {p['result']} {p['ms']} ms {m[g][:6]}")
        elif ty=='broken_off': out.append(f"{s} broken_off {p['spawn']} {m[g][:6]}")
    print(list(m.values())[0][-2:],'; '.join(out))
