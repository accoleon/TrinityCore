# every Frigid Roar cast: how it ended, who was in reach, the kick orders. usage: roar.py DB RUN [SPELL]
import sys,sqlite3,json,collections as C
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); sp=int(sys.argv[3]) if len(sys.argv)>3 else 1309919
for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
    c=C.Counter(); L=[]
    for t,ty,p in d.execute("select t,type,payload from event_row where run_id=? and instance_id=? and type in('enemy_cast_begin','enemy_cast_end','enemy_cast','interrupt','interrupt_outcome') and payload like ? order by t",(run,inst,f'%{sp}%')):
        j=json.loads(p); c[(ty,j.get('result') or j.get('outcome') or j.get('end') or j.get('state') or j.get('reason') or '')]+=1; L.append((round((t-st)/1000,1),ty,p[:260]))
    print(route,inst,dict(c))
    if len(sys.argv)>4 and str(inst)==sys.argv[4]: [print('   ',*l) for l in L[:40]]
