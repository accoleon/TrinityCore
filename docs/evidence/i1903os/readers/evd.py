import sqlite3,sys,json,math
db,run,suf,T=sys.argv[1],int(sys.argv[2]),sys.argv[3],float(sys.argv[4])
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)).fetchall():
    M={g:(n,x) for g,n,x in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))}
    if not any(n.endswith(suf) for n,_ in M.values()): continue
    for u,n,low,b,e,bx,by,bz,ex,ey,ez,hp,mx in c.execute("select cc.unit,u.name,u.low%1000,begin_ms,end_ms,begin_x,begin_y,begin_z,end_x,end_y,end_z,end_hp,max_hp from creature_combat cc join unit u on u.id=cc.unit where run_id=? and instance_id=? and end_by='evaded' and end_ms between ? and ?",(run,i,s+(T-3)*1e3,s+(T+3)*1e3)).fetchall():
        print(n,low,'fight',round((b-s)/1e3,1),'-',round((e-s)/1e3,1),'from',(round(bx),round(by),round(bz)),'to',(round(ex),round(ey),round(ez)),'hp',round(100*(hp or 0)/mx))
        for t,x,y,z,tg,p in c.execute('select t,x/100.0,y/100.0,z/100.0,target,null from creature_sample where run_id=? and unit=? and t between ? and ? order by t',(run,u,e-5000,e+3000)): print('    ',round((t-s)/1e3,1),round(x,1),round(y,1),round(z,1),'->',M.get(c.execute('select low from unit where id=?',(tg,)).fetchone()[0] if tg else 0,('',))[0])
    for g,(n,x) in M.items(): print(n[:7],x,[(round((t-s)/1e3),round(a),round(b),round(100*h/m)) for t,a,b,h,m in c.execute('select t,x/100.0,y/100.0,hp,max_hp from member_sample where run_id=? and guid=? and t between ? and ? order by t',(run,g,s+(T-4)*1e3,s+(T+2)*1e3))][::2])
