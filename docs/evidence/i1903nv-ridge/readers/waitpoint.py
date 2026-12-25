# damage of dealers in the 6 s after tombs land, by whether the tank gathers a chained pull then and how far the tomb lies from that pull's wait point
# (BotDungeonMgr::OpenAllowed lets a member strike within 34 yd of it alone). usage: waitpoint.py DB RUN
import sys,sqlite3,json,collections as C,statistics as S
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); B=C.defaultdict(list); K=C.defaultdict(list)
END={'collapse_begin','collapsed','wipe','stop','draw_failed','nothing_to_gather'}
for kid,inst in d.execute("select id,instance_id from keystone_run where run_id=?",(run,)).fetchall():
    ch=[(t,json.loads(p)) for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='chain' order by t",(run,inst))]
    tb=[t for _,t in d.execute("select c.unit,min(c.t) from creature_sample c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=246591 group by 1 order by 2",(run,inst))]; g=[]
    for t in tb:
        if not g or t-g[-1]>6000: g.append(t)
    M=d.execute("select guid from keystone_member where keystone_run=? and role='dps'",(kid,)).fetchall()
    for t in g:
        w=None; on=False
        for e,p in ch:
            if e>t+3000: break
            if p['result'] in ('begin','regroup','stand_plan','stand'): on=True
            if p['result'] in END: on=False; w=None
            if 'wait_x' in p: w=(p['wait_x'],p['wait_y'])
        for (m,) in M:
            p=d.execute("select x/100.0,y/100.0,hp from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1",(run,m,t-500,t+2500,t+1000)).fetchone()
            if not p or not p[2]: continue
            dm=(d.execute("select sum(amount) from damage_done where run_id=? and guid=? and t between ? and ?",(run,m,t,t+6000)).fetchone()[0] or 0)/6e3
            k='no gather' if not on else 'gather, wait point unknown' if not w else 'gather, over 34 yd' if ((p[0]-w[0])**2+(p[1]-w[1])**2)**.5>34 else 'gather, within 34 yd'; B[k].append(dm)
for k,v in sorted(B.items()): print(f"{k:28s} n {len(v):3d} median {S.median(v):4.0f}k/s, under 100k/s {sum(x<100 for x in v)}")
