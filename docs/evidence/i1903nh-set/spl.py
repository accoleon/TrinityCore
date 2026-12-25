import sqlite3,json,collections,re
src=open('/tmp/nh/over.py').read().split("for f,run in")[0]; exec(src)
def go(lo,hi,test):
  obs=collections.Counter(); exp=collections.Counter(); by=collections.Counter(); melee=collections.Counter(); T=0
  for f,run in (('/tmp/nh/ne.sqlite',2),('/tmp/nh/nd.sqlite',3)):
    c=sqlite3.connect('file:%s?mode=ro'%f,uri=True); U={i:(e,n) for i,e,n in c.execute('select id,entry,name from unit')}
    for kid,inst,st in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)).fetchall():
        M={g:r for g,r in c.execute('select guid,role from keystone_member where keystone_run=?',(kid,))}; tk=[g for g in M if M[g]=='tank'][0]
        for t,p in c.execute("select t,payload from event_row where run_id=? and instance_id=? and type='capacity' and payload like '%decide%' order by t",(run,inst)).fetchall():
            d=json.loads(p)
            if not test(d) or t-st>260000: continue
            dead=[x for x, in c.execute("select t from event_row where run_id=? and feature='death' and type='died' and instance_id=? and t>? order by t limit 1",(run,inst,t))]
            end=min((dead or [t+90000])[0],t+90000); T+=(end-t)/1000
            for u,b,e in c.execute('select unit,begin_ms,end_ms from creature_combat where run_id=? and instance_id=?',(run,inst)):
                s=max(0,(min(e or 1e18,end)-max(b,t))/1000)
                if U[u][0] in raw: exp[U[u][0]]+=raw[U[u][0]][2]*s
            for g,s,sp,h in c.execute('select guid,source,spell,health_removed from damage_taken where run_id=? and instance_id=? and t between ? and ?',(run,inst,t,end)):
                if g==tk: continue
                e=U.get(s,(0,'?')); obs[e[0]]+=h or 0; by[(e[1],sp)]+=h or 0
  print('seconds',round(T)); 
  for e,_ in obs.most_common(9): print(e,'k/s seen',round(obs[e]/T/1e3),'rows (reach 1)',round(exp[e]/T/1e3))
  print([(k,round(v/T/1e3)) for k,v in by.most_common(14)])
print('overlap'); go(0,0,lambda d:d['beside']>=8)
print('single'); go(0,0,lambda d:d['beside']==0 and d['chosen']>=7)
