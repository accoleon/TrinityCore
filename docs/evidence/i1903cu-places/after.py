# whether a step out of a danger precedes deaths and damage: deaths a 100 steps within 4 s of one, and the damage taken a second in the 4 s after it against all other combat seconds, no tank. usage: after.py label=db:run ...
import sqlite3,sys,json,collections
for a in sys.argv[1:]:
  lab,db=a.split('='); db,run=db.split(':'); run=int(run); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); n=d=dd=0; A=[0,0]; O=[0,0]
  for kid,ins,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)).fetchall():
    mem={g:r for g,r in c.execute('select guid,role from keystone_member where keystone_run=?',(kid,))}; e=s+560000; near=set()
    for t,g,p in c.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='avoid' and type='hazard' and t<?",(run,ins,e)):
      p=json.loads(p)
      if g in mem and not mem[g].startswith('tank') and p['what'] in('ground','front_arc','place') and p.get('chosen')!='shelter': n+=1; near.update((g,k) for k in range(t//1000,t//1000+4))
    dt=collections.defaultdict(float)
    for t,g,x,m,k in c.execute('select t,guid,damage+absorbed,max_hp,killed from damage_taken where run_id=? and instance_id=? and t<? and t>?',(run,ins,e,s)):
      if g in mem and not mem[g].startswith('tank'): dt[g,t//1000]+=x/max(1,m); d+=bool(k); dd+=bool(k) and (g,t//1000) in near
    live={(g,t//1000) for g,t,hp in c.execute('select guid,t,hp from member_sample where run_id=? and instance_id=? and t between ? and ?',(run,ins,s,e)) if g in mem and hp>0 and not mem[g].startswith('tank')}
    for k in live: z=A if k in near else O; z[0]+=dt.get(k,0); z[1]+=1
  print(f'{lab}: steps {n}, killing hits {d}, of them within 4 s of a step {dd} ({100*dd/max(1,n):.2f} a 100 steps) | health lost a second within 4 s of a step {A[0]/max(1,A[1]):.4f}, else {O[0]/max(1,O[1]):.4f}')
