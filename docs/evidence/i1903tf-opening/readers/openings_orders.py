import sqlite3,json,sys
d=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); e=int(sys.argv[2])
for i, in d.execute('select distinct instance_id from keystone_run order by 1').fetchall():
    r=d.execute('select min(t) from damage_done where instance_id=? and amount>0 and target in (select id from unit where entry=?)',(i,e)).fetchone()[0]
    if not r: continue
    print('==',i)
    for t,f,ty,p in d.execute("select t,feature,type,payload from event_row where instance_id=? and t between ? and ? and ((feature='pull' and type in ('chain','carry','pull','leftover')) or type='burst_window') order by t",(i,r-32000,r+14000)):
        j=json.loads(p); q=j.get('result')
        if q in ('member_wait','member_to_puller','member_to_caster','party_approach','stand_clear','strike_passed','regroup','stand_area','pull_trailing') : continue
        print(round((t-r)/1000,1),ty,q,{k:(round(v,1) if isinstance(v,float) else v) for k,v in j.items() if k in ('near','far_yd','fighting','stand_ms','kind','pullable','why','held_by','entry','late','boss_yd','begin_sec','window','anchor','anchor_id','pack','number','at_tank','reason','creatures','members_yd','soon','left_ms','immune','proj_kill_s')},end='; ')
    print()
