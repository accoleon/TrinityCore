import sqlite3,json,sys
db=sys.argv[1]
c=sqlite3.connect(f'file:/home/accoleon/.claude-personal/jobs/dfafac33/tmp/{db}.sqlite?mode=ro',uri=True)
tomb={x[0] for x in c.execute("select id from unit where name='Glacial Tomb'")}
nm={x[0]:x[2] for x in c.execute('select id,low,name from unit')}
heal=('Restoration','Holy')
print('key place secs | ooc: passage_wait shelter calm_wait other | fight s with <=2 creatures (M/s) , 3-5 (M/s), 6+ (M/s) | dealer s without damage in fight')
for n,(i,m) in enumerate(c.execute('select instance_id,started_ms from keystone_run order by instance_id').fetchall()):
  ev=[(t,ty,json.loads(p)) for t,ty,p in c.execute("select t,type,payload from event_row where instance_id=? and type in ('engaged','stand_reason') or instance_id=? and type='chain' and payload like '%calm_wait%' order by t",(i,i))]
  en=[(t,d.get('spawn_id') or 0) for t,ty,d in ev if ty=='engaged']
  f=lambda s:min([t for t,q in en if q in s],default=None)
  A=f({12195031,12195032,12195041,12195047,12195048,12195049});R=f({12195071,12195072});B=c.execute('select min(begin_ms) from creature_combat cc join unit u on u.id=cc.unit where instance_id=? and u.entry=244100',(i,)).fetchone()[0]
  cc=[(b,e or 9e15) for un,b,e in c.execute('select unit,begin_ms,end_ms from creature_combat where instance_id=?',(i,)) if un not in tomb]
  dd=c.execute('select t,guid,amount from damage_done where instance_id=?',(i,)).fetchall()
  tot={}
  for t,g,a in dd: tot[g]=tot.get(g,0)+a
  dl=sorted(tot,key=tot.get,reverse=True)[:3]
  sr=[(t,d) for t,ty,d in ev if ty=='stand_reason']; cw={t//1000 for t,ty,d in ev if ty=='chain'}
  for pl,a,b in (('field',A,R),('ridge',R,B)):
    if not a or not b: print(chr(97+n),pl,'-');continue
    o=dict(passage=0,shelter=0,calm=0,other=0);k=[0,0,0];q=[0,0,0];idle=0
    per={}
    hit=set()
    for t,g,am in dd:
      if a<=t<b: s=(t-a)//1000;per[s]=per.get(s,0)+am;hit.add((s//2,g))
    for s in range((b-a)//1000):
      t=a+s*1000;nn=sum(1 for x,y in cc if x<=t<y)
      if nn==0:
        w=None
        for z,d in sr:
          if z<=t: w=d['reason']
          else: break
        o['calm' if (t//1000 in cw) else 'passage' if w=='passage' else 'shelter' if w=='shelter' else 'other']+=1
      else:
        j=0 if nn<=2 else 1 if nn<=5 else 2
        k[j]+=1;q[j]+=per.get(s,0)
        idle+=sum(1 for g in dl if (s//2,g) not in hit)
    print(chr(97+n),pl,(b-a)//1000,'|',*o.values(),'|',' '.join(f'{x}s@{y/max(x,1)/1e6:.1f}' for x,y in zip(k,q)),'|',idle)
