import sqlite3,sys,json
c=sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/i1903on/logs/worldserver/bots-events.sqlite?mode=ro',uri=True)
def key(suf,run=4):
    for k,i,s in c.execute("select id,instance_id,started_ms from keystone_run where run_id=?",(run,)).fetchall():
        M={g:(n,sp,r) for g,n,sp,r in c.execute("select guid,name,spec,role from keystone_member where keystone_run=?",(k,))}
        if any(v[0].endswith(suf) for v in M.values()): return i,s,M
if __name__=='__main__':
    suf,a,b=sys.argv[1],float(sys.argv[2]),float(sys.argv[3]); feat=sys.argv[4].split(',') if len(sys.argv)>4 else None
    i,s,M=key(suf)
    for t,g,su,f,ty,p in c.execute("select t,guid,subsystem,feature,type,payload from event_row where run_id=4 and instance_id=? and t between ? and ? order by t",(i,s+a*1000,s+b*1000)):
        if feat and f not in feat: continue
        print(f"{(t-s)/1000:.1f} {M.get(g,(g,))[0]} {f}.{ty} {p[:600]}")
