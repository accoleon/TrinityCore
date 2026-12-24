# the healer's work and walking by place, and the reach orders by member and key. usage: healer.py label=db:run ...
import sqlite3,sys,json,math,collections
SP={71:'Arms',262:'Ele',261:'Sub',250:'Blood',65:'Holy'}
for a in sys.argv[1:]:
  lab,db=a.split('='); db,run=db.split(':'); run=int(run); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); H=collections.Counter(); S=collections.Counter(); W=collections.defaultdict(lambda:[0,0]); R=collections.Counter(); C=collections.Counter(); B=collections.Counter()
  for kid,ins,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)).fetchall():
    mem={g:SP.get(sp) for g,sp in c.execute('select guid,spec from keystone_member where keystone_run=?',(kid,))}; hl=[g for g in mem if mem[g]=='Holy'][0]; e=s+560000
    b=c.execute("select min(begin_ms),max(end_ms) from creature_combat cc join unit u on u.id=cc.unit where run_id=? and instance_id=? and entry=241812",(run,ins)).fetchone(); b0=b[0] or e; b1=min(b[1] or e,e)
    ph=lambda t:'first' if t<s+105000 else 'second' if t<min(b0,s+205000) else 'third' if t<b0 else 'boss' if t<b1 else 'after'
    for t,x in c.execute('select t,effective+absorbed from heal_done where run_id=? and guid=? and t between ? and ?',(run,hl,s,e)): H[ph(t)]+=x
    P=collections.defaultdict(dict)
    for t,g,x,y,hp in c.execute('select t,guid,x,y,hp from member_sample where run_id=? and instance_id=? and t between ? and ?',(run,ins,s+20000,e)):
      if g in mem and hp>0: P[g][t//500]=(x/100,y/100)
    for g in P:
      for k,v in P[g].items():
        if k-2 in P[g]: w=W[ph(k*500),mem[g]]; w[0]+=math.dist(v,P[g][k-2])>1.5; w[1]+=1
    for k in P[hl]: S[ph(k*500)]+=.5
    for g,p in c.execute("select guid,payload from event_row where run_id=? and instance_id=? and t<? and payload like '%\"need\":\"reach\"%' and payload like '%\"state\":\"accepted\"%'",(run,ins,e)):
      n=json.loads(p)['bot']; B[n]+=1
  ps=('first','second','third','boss')
  print(lab,'heal M/s',{p:round(H[p]/max(1,S[p])/1e6,3) for p in ps},'| walk healer',{p:round(W[p,'Holy'][0]/max(1,W[p,'Holy'][1]),2) for p in ps},'Ele',{p:round(W[p,'Ele'][0]/max(1,W[p,'Ele'][1]),2) for p in ps},'| reach orders',B.most_common(5))
