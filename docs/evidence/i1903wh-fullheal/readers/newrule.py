"""newrule.py FILE.sqlite...: the four changes against an archive. (1) members at 50 percent or less while out of combat, by their own fight rows, with the damage they take in the next 3 s
and whether that kills them: the uses the heal to full gains; (2) care after a fight cut by the hazard walk in the same second; (3) interrupt walks begun between a boss's door_ready and its pull."""
import sqlite3,sys,json
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); K=c.execute('select id,instance_id,started_ms,ended_ms from keystone_run').fetchall(); n=len(K); gain=[]; cut=[]; walk=[]
    for q,i,z,e in K:
        e=e or c.execute('select max(t) from damage_done where instance_id=?',(i,)).fetchone()[0]; M={g:(a,r,s) for g,a,r,s in c.execute('select guid,name,role,spec from keystone_member where keystone_run=?',(q,))}
        for g in M:
            fights=[(t-json.loads(p)['ms'],t) for t,p in c.execute("select t,payload from event_row where guid=? and type='fight_end' and t between ? and ? order by t",(g,z,e))]; IN=lambda t:any(a<=t<=b for a,b in fights)
            last=-1e9
            for t,h,m in c.execute('select t,hp,max_hp from member_sample where guid=? and t between ? and ? and max_hp>0 and hp>0 order by t',(g,z,e)):
                if h/m<=.5 and not IN(t) and t-last>10000:
                    d=c.execute('select sum(health_removed),max(killed) from damage_taken where guid=? and t between ? and ?',(g,t,t+3000)).fetchone()
                    if (d[0] or 0)/m>=h/m*.999 or d[1]: gain.append((i,round((t-z)/1000,1),M[g][1],round(100*h/m),'dies' if d[1] else 'healed')); last=t
            cc=[t for t, in c.execute("select t from event_row where guid=? and type='hazard' and payload like '%cancel_cast%' and t between ? and ?",(g,z,e))]
            for a,t in enumerate(cc):
                if a+7<len(cc) and cc[a+7]-t<1000 and (not cut or cut[-1][0]!=i or t-z-cut[-1][1]*1000>5000): 
                    cut.append((i,round((t-z)/1000,1),M[g][1],'fight' if IN(t) else 'after'))
        doors=[t for t, in c.execute(f"select t from event_row where type='carry' and payload like '%door_ready%' and guid in ({','.join(map(str,M))}) and t between ? and ?",(z,e))]
        for t in doors:
            for a,y,p in c.execute(f"select t,guid,type from event_row where type like 'kick_step_in%' and guid in ({','.join(map(str,M))}) and t between ? and ?",(t-500,t+8000)): walk.append((i,round((a-z)/1000,1),M[y][2],p))
    print(f,'keys',n,'\n  gained uses a key %.2f'%(len(gain)/n),gain,'\n  cut 8 times in a second',cut,'\n  interrupt walks after door_ready',len(walk),walk)
