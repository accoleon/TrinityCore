# the damage dealers' burst orders of the snow field and ridge windows by outcome. usage: orders.py DB RUN
import sys,sqlite3,json,pickle,collections as C
from parts import *
refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2])
print(d.execute("select payload from event_row where run_id=? and type='order' and json_extract(payload,'$.kind')='burst' limit 3",(run,)).fetchall())
T=C.Counter(); P=C.defaultdict(C.Counter)
for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
    x=ours(d,run,inst,route,st)
    if not x or x['b'][2] is None: continue
    a,z=x['b'][2],x['b'][4] or x['now']; r3=x['b'][3] or 1e9
    last={}
    for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='order' and t between ? and ? order by t",(run,inst,st+a*1000-5000,st+z*1000)):
        j=json.loads(p)
        if j.get('kind')!='burst': continue
        last[j['order_id']]=((t-st)/1000,j)
    for t,j in last.values():
        T[('ridge' if t>=r3 else 'snow',j.get('state'),j.get('reason') or j.get('why'),j.get('held'))]+=1
        P[j.get('spell')][j.get('state')]+=1
for k,v in T.most_common(40): print(v,k)
print('by key and window (snow and ridge)')
for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
    x=ours(d,run,inst,route,st)
    if not x or x['b'][2] is None: continue
    a,z=x['b'][2],x['b'][4] or x['now']
    print('##',route,inst,'snow',round(a),'ridge',x['b'][3] and round(x['b'][3]),'end',round(z),'dead',[round(q) for q in x['dead']])
    op=[(json.loads(p),(t-st)/1000) for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='burst_window' order by t",(run,inst))]
    last={}
    for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='order' and t between ? and ? order by t",(run,inst,st+a*1000-5000,st+z*1000)):
        j=json.loads(p)
        if j.get('kind')=='burst': last[j['order_id']]=((t-st)/1000,j)
    W=C.defaultdict(list)
    for t,j in last.values(): W[j['window']].append((j['bot'][:6],j['spell_name'] or j['action'],{'fired':'+','expired':'EXP ','refused':'REF ','cancelled':'CAN '}.get(j['state'],j['state']),j['reason'],round(t),round(j['offset_ms']/1000)))
    for w,v in sorted(W.items()):
        print('  w',w,[(j['result'],round(t)) for j,t in op if j['window']==w]); print('     ','; '.join(f"{b} {s} {o}{r}@{t}(off {f})" for b,s,o,r,t,f in v))
