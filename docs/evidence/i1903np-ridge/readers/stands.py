# each stretch of 4 s or more a member stands still over 30 yd from a tank in its fight: who holds its feet, root, casts. usage: stands.py DB RUN SPEC
import sys,sqlite3,json,collections as C
from parts import *
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); sp=int(sys.argv[3]); tot=C.Counter()
for i,r,st,kr in d.execute("select instance_id,route,started_ms,id from keystone_run where run_id=?",(run,)).fetchall():
    x=ours(d,run,i,r,st); M={g:(s,ro) for g,s,ro in d.execute("select guid,spec,role from keystone_member where keystone_run=?",(kr,))}
    g=[g for g in M if M[g][0]==sp]
    if not x or not g: continue
    g=g[0]; t=[q for q in M if M[q][1]=='tank'][0]; f={int(e[0]) for e in x['ev']}
    T={tt//1000:(a,b) for tt,a,b in d.execute("select t,x,y from member_sample where run_id=? and guid=? and t>?",(run,t,st+x['b'][0]*1000))}
    run_=[]; last=None
    def end():
        if len(run_)>=4:
            a,z=run_[0][0],run_[-1][0]+1
            ow=[(json.loads(p).get('caller'),ty) for p,ty in d.execute("select payload,type from event_row where run_id=? and guid=? and feature='owner' and t between ? and ?",(run,g,(a-12)*1000,z*1000))]
            c=d.execute("select count(*),group_concat(distinct spell) from cast where run_id=? and guid=? and t between ? and ?",(run,g,a*1000,z*1000)).fetchone() if d.execute("select 1 from sqlite_master where name='cast'").fetchone() else None
            tomb=d.execute("select 1 from creature_sample c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=246591 and c.hp>0 and c.t between ? and ? and abs(c.x-?)<150 and abs(c.y-?)<150 limit 1",(run,i,a*1000,z*1000,run_[0][1],run_[0][2])).fetchone()
            hold=[y for y,ty in ow][-1:] if ow and ow[-1][1]=='claim' else sorted({y for y,ty in ow})
            k='tomb' if tomb else ','.join(map(str,hold)) or '-'; tot[k]+=z-a
            print(i,round(a-st/1000),f"+{z-a}s tank {run_[0][3]:.0f}->{run_[-1][3]:.0f} yd",k)
        run_.clear()
    for tt,X,Y,hp in d.execute("select t/1000,x,y,hp from member_sample where run_id=? and guid=? and t>? order by t",(run,g,st+x['b'][0]*1000)):
        q=T.get(tt); 
        if q and hp and int(tt-st/1000) in f:
            D=((q[0]-X)**2+(q[1]-Y)**2)**.5/100
            if D>30 and (not run_ or abs(run_[-1][1]-X)+abs(run_[-1][2]-Y)<150): run_.append((tt,X,Y,D)); continue
        end()
    end()
print(tot)
