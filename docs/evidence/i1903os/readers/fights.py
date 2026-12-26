"""Creatures that leave a fight alive while their party still fights: fights.py DB RUN. Ends other than a death, with the living members then and the seconds
until the creature fights again; the farthest place from where its fight began; and steps of over 12 yd in one second on creature samples (not a charge or jump)."""
import sqlite3,sys
from collections import Counter
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2]); why=Counter(); early=[]; n=0
for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by id',(run,)).fetchall():
    G=[g for g, in c.execute('select guid from keystone_member where keystone_run=?',(k,))]; suf=c.execute('select name from keystone_member where keystone_run=? limit 1',(k,)).fetchone()[0][-2:]
    n+=c.execute('select count(*) from creature_combat where run_id=? and instance_id=?',(run,i)).fetchone()[0]
    for u,name,b,e,by,rs,hp in c.execute("select cc.unit,u.name,begin_ms,end_ms,end_by,reason,end_hp from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and coalesce(end_hp,1)>0 and end_ms is not null",(run,i)).fetchall():
        live=0
        for g in G:
            r=c.execute('select hp from member_sample where run_id=? and guid=? and t between ? and ? order by t desc limit 1',(run,g,e-2500,e)).fetchone(); live+=bool(r and r[0])
        why[(by,rs,'party alive' if live>=4 else 'party down')]+=1
        if live>=4 and by=='evaded': early.append((suf,round((e-s)/1000),name))
print('fights',n); [print(' ',v,*k) for k,v in why.most_common(14)]; print('evades with the party alive',len(early),early[:70])
# an evade after a fight (over 5 s, or below full health) apart from a creature let go before it struck; and creatures beside their victim that shift in a second
long=[]
for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)).fetchall():
    G=[g for g, in c.execute('select guid from keystone_member where keystone_run=?',(k,))]; suf=c.execute('select name from keystone_member where keystone_run=? limit 1',(k,)).fetchone()[0][-2:]
    for name,b,e,hp,mx in c.execute("select u.name,begin_ms,end_ms,end_hp,max_hp from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and end_by='evaded' and (end_ms-begin_ms>5000 or end_hp<max_hp)",(run,i)):
        live=sum(bool((r:=c.execute('select hp from member_sample where run_id=? and guid=? and t between ? and ? order by t desc limit 1',(run,g,e-2500,e)).fetchone()) and r[0]) for g in G)
        if live>=4: long.append((suf,round((e-s)/1000),name,round((e-b)/1000),round(100*hp/mx)))
print('of them after a fight (key, second, name, fight s, health %)',long)
near=far=drop=0
P={}
for t,g,x,y,z in c.execute('select t,guid,x/100.0,y/100.0,z/100.0 from member_sample where run_id=?',(run,)): P[(g,t//1000)]=(x,y,z)
last={}
for t,u,x,y,z,low in c.execute("select cs.t,cs.unit,cs.x/100.0,cs.y/100.0,cs.z/100.0,v.low from creature_sample cs join unit v on v.id=cs.target where cs.run_id=? order by cs.t",(run,)):
    p=P.get((low,t//1000)); q=last.get(u); last[u]=(t,x,y,z)
    if not p or not q or t-q[0]>1300 or ((q[1]-p[0])**2+(q[2]-p[1])**2)**.5>8 or ((x-p[0])**2+(y-p[1])**2)**.5>8: continue
    m=((x-q[1])**2+(y-q[2])**2)**.5
    if m>0.3: near+=1; far+=m>9; drop+=abs(z-q[3])>3
print('shifts of a creature beside its victim within a second',near,'over 9 yd',far,'over 3 yd up or down',drop)
