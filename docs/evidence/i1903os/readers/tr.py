"""Positions around a moment: tr.py DB:RUN KEYSUFFIX FROM TO [STEP] [ENTRY,ENTRY] -- members then creatures in the fight, with yards from the tank"""
import sqlite3,sys,json,math
db,run=sys.argv[1].rsplit(':',1); run=int(run); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
suf,a,b=sys.argv[2],float(sys.argv[3]),float(sys.argv[4]); step=float(sys.argv[5]) if len(sys.argv)>5 else 1; ent=set(map(int,sys.argv[6].split(','))) if len(sys.argv)>6 else None
for k,i,s in c.execute("select id,instance_id,started_ms from keystone_run where run_id=?",(run,)).fetchall():
    M={g:(n,sp,r) for g,n,sp,r in c.execute("select guid,name,spec,role from keystone_member where keystone_run=?",(k,))}
    if any(v[0].endswith(suf) for v in M.values()): break
else: sys.exit('no key')
lo=lambda t:int(s+t*1000)
MS={};CS={}
for t,g,x,y,hp,mh,tg,sp in c.execute("select t,guid,x/100.0,y/100.0,hp,max_hp,target,spell from member_sample where run_id=? and instance_id=? and t between ? and ? order by t",(run,i,lo(a-3),lo(b+1))): MS.setdefault(g,[]).append((t,x,y,hp,mh,tg,sp))
U={u:(e,n,l) for u,e,n,l in c.execute("select id,entry,name,low from unit")}
for t,u,x,y,hp,mh,tg,sp,z in c.execute("select t,unit,x/100.0,y/100.0,hp,max_hp,target,spell,z/100.0 from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t",(run,i,lo(a-6),lo(b+1))): CS.setdefault(u,[]).append((t,x,y,hp,mh,tg,sp,z))
t=a
tank=next(g for g,v in M.items() if v[2].lower()=='tank')
def last(L,T,m): 
    r=None
    for e in L:
        if e[0]<=T and T-e[0]<=m: r=e
    return r
while t<=b:
    T=lo(t); tk=last(MS.get(tank,[]),T,3000); out=[f'{t:.1f}']
    for g,v in M.items():
        r=last(MS.get(g,[]),T,3000)
        if r and tk: out.append(f"  {v[0][:6]}/{v[1]}:({r[1]:.0f},{r[2]:.0f}) {100*r[3]//max(1,r[4])}% d{math.dist(r[1:3],tk[1:3]):.0f}{' s%d'%r[6] if r[6] else ''}")
    print(' '.join(out))
    for u,L in CS.items():
        r=last(L,T,6000)
        if not r or not tk or (ent and U[u][0] not in ent): continue
        tn=U.get(r[5],(0,'-',0)) if r[5] else (0,'-',0)
        print(f"      {U[u][1]} {U[u][0]}/{U[u][2]%10000} ({r[1]:.1f},{r[2]:.1f}) {100*r[3]//max(1,r[4])}% dt{math.dist(r[1:3],tk[1:3]):.0f} -> {tn[1]}{' s%d'%r[6] if r[6] else ''}")
    t+=step
