# snow and ridge: seconds from the first gathered pack of a stand's window to each damage dealer's first fired spell of it. usage: press.py DB RUN
import sys,sqlite3,json,pickle,collections as C,statistics as S
from parts import *
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); A=C.defaultdict(list); allv=[]
for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
    x=ours(d,run,inst,route,st)
    if not x or x['b'][2] is None: continue
    M=dict(d.execute("select m.name,m.role from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and k.instance_id=?",(run,inst)))
    op={}
    for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='burst_window' and t>? order by t",(run,inst,st+x['b'][2]*1000)):
        j=json.loads(p)
        if j['result']=='opened' and j['anchor']=='stand': op.setdefault(j['window'],((t-st)/1000,j.get('stood_ms',0)/1000))
    f=C.defaultdict(dict)
    for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='order' and t>? and json_extract(payload,'$.kind')='burst' and json_extract(payload,'$.state')='fired' order by t",(run,inst,st+x['b'][2]*1000)):
        j=json.loads(p)
        if j.get('spell') and M.get(j['bot']) not in('tank','healer') and j['window'] in op: f[j['window']].setdefault(j['bot'],(t-st)/1000-op[j['window']][0])
    for w,v in f.items(): A[route,w]+=v.values(); allv+=v.values()
for k,v in sorted(A.items()): print(k,'presses',len(v),'median',round(S.median(v),1),'max',round(max(v),1))
print('all',len(allv),'median',round(S.median(allv),1),'p75',round(sorted(allv)[len(allv)*3//4],1))
