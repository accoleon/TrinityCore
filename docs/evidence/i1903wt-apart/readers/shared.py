"""shared.py SET...: every shared choice that sends the tank to a shelter it reaches after the hazard begins: the walk, the members' nearest shelter by place, a running strike, deaths within 15 s."""
import sqlite3,sys,json,math
for db in sys.argv[1:]:
    c=sqlite3.connect(f'file:{db}/{db}.sqlite?mode=ro',uri=True);n=late=0
    for kid,ins,s,run in c.execute('select id,instance_id,started_ms,run_id from keystone_run').fetchall():
        M={g:(nm,sp,ro) for g,nm,sp,ro in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(kid,))}
        if not M: continue
        tk=next(g for g in M if M[g][2]=='tank');h=next(g for g in M if M[g][2]=='healer');lab=M[tk][0][-2:]
        seen=set();SP={}
        R=c.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and t>=? and feature='shelter' and type='target' order by t",(run,ins,s)).fetchall()
        for t,g,p in R:
            d=json.loads(p)
            if d.get('index',-1)>=0: SP[d['index']]=(d['spot_x'],d['spot_y'])
        for t,g,p in R:
            d=json.loads(p)
            if g!=tk or d.get('via')!='shared': continue
            n+=1
            if d['eta_ms']<=d['ms_until_wind'] or d['cycle'] in seen: continue
            pos=lambda q:c.execute('select x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(run,q,t)).fetchone()
            near=lambda q:min((round(math.dist(pos(q),v)),i) for i,v in SP.items())
            if near(tk)[1]==d['index']: continue
            seen.add(d['cycle']);late+=1
            st=[r[0] for r in c.execute('select distinct spell from creature_sample where run_id=? and instance_id=? and t between ? and ? and spell is not null',(run,ins,t-300,t+500))]
            dead=[(round((x-t)/1000,1),M[q][1]) for x,q in c.execute("select t,guid from event_row where run_id=? and instance_id=? and feature='death' and type='died' and t between ? and ?",(run,ins,t,t+15000)) if q in M]
            ot=[(M[g2][1],json.loads(p2).get('index')) for t2,g2,p2 in R if g2!=tk and t<=t2<=t+60]
            print(db,lab,round((t-s)/1000,1),'to',d['index'],'yd',round(d['path_yd']),'late',d['eta_ms']-d['ms_until_wind'],'near tank',near(tk),'healer',near(h),'casts',st,'others',ot,'dead',dead)
    print('==',db,'shared',n,'late though another lies nearer',late)
