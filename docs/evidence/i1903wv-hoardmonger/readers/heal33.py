"""heal33.py ARCHIVE...: our slams with the healer more than 18.5 yd from the slam spot as the cast begins: how far, how it came there, what its spacing rows say in the 10 s before"""
import sqlite3,sys,json,math,collections
for path in sys.argv[1:]:
    c=sqlite3.connect(f'file:{path}?mode=ro',uri=True); run=c.execute('select max(run_id) from keystone_run').fetchone()[0]; n=0; why=collections.Counter(); far=collections.Counter()
    u=','.join(str(x) for x, in c.execute('select id from unit where entry=241812'))
    for kid,inst,st in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)).fetchall():
        B=c.execute(f"select t from creature_sample where run_id=? and instance_id=? and unit in ({u}) and spell in(1234021,1235129) order by t",(run,inst)).fetchall(); T=[]
        for t, in B:
            if not T or t-T[-1]>6000: T.append(t)
        for g,name,spec in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(kid,)).fetchall():
            role='tank' if spec==250 else 'healer' if spec==65 else name[:6]
            for t in T:
                s=c.execute('select t,x,y from member_sample where guid=? and t between ? and ? order by abs(t-?) limit 1',(g,t-600,t+600,t)).fetchone()
                if not s: continue
                d=math.hypot(s[1]/100-4246.5,s[2]/100+5240.9); far[role,'n']+=1
                if d>18.5: far[role,'>18.5']+=1
                if d>25: far[role,'>25']+=1
                if role=='healer' and d>18.5:
                    r=c.execute("select t,feature,payload from event_row where guid=? and t between ? and ? and feature in('posture','hazard') order by t",(g,t-10000,t)).fetchall()
                    print(' ',name,round((t-st)/1000,1),'yd',round(d,1),[(round((x[0]-t)/1000,1),json.loads(x[2]).get('what')) for x in r][-9:])
    print(path.split('/')[-2],dict(far))
