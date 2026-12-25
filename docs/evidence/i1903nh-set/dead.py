import sqlite3,json,sys,collections,math
f,run,lim=sys.argv[1],int(sys.argv[2]),float(sys.argv[3])
c=sqlite3.connect('file:%s?mode=ro'%f,uri=True); U={i:(n,e) for i,n,e in c.execute("select id,name,entry from unit")}
for k,inst,st,rt in c.execute("select id,instance_id,started_ms,route from keystone_run where run_id=? order by route",(run,)).fetchall():
    M={g:(n,s,r) for g,n,s,r in c.execute("select guid,name,spec,role from keystone_member where keystone_run=?",(k,))}; tk=[g for g in M if M[g][2]=='tank'][0]; hl=[g for g in M if 'heal' in M[g][2]][0]
    key=sorted(n[-2:] for n,_,_ in M.values())[0]
    def pos(g,t):
        r=c.execute("select x/100.,y/100.,100*hp/max_hp from member_sample where guid=? and run_id=? and t<=? order by t desc limit 1",(g,run,t)).fetchone(); return r or (0,0,0)
    D=c.execute("select t,guid from event_row where run_id=? and feature='death' and type='died' and instance_id=? and t between ? and ? order by t",(run,inst,st,st+lim*1000)).fetchall()
    n10=lambda t: c.execute("select count(*) from creature_combat where instance_id=? and run_id=? and begin_ms<=? and (end_ms is null or end_ms>?)",(inst,run,t,t)).fetchone()[0]
    print('==',key,rt[4:],len(D))
    for t,g in D:
        h=collections.Counter()
        for s,sp,d in c.execute("select source,spell,health_removed from damage_taken where guid=? and run_id=? and t between ? and ?",(g,run,t-8000,t)): h[(U.get(s,('?',0))[0][:18],sp)]+=d or 0
        hr=c.execute("select sum(effective) from heal_done h join unit u on u.id=h.target where u.low=? and u.entry=0 and h.run_id=? and h.t between ? and ?",(g,run,t-8000,t)).fetchone()[0] or 0
        mx=c.execute("select max(max_hp) from member_sample where guid=? and run_id=?",(g,run)).fetchone()[0]; p=pos(g,t); a=pos(tk,t); b=pos(hl,t)
        print(f"  {(t-st)/1000:5.0f} {M[g][2][:4]} spec{M[g][1]} tank_yd {math.dist(p[:2],a[:2]):.0f} healer_yd {math.dist(p[:2],b[:2]):.0f} healer_hp {b[2]:.0f} tank_hp {a[2]:.0f} creatures {n10(t)} healed8s {100*hr/mx:.0f}% |",' '.join(f"{n}:{s} {100*v/mx:.0f}%" for (n,s),v in h.most_common(5)))
