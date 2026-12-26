"""lives.py DB LABEL LO HI: per creature the first and last blow, who struck first, damage taken, spawn id"""
import sqlite3,sys
db,lab,lo,hi=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4])
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
N={104:'BEAR',264:'SHAM',261:'ROGU',62:'MAGE',71:'WARR'}
for i,run,inst,st in c.execute("select id,run_id,instance_id,started_ms from keystone_run order by instance_id").fetchall():
    mem={g:(n,s) for g,n,s in c.execute("select guid,name,spec from keystone_member where keystone_run=?",(i,))}
    if list(mem.values())[0][0][-2:]!=lab: continue
    L={}
    for t,g,u,am,fl in c.execute(f"select t,guid,target,amount+coalesce(absorbed,0),flags from damage_done where run_id=? and t between ? and ? and guid in ({','.join(map(str,mem))}) order by t",(run,st,st+hi*1000)):
        s=(t-st)/1000
        d=L.setdefault(u,[s,g,s,0,0]);d[2]=s;d[3]+=am or 0;d[4]|=(fl or 0)&1
    cc={u:(b,bh,e,by,eh) for u,b,bh,e,by,eh in c.execute("select unit,begin_ms,begin_hp,end_ms,end_by,end_hp from creature_combat where instance_id=? and run_id=?",(inst,run))}
    tot=0
    for u,(f,g,l,d,k) in sorted(L.items(),key=lambda z:z[1][0]):
        if l<lo or f>hi: continue
        nm,low,guid=c.execute("select name,low,guid from unit where id=?",(u,)).fetchone()
        b=cc.get(u)
        print(f"{f:6.1f}-{l:6.1f} {l-f:4.0f}s {nm[:20]:20} {low} by {N[mem[g][1]]} {d/1e6:5.1f}M {'killed' if k else '-'} {'combat from %.0f to %.0f %s'%((b[0]-st)/1000,((b[2] or 0)-st)/1000,b[3]) if b else ''}")
