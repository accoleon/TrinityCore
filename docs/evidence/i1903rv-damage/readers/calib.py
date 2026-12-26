import sqlite3,json,collections as C,math,sys
J='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'
B=C.defaultdict(lambda:[0,0.0,0,0]); Ch=C.defaultdict(lambda:[0,0.0,0,0,[]])
for f in [J+x+'.sqlite' for x in ('qm','qp','qt','qu','qx','rh','ri','rj','rk')]+['/tmp/rv/rm.sqlite']:
    d=sqlite3.connect(f'file:{f}?mode=ro',uri=True); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    for inst,st,rt,lv in d.execute('select instance_id,started_ms,route,level from keystone_run where run_id=?',(rn,)).fetchall():
        rows=[(t,json.loads(p)) for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='capacity' and json_extract(payload,'$.result') in ('decide','outcome') order by t",(rn,inst))]
        deaths=[t for t,in d.execute("select t from event_row where run_id=? and instance_id=? and feature='death' and type='died' and t>=? order by t",(rn,inst,st))]
        for i,(t,p) in enumerate(rows):
            if p['result']!='decide': continue
            nxt=next(((u,q) for u,q in rows[i+1:] if q['result']=='outcome' and q.get('seq')==p.get('seq')),None)
            end=nxt[0] if nxt else t+150000
            if len([1 for x in deaths if x<t and x>t-60000])>1: continue
            n=len([x for x in deaths if t<=x<=end]); c=p.get('proj_death_chance') or 0
            dth=-math.log(max(1e-9,1-min(c,.999)))
            k=('beside' if p['beside'] else 'fresh',min(int(c*10),9)); b=B[k]; b[0]+=1;b[1]+=dth;b[2]+=n>0;b[3]+=n
            q=Ch[(rt,p['chain'],lv,p['chosen'],p['reason'],'b' if p['beside'] else 'f')]; q[0]+=1;q[1]+=dth;q[2]+=n>0;q[3]+=n; q[4].append((end-t)/1000)
for k in sorted(B): b=B[k]; print(k,'n %d mean projected deaths %.2f  gathers with a death %.2f  deaths %.2f'%(b[0],b[1]/b[0],b[2]/b[0],b[3]/b[0]))
for k in sorted(Ch):
    b=Ch[k]
    if b[0]>=2: print(k,'n %d proj %.2f with death %d deaths %d  sec %.0f'%(b[0],b[1]/b[0],b[2],b[3],sum(b[4])/len(b[4])))
