import sqlite3,json,collections
c=sqlite3.connect('file:/home/accoleon/.claude-personal/jobs/dfafac33/tmp/os.sqlite?mode=ro',uri=True)
K={i:(s,p,r) for i,s,p,r in c.execute("select instance_id,started_ms,party,route from keystone_run where run_id=2")}
B=collections.defaultdict(dict)
for ty,t,i,p in c.execute("select type,t,instance_id,payload from event_row where run_id=2 and feature='timeline' and type in('enemy_cast_begin','enemy_cast_end','enemy_cast') and payload like '%1309919%' order by t"):
    i=i or json.loads(p).get('instance_id')
    if i not in K: continue
    d=json.loads(p); k=(i,d['caster_guid'],d.get('cast_id')); B[k].setdefault(ty,[(t-K[i][0])/1e3,d])
R=collections.Counter(); L=collections.defaultdict(list)
for k,v in sorted(B.items()):
    b=v.get('enemy_cast_begin') ; e=v.get('enemy_cast_end')
    if not b: R['nobegin']+=1; continue
    if e is None: res='?'
    elif e[1]['left_ms']<=0: res='landed'
    elif e[1].get('dead'): res='dead'
    else: res='stopped'
    if e and e[1]['left_ms']<=60: res='landed'
    R[res]+=1
    if res in('landed','?'): L[k[0]].append((round((e or b)[0],1),k[1],res))
print(R)
for i,x in sorted(L.items()): print(i,sorted(x))
