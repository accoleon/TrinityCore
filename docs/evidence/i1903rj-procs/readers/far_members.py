"""Seconds a living damage dealer or healer was farther than 60 yd from the tank while the party fought, from second 60 to 420, by key, with the longest stretch. far_members.py NAME=DB..."""
import sqlite3,sys,math,bisect
for a in sys.argv[1:]:
    n,p=a.split('=');c=sqlite3.connect(f'file:{p}?mode=ro',uri=True);R=c.execute('select max(run_id) from keystone_run').fetchone()[0]
    for k,rt,i,s in c.execute('select id,route,instance_id,started_ms from keystone_run where run_id=? order by route,id',(R,)).fetchall():
        M=c.execute('select guid,name,role from keystone_member where keystone_run=?',(k,)).fetchall();tk=[m for m in M if m[2]=='tank'][0][0]
        T={t//500:(x,y) for t,x,y in c.execute('select t,x/100.,y/100. from member_sample where run_id=? and guid=? and t between ? and ?',(R,tk,s+60000,s+420000))};out=[]
        for g,nm,ro in M:
            if g==tk: continue
            tot=0;best=(0,0);cur=None;last=None
            for t,x,y,hp in c.execute('select t,x/100.,y/100.,hp from member_sample where run_id=? and guid=? and t between ? and ? order by t',(R,g,s+60000,s+420000)):
                q=T.get(t//500) or T.get(t//500-1)
                far=q and hp>0 and math.dist(q,(x,y))>60
                if far:
                    if last and t-last<3000: tot+=t-last
                    cur=cur or t
                    if t-cur>best[0]: best=(t-cur,cur)
                else: cur=None
                last=t
            if tot>8000: out.append((nm,ro,round(tot/1000),'longest %d s from %d'%(best[0]/1000,(best[1]-s)/1000)))
        print(n,k,rt,out)
