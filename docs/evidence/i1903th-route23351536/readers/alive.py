"""alive.py KEY LO HI STEP: creatures in the fight and health left (M), ours; same for the log from its damage"""
import sqlite3,sys,pickle
k,lo,hi,step=sys.argv[1],*map(float,sys.argv[2:5])
o=pickle.load(open('log23351536.pkl','rb')); L={}
for t,s,u,a,am,hp,mx,x,y in o['hit']:
    if u[0] in o['players']: continue
    L.setdefault(u,[]).append((t+8.8,am))
c=sqlite3.connect('file:sx.sqlite?mode=ro',uri=True); O={}
for i,run,inst,st in c.execute("select id,run_id,instance_id,started_ms from keystone_run").fetchall():
    if c.execute("select name from keystone_member where keystone_run=?",(i,)).fetchone()[0][-2:]!=k: continue
    for u,b,e,mx in c.execute("select unit,begin_ms,end_ms,max_hp from creature_combat where instance_id=? and run_id=? and max_hp>1000000",(inst,run)):
        O[u]=((b-st)/1000,((e or 9e15)-st)/1000,[((t-st)/1000,a) for t,a in c.execute("select t,amount+coalesce(absorbed,0) from damage_done where target=? and run_id=? and instance_id=? order by t",(u,run,inst))])
t=lo
while t<=hi:
    l=[(sum(a for x,a in v if x>=t)) for v in L.values() if v[0][0]<=t<=v[-1][0] and sum(a for _,a in v)>2e6]
    r=[(sum(a for x,a in v[2] if x>=t)) for v in O.values() if v[0]<=t<=v[1] and v[2]]
    ld=sum(a for v in L.values() for x,a in v if t<=x<t+step)/step; od=sum(a for v in O.values() for x,a in v[2] if t<=x<t+step)/step
    print(f"{t:4.0f} log {len(l):2} {sum(l)/1e6:6.0f}M {ld/1e6:5.2f}M/s | {k} {len(r):2} {sum(r)/1e6:6.0f}M {od/1e6:5.2f}M/s"); t+=step
