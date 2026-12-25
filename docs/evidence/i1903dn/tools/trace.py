import sqlite3,json,sys,math
from collections import defaultdict,Counter
db,inst,lo=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]); hi=float(sys.argv[4]) if len(sys.argv)>4 else 0
q=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
kr,s0=q.execute("select id,started_ms from keystone_run where instance_id=? order by 1 desc limit 1",(inst,)).fetchone()
S={71:'Arms',261:'Subt',577:'Havoc',251:'Frost',70:'Ret',103:'Feral',260:'Outlaw',250:'BLOOD',104:'GUARD',268:'BREW',262:'Ele',105:'rdru',264:'rsham',65:'hpal',257:'hpri'}
M={g:(S.get(sp,str(sp)),r) for g,sp,r in q.execute("select guid,spec,role from keystone_member where keystone_run=?",(kr,))}
U={i:(l,e,n) for i,l,e,n in q.execute("select id,low,entry,name from unit")}
eff=[i for i,(l,e,n) in U.items() if e==245567]
for x in eff:
    r=q.execute("select min(t),max(t) from creature_sample where instance_id=? and unit=? and t>?",(inst,x,s0)).fetchone()
    if not r[0]: continue
    a,b=(r[0]-s0)/1000,(r[1]-s0)/1000
    if not(a<= (hi or lo+3) and b>=lo) : continue
    if not hi and abs(a-lo)>3.5: continue
    low=U[x][0]; ex=None
    print(f"== inst {inst} effigy {low} seen {a:.1f}-{b:.1f}")
    ords=defaultdict(dict); opened={}
    lines=[]
    for t,p in q.execute("select t,payload from event_row where type='order' and coalesce(instance_id,json_extract(payload,'$.instance_id'))=? and payload like '%\"kind\":\"target\"%' and t between ? and ? order by t,id",(inst,s0+int(a*1000)-40000,r[1]+1000)):
        d=json.loads(p); 
        ords[d['bot']][d['order_id']]=(t,d)
        lines.append((t,d))
    name={n:g for g,n in q.execute("select guid,name from keystone_member where keystone_run=?",(kr,))}
    for T in range(int(a),int(b)+2):
        t=s0+T*1000
        e=q.execute("select x,y,hp,max_hp from creature_sample where instance_id=? and unit=? and t between ? and ? order by t limit 1",(inst,x,t-500,t+600)).fetchone()
        n=q.execute("select count(distinct unit) from creature_sample where instance_id=? and t between ? and ? and hp>0",(inst,t-400,t+600)).fetchone()[0]
        sp=[f"{100*h//max(1,m)}%" for h,m in q.execute("select c.hp,c.max_hp from creature_sample c join unit u on u.id=c.unit where u.entry=245855 and c.instance_id=? and t between ? and ? group by unit",(inst,t-400,t+600))]
        o=[]
        for bn,g in name.items():
            if g not in M: continue
            cur=None
            for (tt,d) in lines:
                if tt>t+999: break
                if d['bot']!=bn: continue
                if d['state'] in('issued','accepted','fired'): cur=d
                elif cur and d['order_id']==cur['order_id']: cur=None
            p=q.execute("select x,y,hp,max_hp,z from member_sample where guid=? and t between ? and ? order by t limit 1",(g,t-500,t+600)).fetchone()
            dm=q.execute("select sum(amount) from damage_done where guid=? and target=? and t between ? and ?",(g,x,t,t+999)).fetchone()[0] or 0
            al=q.execute("select sum(amount) from damage_done where guid=? and t between ? and ?",(g,t,t+999)).fetchone()[0] or 0
            yd=math.hypot(p[0]-e[0],p[1]-e[1])/100 if p and e else -1
            c='-' if not cur else ('EFF' if cur['target_guid']==low else {'Spirit of Hunger':'spir'}.get(cur['target'],cur['target'][:5]))+{'focus':'','guard':'/g','escort':'/e'}.get(cur['role'],cur['role'])
            o.append(f"{M[g][0]}:{c} {yd:.0f}y {dm/1e3:.0f}/{al/1e3:.0f}k" + ("" if p and p[2] else " DEAD"))
        print(T,f"hp{100*e[2]//e[3]}%" if e else "?",f"n{n} S{sp}"," | ".join(o))
    for t,d in lines:
        if d['target_guid']==low and d['state'] in('refused','missed','landed'): print("  ord",round((t-s0)/1000,1),M[name[d['bot']]][0],d['role'],d['state'],d['reason'],d['damage'])
    for t,g,ty,p in q.execute("select t,guid,type,payload from event_row where type in('set_aside','melee_gate','sight_blocked','priority_enemy','no_escort') and t between ? and ? order by t",(r[0],r[1])):
        d=json.loads(p)
        if g in M or d.get('instance_id')==inst: print("  ",round((t-s0)/1000,1),M.get(g,('',))[0],ty,{k:d[k] for k in('why','what','entry','target','target_yd','other','nearest_spawn','margin_yd','stack','health_pct') if k in d})
