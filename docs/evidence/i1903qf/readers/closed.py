"""closed.py DB: each accepted defensive order another own defensive closed: its states and what the bot did from 1.5 s before its fire time to 1 s after its close"""
import sqlite3,sys,json
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); acc={}
for t,run,inst,g,p in c.execute("select t,run_id,instance_id,guid,payload from event_row where type='order' and payload like '%\"kind\":\"defensive\"%' order by t").fetchall():
    p=json.loads(p); i=(run,inst,p['order_id']); acc.setdefault(i,[]).append((t,g,p))
    f=acc[i]
    if p['state']!='fired': continue
    a=[x for x in f if x[2]['state']=='accepted']
    if not a or a[0][2]['spell']==p['spell']: continue
    t0=c.execute('select started_ms from keystone_run where run_id=? and instance_id=?',(run,inst)).fetchone(); t0=t0[0] if t0 else f[0][0]
    g=c.execute('select guid from bot where name=?',(p.get('bot') or '',)).fetchone(); g=g[0] if g else f[0][1]
    print('=====',i,'bot',g,'ordered',a[0][2]['spell'],'closed by',p['spell'])
    for x in f: print(f'  {(x[0]-t0)/1e3:.2f}',json.dumps(x[2])[:600])
    o=[]
    for tt,fe,ty,q in c.execute("select t,feature,type,payload from event_row where guid=? and t between ? and ? and type!='order'",(g,a[0][0]-1500,t+800)):
        if fe in('damage',) : continue
        o.append((tt,f'{fe}.{ty} {q[:170]}'))
    for tt,s,h,ab,hp,m in c.execute('select t,spell,health_removed,absorbed,hp,max_hp from damage_taken where guid=? and t between ? and ?',(g,a[0][0]-1500,t+1500)): o.append((tt,f'HIT {s} -{100*(h or 0)/m:.0f}% hp {100*hp/m:.0f}'))
    for tt,x in sorted(o): print(f'     {(tt-t0)/1e3:.2f} {x}')
