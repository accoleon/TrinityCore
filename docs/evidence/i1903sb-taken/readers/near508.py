import sqlite3,json,math
T='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'
SX,SY=4291.09,-5045.54
for s,p,ks in(('rl','rl.sqlite',range(1,5)),('rm','rm.sqlite',(1,5,6)),('ri',T+'ri.sqlite',(1,2,3,4)),('rt',T+'rt.sqlite',(1,2,3,6))):
    d=sqlite3.connect(f'file:{p}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
    for k in ks:
        i,st,rn=d.execute('select instance_id,started_ms,run_id from keystone_run where id=?',(k,)).fetchone()
        best=(99,);trail=[]
        for t,p2 in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='stand_pack' and t between ? and ? order by t",(rn,i,st+15000,st+42000)):
            j=json.loads(p2)
            for u in (j.get('units') or '').split(';'):
                a=u.split(':')
                if len(a)<4: continue
                x,y=float(a[1]),float(a[2]); r=math.hypot(x-SX,y-SY)
                if r<best[0]: best=(round(r,1),round((t-st)/1000,1),a[0],x,y,'tank',round(j['tank_x']),round(j['tank_y']))
        print(s,k,best)
d=sqlite3.connect(f'file:{T}rt.sqlite?mode=ro',uri=True)
print('strikes', d.execute("select spell,guid,count(distinct t),(max(t)-min(t))/1000 from damage_done where spell in(1306639,1310088,1310209) group by 1,2").fetchall()[:30])
