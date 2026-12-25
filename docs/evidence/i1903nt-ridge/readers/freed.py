# every member a Pulverize hit while rooted: the tomb's health through the cast, and each dealer's target orders and blows in the 8 s before. usage: freed.py DB RUN
import sys,sqlite3,json,collections as C
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); S=C.Counter(); n=0
for t,g,inst in d.execute("select t,guid,instance_id from damage_taken where run_id=? and spell=1240280 order by t",(run,)).fetchall():
    p=d.execute("select x,y from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(run,g,t)).fetchone()
    un=[u for u, in d.execute("select distinct c.unit from creature_sample c join unit u on u.id=c.unit where run_id=? and instance_id=? and t between ? and ? and u.entry=246591",(run,inst,t-9000,t+500))]
    T=[]
    for u in un:
        s=d.execute("select (t-?)/1000.0,hp*100/max_hp,x,y from creature_sample where run_id=? and instance_id=? and unit=? and t between ? and ? order by t",(t,run,inst,u,t-12000,t+4000)).fetchall()
        dist=((s[0][2]-p[0])**2+(s[0][3]-p[1])**2)**.5/100
        T.append((dist,u,s))
    T.sort(); 
    if not T or T[0][0]>2.5: S['no tomb at the member']+=1; continue
    n+=1; dist,u,s=T[0]
    mem=dict((a,(b[:6],c)) for a,b,c in d.execute("select m.guid,m.name,m.spec from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and k.instance_id=?",(run,inst)))
    by=C.Counter()
    for a,tg,am in d.execute("select guid,target,amount from damage_done where run_id=? and instance_id=? and t between ? and ?",(run,inst,t-8000,t)):
        by[mem.get(a,('?',0))[1],'this' if tg==u else 'tomb' if tg in un else 'pack']+=am/1000
    od=[(round((a-t)/1000,1),j['bot'][:6],j['state'][:4],j.get('role') or j.get('target_role'),j.get('target_guid')) for a,j in ((a,json.loads(q)) for a,q in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='order' and payload like '%246591%' and t between ? and ?",(run,inst,t-9000,t))) if j['state'] in('issued','fired')]
    others=sorted(round(x[2][-1][0],1) for x in T[1:])
    print(inst,mem[g],'tomb hp',[(round(a,1),h) for a,h,_,_ in s[::2]][:9],'others last seen',others,'| dmg k',{f"{k[0]}>{k[1]}":round(v) for k,v in by.most_common(9)},'| orders',len(od))
print(S,n)
