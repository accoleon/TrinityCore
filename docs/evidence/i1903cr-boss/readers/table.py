import sqlite3,json,sys,math
def table(db,R=None,cut=None):
    c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); R=R or c.execute("select max(run_id) from keystone_run").fetchone()[0]
    print('key pull  offer->blow wakes->blow(ref 1239490 end +)  carried n hp%  killed_beside_M  tank_low40 deaths60 wipe60')
    ent=dict(c.execute("select id,entry from unit"))
    for n,(kid,inst,st) in enumerate(c.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(R,)).fetchall(),1):
        mem={r[0]:r[1] for r in c.execute("select guid,role from keystone_member where keystone_run=?",(kid,))}
        tank=[g for g,r in mem.items() if r=='tank'][0]
        bs=c.execute("select begin_ms from creature_combat cc join unit u on u.id=cc.unit where run_id=? and instance_id=? and u.entry=241812 order by begin_ms",(R,inst)).fetchall()
        if not bs: print(n,'no boss fight'); continue
        b=bs[0][0]
        # first damage on the boss
        fd=c.execute("select min(t) from damage_done d where run_id=? and instance_id=? and target in (select id from unit where entry=241812) and amount+absorbed>0",(R,inst)).fetchone()[0]
        g=[(t,json.loads(p)) for t,p in c.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='gate' and type in('use','done') and t<? order by t",(R,inst,b+5000))]
        off=[t for t,p in g if p.get('result')=='used' and p.get('use_entry')==245821 and t<b]
        dn=[t for t,p in g if 'world_state' in p and p['world_state']==921911]
        comp=c.execute("select cc.unit,max_hp,end_ms,begin_ms from creature_combat cc join unit u on u.id=cc.unit where run_id=? and instance_id=? and boss=0 and begin_ms<=? and (end_ms is null or end_ms>?) and u.entry<>241812",(R,inst,b+1000,b)).fetchall()
        hp=mx=kill=0
        for u,m,e,bg in comp:
            s=c.execute("select hp,max_hp from creature_sample where run_id=? and instance_id=? and unit=? and t<=? order by t desc limit 1",(R,inst,u,b)).fetchone() or (m,m)
            hp+=s[0]; mx+=s[1] or m
            kill+=c.execute("select coalesce(sum(amount+absorbed),0) from damage_done where run_id=? and instance_id=? and target=? and t>=?",(R,inst,u,b)).fetchone()[0]
        low=c.execute("select min(100.0*hp/max_hp) from member_sample where run_id=? and guid=? and t between ? and ? and max_hp>0",(R,tank,b,b+40000)).fetchone()[0]
        d=[round((r[0]-b)/1000) for r in c.execute(f"select t from damage_taken where run_id=? and instance_id=? and killed=1 and guid in ({','.join(map(str,mem))}) and t between ? and ?",(R,inst,b,b+60000))]
        print(n,inst,round((b-st)/1000,1),'offer',round((b-off[-1])/1000,1) if off else None,len(off),'awake',round((b-dn[-1])/1000,1) if dn else None,'fd %.1f'%((fd-b)/1000),'n',len(comp),'hp',round(100*hp/mx) if mx else None,'kill %.0f'%(kill/1e6),'low %.0f'%(low or -1),d,'WIPE' if len(d)>=5 else '')
if __name__=='__main__': table(sys.argv[1],int(sys.argv[2]) if len(sys.argv)>2 else None)
