# usage: outs.py <db>... : every member of every Frozen Tempest: outside the 10 yd eye at its start or during it, the outside ticks
# (1297749), and the member's walk rows (soak walk round, hazard escape) in the storm before it first stood outside.
import sqlite3,json,sys,math,bisect,collections
T=collections.Counter()
for db in sys.argv[1:]:
  c=sqlite3.connect('file:%s?mode=ro'%db,uri=True); nm=dict(c.execute('select guid,name from bot'))
  for eid,o,e,inst in c.execute('select id,opened_ms,ended_ms,instance_id from encounter where encounter_id=3208').fetchall():
    mem=[r[0] for r in c.execute('select guid from encounter_player where encounter=?',(eid,))]
    casts=[(t,json.loads(p)) for t,p in c.execute("select t,payload from event where feature='timeline' and type='enemy_cast_begin' and t between ? and ? and payload like '%\"spell\":1235656%'",(o,e))]
    dead=c.execute('select guid,t_ms,spell from encounter_death where encounter=?',(eid,)).fetchall()
    for t0,d in casts:
      if d['instance_id']!=inst or d['spell']!=1235656: continue
      bx,by=d['caster_x'],d['caster_y']; s=t0+4000; end=min(s+8000,e)
      if s>=e: continue
      T['storms']+=1
      for g in mem:
        ev=c.execute('select t,feature,type,payload,x,y from event where guid=? and t between ? and ? order by t,id',(g,t0-6000,end+1500)).fetchall()
        if not any(f=='damage' and ty=='taken' and s-500<=t<=end+500 and json.loads(p)['spell']==1235658 for t,f,ty,p,x,y in ev): continue
        T['member-storms']+=1
        pos=[(t,math.hypot(x-bx,y-by)) for t,f,ty,p,x,y in ev if x is not None]
        d0=[q for q in pos if q[0]<=s+300]; d0=d0[-1][1] if d0 else -1
        ins=[q for q in pos if s+300<=q[0]<=end]
        out=[json.loads(p)['damage'] for t,f,ty,p,x,y in ev if f=='damage' and ty=='taken' and s-500<=t<=end+1500 and json.loads(p)['spell']==1297749]
        far=max([q[1] for q in ins]+[d0]); died=[x for x in dead if x[0]==g and s-500<=x[1]<=end+1500]
        push=sum(1 for t,f,ty,p,x,y in ev if f=='knockback' and ty=='started' and s<=t<=end+500)
        if far<=10 and not out: continue
        T['left the eye']+=1
        if d0>10: T['outside at start']+=1
        else: T['walked/pushed out']+=1
        fo=next((q[0] for q in ins if q[1]>10),s)
        why=collections.Counter()
        for t,f,ty,p,x,y in ev:
          if s-(4000 if d0>10 else 0)<=t<=fo+100:
            q=json.loads(p)
            if f=='avoid' and ty=='hazard' and q.get('what') in('ground','escape_again','least_bad'): why['esc:'+q['source']]+=1
            if f=='encounter' and ty=='soak' and q.get('role')=='walk': why['soakwalk around=%s'%q['around']]+=1
        if d0<=10 and any('Squall' in k for k in why): T['.. with a Squall escape before']+=1
        if d0<=10 and any('around=True' in k for k in why): T['.. with a soak walk round before']+=1
        if out: T['with outside ticks']+=1; T['outside ticks']+=len(out)
        if died: T['died']+=1
        order=next(((s-t)/1000 for t,f,ty,p,x,y in ev if f=='encounter' and ty=='soak' and 'soaker_rank' in p),None)
        print(db[-9:-7],'enc',eid,'storm %3d'%((s-o)/1000),'%-10s'%nm[g],'d0 %4.1f far %4.1f pushes %d ticks %d dmg %dk'%(d0,far,push,len(out),sum(out)/1000),'DIED' if died else '','order %.1fs before'%order if order is not None else 'no order',dict(why))
print(dict(T))
