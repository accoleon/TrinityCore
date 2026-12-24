# dc_an.py <db> [run] [-v]: the bosses' ends, planned guard/burst uses against the log's second, blow orders, deaths.
import sqlite3,sys,json,collections
db=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True)
a=[x for x in sys.argv[2:] if x[0]!='-']; V='-v' in sys.argv
run=int(a[0]) if a else db.execute("select max(run_id) from keystone_run").fetchone()[0]
keys=db.execute("select id,instance_id,route,started_ms,result,deaths from keystone_run where run_id=? order by id",(run,)).fetchall()
print('run',run); K={k[1]:k for k in keys}; names=dict(db.execute("select guid,name from bot"))
print('== The Hoardmonger: (first blow s, length s, end, his health)')
for k in keys:
    c=db.execute("select begin_ms,end_ms,reason,end_hp,max_hp from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=241812 order by begin_ms",(run,k[1])).fetchall()
    print(k[0],k[2],'deaths',k[5],[(round((b-k[3])/1000),round((e-b)/1000) if e else None,r,'%d%%'%(100*h/m) if h is not None and m else None) for b,e,r,h,m in c])
O=collections.OrderedDict()
for t,inst,p in db.execute("select t,instance_id,payload from event_row where run_id=? and feature='controller' and type='order' order by id",(run,)):
    d=json.loads(p)
    if d.get('kind') in ('guard','burst','blow'): O.setdefault((d['kind'],inst,d.get('order_id',d.get('id'))),[]).append((t,d))
if V:
    for kd in('guard','blow'):
        for k in [x for x in O if x[0]==kd][:2]: print(k,O[k])
# A window's start by its anchor as it really came (a window opened before it starts by a projection until then).
START={}
for t,inst,ty,p in db.execute("select t,instance_id,type,payload from event_row where run_id=? and type in('guard_window','burst_window') order by id",(run,)):
    d=json.loads(p)
    if d['result'] in('opened','reached'): START.setdefault((ty[:5],inst,d['window']),[]).append((t,d['result'],t-d['late_ms']))
def late(kind,inst,t,d):
    w=[x for x in START.get((kind,inst,d['window']),[]) if x[1]=='reached' and abs(x[0]-t)<60000] if kind=='guard' else []
    return t-w[0][2]-d['offset_ms'] if w else d['late_ms']
for kind in ('burst','guard'):
    tot=collections.Counter(); why=collections.Counter()
    for (kd,inst,i),rows in O.items():
        if kd!=kind: continue
        d=rows[-1][1]; st=d['state']
        if st in('issued','accepted'): tot['open']+=1
        elif st=='fired':
            l=late(kind,inst,rows[-1][0],d); ok=abs(l)<=2000; tot['on time' if ok else 'off time']+=1
            if not ok: why['fired %s, %s'%('early' if l<0 else 'late','own cast' if d.get('own_cast') else 'held='+str(d.get('held')))]+=1
        else: tot[st]+=1; why['%s/%s held=%s'%(st,d.get('reason'),d.get('held'))]+=1
    n=sum(v for k,v in tot.items() if k!='open')
    print('==',kind,dict(tot),'on time %.1f%%'%(100*tot['on time']/max(1,n)))
    for w,c in why.most_common(18): print('   ',c,w)
print('== guard by spell')
S=collections.defaultdict(collections.Counter)
for (kd,inst,i),rows in O.items():
    if kd=='guard':
        d=rows[-1][1]; S[d.get('spell') or d['action']][d['state']+('' if d['state']=='fired' else ':'+str(d.get('reason'))+':'+str(d.get('held')))]+=1
for s,c in sorted(S.items(),key=lambda x:-sum(x[1].values())): print('  ',s,dict(c.most_common(5)))
print('== blow orders: end by driver')
B=collections.defaultdict(collections.Counter)
for (kd,inst,i),rows in O.items():
    if kd=='blow':
        d=rows[-1][1]; B[d['driver_spell']][d['state']+'/'+str(d.get('reason'))+(' beyond' if d['beyond'] else '')]+=1
for s,c in sorted(B.items(),key=lambda x:-sum(x[1].values())): print('  ',s,dict(c))
print('== blow_heal', db.execute("select json_extract(payload,'$.what'),count(*) from event_row where run_id=? and type='blow_heal' group by 1",(run,)).fetchall())
print('== guard_spent', db.execute("select json_extract(payload,'$.spell'),count(*),round(avg(json_extract(payload,'$.hp_pct'))) from event_row where run_id=? and type='guard_spent' group by 1 order by 2 desc",(run,)).fetchall())
print('== deaths')
for t,g,i,p in db.execute("select t,guid,instance_id,payload from event_row where run_id=? and feature='death' and type='died' order by instance_id,t",(run,)):
    d=json.loads(p); k=K.get(i)
    if k: print(k[0],round((t-k[3])/1000),names.get(g),d.get('killer_name'),d.get('killer_spell',''),'hp before %.0f%%'%d.get('hp_before',0),d.get('ready'))
