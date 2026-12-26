import sqlite3,json,sys,collections as C
db=sys.argv[1]; N={264:'RSham',62:'Arcane',261:'Sub',104:'Guard',71:'Arms'}
d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
print([x[1] for x in d.execute('pragma table_info(damage_taken)')],[x[1] for x in d.execute('pragma table_info(member_sample)')])
for a in sys.argv[2:]:
    k,u=a.split(':'); rn,i,st=d.execute('select run_id,instance_id,started_ms from keystone_run where id=?',(k,)).fetchone()
    M={g:N[s] for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,))}; T=st+float(u)*1000
    print('== key',k,u)
    for g,n in M.items():
        r=d.execute('select t,x/100.0,y/100.0,hp,max_hp from member_sample where run_id=? and guid=? and t between ? and ? order by t',(rn,g,T-14000,T+500)).fetchall()
        print('  ',n,[(round((t-st)/1000,1),round(x),round(y),round(100*h/m)) for t,x,y,h,m in r][::3])
    for t,g,s,h,src in d.execute(f"select t,guid,spell,health_removed,source from damage_taken where run_id=? and guid in({','.join(map(str,M))}) and t between ? and ? and health_removed>60000 order by t",(rn,T-9000,T+100)):
        sn=d.execute('select name from unit where id=?',(src,)).fetchone() if src else None
        print('     ',round((t-st)/1000,2),M[g],s,h,sn and sn[0])
    for t,f,ty,g,p in d.execute(f"select t,feature,type,guid,payload from event_row where run_id=? and instance_id=? and t between ? and ? and feature in('pull','chain','gate','errand','death','lead') order by t",(rn,i,T-14000,T+300)): print('    ev',round((t-st)/1000,1),M.get(g),f,ty,p[60:300])
