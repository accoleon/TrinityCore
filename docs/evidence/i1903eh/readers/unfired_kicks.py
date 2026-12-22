import json,sqlite3,math
from collections import Counter
W='/home/accoleon/wowmidnight-runtime/evidence/i1903eh/ours_casts.json'
C={'i1903df':'4302ab714b192561','i1903dg':'485c03981024066a'}
db={a:sqlite3.connect(f'file:/home/accoleon/wowmidnight-runtime/cache/telemetry-zst/{h}/bots-events-final.sqlite?mode=ro&immutable=1',uri=True) for a,h in C.items()}
g={a:{n:q for q,n in d.execute('select guid,name from bot')} for a,d in db.items()}
CD={'Tret':15,'Viad':15,'Tufl':15,'Saed':15,'Kuko':12}
c=Counter(); rest=[]
for r in json.load(open(W)):
    if r['how']!='completed': continue
    for x in r['orders']:
        if x[2]=='refused' and x[3]=='cooldown' and abs(x[0]-(r['ms']-350))<40:
            b=x[1]; d=db[r['arch']]; gid=g[r['arch']][b]; cl=b[:4]
            lk=d.execute("select max(t) from event where guid=? and type='interrupt_outcome' and t<? and t>?",(gid,r['t'],r['t']-60000)).fetchone()[0]
            ready=(lk+CD[cl]*1000-r['t']) if lk else -1
            ev=[(t-r['t'],ty,f,json.loads(p),X,Y) for t,ty,f,p,X,Y in d.execute("select t,type,feature,payload,x,y from event where guid=? and t between ? and ? and run_id=? order by t",(gid,r['t']-6500,r['t']+r['ms'],r['run']))]
            bs=[q[0] for q in ev if q[1]=='cast' and q[3].get('spell')==446035]
            rf=[q[0] for q in ev if q[1]=='cast_refused' and q[3].get('result_id')==215 and q[0]>-100]
            ds=[round(math.dist((q[4],q[5]),r['xy'])) for q in ev if q[4] and q[0]>=0]
            lab='bladestorm refused' if rf else 'cd back %d'%(max(0,ready)//500*500) if ready>0 else 'far' if ds and min(ds)>8 else 'other'
            c[(cl,lab)]+=1
            if lab in('other','far'): rest.append((b,r['arch'],r['run'],r['t'],r['ms'],r['spell'],r['cguid'],ds[:8],ready,bs,[ (q[0],q[1],q[3].get('spell'),q[3].get('why') or q[3].get('gate') or q[3].get('result')) for q in ev if q[2] in('rotation','timeline','avoid','approach','encounter') and q[0]>-300][:12]))
for k,v in sorted(c.items(),key=lambda z:-z[1]): print(k,v)
for x in rest: print(x)
