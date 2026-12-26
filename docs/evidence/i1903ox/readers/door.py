"""Members at Nalorakk: door.py DB RUN: where each stands 3 s after his fight begins, the farthest from him, the door's side (x under 4957 is outside), and the longest a living member stays over 45 yd from the tank."""
import math,sqlite3,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2])
for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by route,id',(run,)).fetchall():
    M={g:(n,r) for g,n,r in c.execute('select guid,name,role from keystone_member where keystone_run=?',(k,))}
    b=c.execute("select min(begin_ms),max(end_ms) from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and u.name='Nalorakk'",(run,i)).fetchone()
    if not b[0]: continue
    pos={}; low={}
    for t,g,x,y,hp in c.execute('select t,guid,x/100.0,y/100.0,hp from member_sample where run_id=? and instance_id=? and t between ? and ? order by t',(run,i,b[0],b[1])):
        pos.setdefault(t//500,{})[g]=(x,y,hp)
    tank=next(g for g in M if M[g][1]=='tank'); far={}; out={}
    for q,v in pos.items():
        for g,(x,y,hp) in v.items():
            if hp>0 and tank in v:
                far[g]=far.get(g,0)+(math.dist((x,y),v[tank][:2])>45)
                out[g]=out.get(g,0)+(x<4957 and q*500>b[0]+3000)
    print(next(iter(M.values()))[0][-2:],'fight',round((b[0]-s)/1e3),round(((b[1] or s)-s)/1e3),'samples over 45 yd from the tank',{M[g][0][:6]:n for g,n in far.items() if n},'samples outside the door',{M[g][0][:6]:n for g,n in out.items() if n})
