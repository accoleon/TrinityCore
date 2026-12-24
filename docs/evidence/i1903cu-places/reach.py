# share of living member-seconds in combat out of the healer's reach (> 38 yd), by place and by role of the member; seconds in a row. usage: reach.py label=db:run ...
import sqlite3,sys,math,collections
SP={71:'Arms',262:'Ele',261:'Sub',250:'Blood',65:'Holy'}
for a in sys.argv[1:]:
  lab,db=a.split('='); db,run=db.split(':'); run=int(run); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); N=collections.Counter(); O=collections.Counter(); L=collections.Counter()
  for kid,ins,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)).fetchall():
    mem={g:SP.get(sp) for g,sp in c.execute('select guid,spec from keystone_member where keystone_run=?',(kid,))}; hl=[g for g in mem if mem[g]=='Holy'][0]
    b=c.execute("select min(begin_ms),max(end_ms) from creature_combat cc join unit u on u.id=cc.unit where run_id=? and instance_id=? and entry=241812",(run,ins)).fetchone(); b0=b[0] or s+400000; b1=min(b[1] or b0,s+560000)
    ph=lambda t:'first' if t<s+105000 else 'second' if t<min(b0,s+205000) else 'third' if t<b0 else 'boss'
    P=collections.defaultdict(dict)
    for t,g,x,y,hp in c.execute('select t,guid,x,y,hp from member_sample where run_id=? and instance_id=? and t between ? and ?',(run,ins,s+20000,b1)):
      if g in mem and hp>0: P[t//1000][g]=(x/100,y/100)
    run_=collections.Counter()
    for k in sorted(P):
      if hl not in P[k]: continue
      for g,v in P[k].items():
        if g==hl: continue
        o=math.dist(v,P[k][hl])>38; N[ph(k*1000),mem[g]]+=1; O[ph(k*1000),mem[g]]+=o
  print(lab,{p:{m:round(O[p,m]/max(1,N[p,m]),2) for m in('Blood','Arms','Sub','Ele')} for p in('first','second','third','boss')})
