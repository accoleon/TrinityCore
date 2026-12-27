import sys,sqlite3,json
from statistics import median
from collections import defaultdict
for a in sys.argv[1:]:
    f,_,pre=a.partition(':'); c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); D=defaultdict(list); dm=defaultdict(list); act=defaultdict(list)
    for k,run,inst,st in c.execute('select id,run_id,instance_id,started_ms from keystone_run').fetchall():
        m={g:(n,s) for g,n,s in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))}
        if pre and list(m.values())[0][0][-2] not in pre: continue
        seen={}; b=None
        for t,p in c.execute("select t,payload from event_row where instance_id=? and feature='pull' and type='pull' and t between ? and ? order by t",(inst,st-5000,st+400000)):
            d=json.loads(p); r=d.get('result'); n=d.get('pull_n')
            if r=='pulling' and b is None: b=t; D['start to first pull'].append((t-st)/1000)
            if (r,n) not in seen and b: seen[r,n]=t; D[f'{r} {n}'].append((t-b)/1000)
        e=seen.get(('cleared',2))
        if not e: continue
        for g,(n,s) in m.items(): dm[s].append((c.execute('select sum(amount) from damage_done where guid=? and t between ? and ?',(g,b,e)).fetchone()[0] or 0)/((e-b)/1000)/1e3); act[s].append(c.execute('select count(*) from damage_done where guid=? and t between ? and ?',(g,b,e)).fetchone()[0]/((e-b)/1000))
        dm['total M'].append(c.execute(f"select sum(amount) from damage_done where guid in ({','.join(map(str,m))}) and t between ? and ?",(b,e)).fetchone()[0]/1e3)
    print(a.split('/')[-1],{k:round(median(v),1) for k,v in sorted(D.items()) if len(v)>5}); print('   k/s',{k:round(median(v)) for k,v in dm.items()},'hits/s',{k:round(median(v),1) for k,v in act.items()})
