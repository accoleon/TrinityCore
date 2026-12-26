"""lock.py DB KEY T0 T1: the Warlock's hits, its health and distance to the tank and healer, and whom the healer healed by how much, second by second."""
import sqlite3,json,sys,math,collections as C
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
k=int(sys.argv[2]);a,b=int(sys.argv[3]),int(sys.argv[4])
rn,i,st=d.execute('select run_id,instance_id,started_ms from keystone_run where id=? order by run_id desc',(k,)).fetchone()
who={g:{268:'Tank',62:'Mage',65:'Heal',266:'Lock',261:'Rogue'}[s] for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,))}
nm={n:who[g] for g,n in d.execute('select guid,name from keystone_member where keystone_run=?',(k,))}; un=dict(d.execute('select id,name from unit'))
L=[g for g in who if who[g]=='Lock'][0]; H=[g for g in who if who[g]=='Heal'][0]
for s in range(a,b):
    q=(rn,i,st+s*1000,st+s*1000+1000)
    pos={who[g]:(x/100,y/100,100*h/m) for g,x,y,h,m in d.execute('select guid,x,y,hp,max_hp from member_sample where run_id=? and instance_id=? and t between ? and ? group by guid',q) if g in who}
    if 'Lock' not in pos: continue
    hits=C.Counter()
    for sp,h,ab in d.execute('select spell,health_removed,absorbed from damage_taken where run_id=? and instance_id=? and t between ? and ? and guid=?',q+(L,)): hits[sp]+=(h or 0)
    heal=C.Counter()
    for tg,sp,e in d.execute('select target,spell,effective from heal_done where run_id=? and instance_id=? and t between ? and ? and guid=?',q+(H,)): heal[nm.get(un.get(tg),'?')]+=e or 0
    D=lambda w:round(math.dist(pos['Lock'][:2],pos[w][:2])) if w in pos else None
    print(s,{w:round(v[2]) for w,v in pos.items()},'Lock to tank',D('Tank'),'healer',D('Heal'),'hits k',{x:round(v/1e3) for x,v in hits.items() if v>5000},'healer on',{w:round(v/1e3) for w,v in heal.items() if v>5000})
