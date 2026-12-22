"""bellow_cooldowns.py DB RUN [WAVE LETTER]: per party and bellow the raid cooldowns, own defensives and deaths."""
# per party and bellow: raid cooldown fired within the window, own defensive order per member, mean health before, deaths
import sqlite3,sys,json,collections
DB=sys.argv[1]; run=int(sys.argv[2])
c=sqlite3.connect(f"file:{DB}?mode=ro",uri=True); nm=dict(c.execute("select guid,name from bot"))
P={}
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='pull' and type='prepull' order by t",(run,)):
    if json.loads(p)['result']=='pull': P.setdefault(nm[g][-2:],t)
O=collections.defaultdict(list); X=collections.defaultdict(list)
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='controller' and type='order' and payload like '%\"state\":\"fired\"%'",(run,)):
    p=json.loads(p)
    if p['kind'] in('group_cooldown','defensive'): O[nm[g][-2:]].append((t,p['kind'],nm[g][:2],p['spell_name']))
for t,g in c.execute("select t,guid from event where run_id=? and feature='death' and type='died' order by t",(run,)): X[nm[g][-2:]].append((t,nm[g][:2]))
for s in sorted(P):
    print('==',sys.argv[3]+s[-1] if len(sys.argv)>3 else s)
    for n in range(1,8):
        at=P[s]+9000+(n-1)*40100
        dead=[(round((t-P[s])/1000),w) for t,w in X[s] if P[s]<t<=at+14000]
        raid=[(round((t-at)/1000,1),w,x) for t,k,w,x in O[s] if k=='group_cooldown' and at-6000<=t<=at+14000]
        own=[f"{w}:{x}{round((t-at)/1000):+d}" for t,k,w,x in O[s] if k=='defensive' and at-4000<=t<=at+3000]
        sup=[f"{w}:{x}{round((t-at)/1000):+d}" for t,k,w,x in O[s] if k=='defensive' and at+14000<=t<=at+34000]
        print(f"  {n} raid {raid} own {own} between {sup} dead {dead}")
        if len(dead)>=4: break
